# ADR-0067 — Paula's output: the stage's inputs on the line record, the sample produced by the step boundary

- **Status:** **PROPOSED 2026-10-03** (revision 5, after blind Gate 2 attempts 1–4: FAIL on the field partition, then on citations three times; each recorded with dispositions in `releases/R0519_Paula_Output/docs/gate2_blind_review_{1,2,3,4}.md`) — Scanline Skeleton milestone, R0519, decision 5 of R0516's seven. Implements Manifest v2.1 §17.3 (Paula's output stage is a line-granular process), ADR-0063 D1 (4) and D2 (c). **It amends ratified ADR-0046, ADR-0045 (D3, D4 and Amendment A1), ADR-0063, ADR-0066 and R0518's finalised specification in the clauses §Amends lists.** Awaiting its blind Gate 2, then Francesco's ratification.
- **Scope:** the new machine's audio output stage (`src/machine`) and the audio sink's delivery. The channel state machines stay in the bus process with their ADRs (ADR-0029, ADR-0056, ADR-0041, ADR-0045 D1/D3). ADR-0045 Amendment A1's filter arithmetic is kept **as code** and moves with its state. The Frozen Reference is untouched.

## Context

The Reference's bus calls the output stage at every colour clock with
`cck % 64 == 0`, after the chipset tick (`am_bus.c`, `enter_one_cck`). The
stage reads the four channels' current output sample `aud_outsample[x]` and
the raw volume register `aud_vol[x]`, clamps the volume to
`min(v & 0x7F, 64)`, scales, mixes channels 0 and 3 to the left and 1 and 2
to the right (ADR-0045 D4), runs ADR-0045 A1's two biquads and real pole per
side, and hands one stereo sample to the audio sink when one is attached.
Since A1 the filter runs whether or not a sink is attached.

Four facts fix this ADR's shape (R0519 Gate 0, corrected after attempt 1):

1. **The stage's only state is the filter's** (80 bytes), zeroed by
   `am_chipset_reset` on a machine reset and on the `RESET` instruction.
2. **Nothing the stage computes is read by the bus process**, so there is
   nothing to merge at the barrier.
3. **The golden partition of samples into fields is by step boundary.** The
   exporter's `on_frame` only sets a flag (`tools/refexport/refexport.c:145`);
   the F line is written, and the audio hash and count reset, after
   `am_machine_step` (the Reference) or `am_machine_line` (the new machine)
   returns (`refexport.c:313–336`). Every sample delivered during the step
   that contains the field wrap therefore belongs to the closing field,
   including those of taps after the wrap clock. A schedule that produces a
   tap's sample only at its line's close would move the taps of a wrap
   step's tail into the next field.
4. **The stage has no state between taps and the record is append-only**,
   so the samples of any prefix of a line's taps can be produced early and
   the rest later with the same result.

## Decisions

### D1 — What moves, what stays

The channel state machines stay in the bus process (ADR-0063 D1 (4)). The
output stage moves into **Paula's output process**, `am_paula_t` in
`src/machine/am_paula.c`: the volume clamp, the side map, the mix, ADR-0045
A1's coefficients (with the `_Static_assert` A1.D1 places beside them, tying
them to `AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK`), step function and state
(`aud_flt_bq`, `aud_flt_op`, leaving `am_chipset_t`), and the sample handed
on. The arithmetic is moved, not rewritten: the same expressions in the
same order, applied to the recorded raw volume — which is the live value at
the tap clock — so every sample is the Reference's. The accessor
`am_chipset_audio_output` and the function `am_chipset_audio_filter` are
**retired for the new machine** (they remain in `reference/`), as ADR-0066
retired `am_chipset_display_line`.

### D2 — Paula's record

The bus process appends to **Paula's record of the current line**, which
shares Denise's record's serial, frame and `vpos` (ADR-0066 D1), its close
at the line's end (ADR-0066 D2) and its pool slot (R0518
`specs/denise_process.md` §8): one record pair per line, opened and closed
together. Entries, in execution order:

- **(a) a TAP entry** at every cadence clock, appended where the Reference
  calls the stage (after a successful chipset tick and drive step,
  `cck % 64 == 0`): `{hpos, outsample[4], vol[4]}`, the eight raw values the
  stage reads, the volumes unclamped;
- **(b) a RESET entry** wherever `am_chipset_reset` runs: on the `RESET`
  instruction, appended with Denise's `RESET_INSTR`, before
  `am_chipset_reset`; on a machine reset, appended with Denise's
  `RESET_MACHINE`, before the timing rewinds, and the record closes
  reset-closed with Denise's.

Paula's output never writes the record: it is append-only during the line
(ADR-0063 D2) and read-only from its close (ADR-0066 §Amends, D1 (3):
"immutable from then on"; ADR-0066 §Amends: "Record N cannot change after
its close").

**The bound.** A 227-clock record holds at most four cadence clocks. The
`RESET` instruction takes 132 CPU clocks, 66 colour clocks
(`am_cpu.c`, `k_timing_reset`), so at most ⌈227/66⌉ = 4 fall in one line.
A machine reset adds one. The bound is 4 + 4 + 1 = **9**; the record holds
**16**. A full record raises the record-overflow flag the bus process
already uses for Denise's record (R0518 `specs/denise_process.md` §8),
`am_chipset_t.den_record_overflow` (`include/aminds/am_chipset.h`; the rule — a status error, never a drop — is ADR-0066 R-DN1's), checked after the TAP append in `enter_one_cck`
(the clock returns `AM_ERROR_CAPACITY`) and after each reset append (the
step or `am_machine_reset` returns it). No entry is ever dropped.

Paula's bus-side state — her records, the sample ring's read index — is
untouched by `am_bus_reset` and `am_chipset_reset`, extending ADR-0066
D1's exclusion of the bus-side record state by name.

### D3 — Production and delivery

Paula's output processes records **in serial order** and each record's
entries **in record order**, from a cursor it owns, `am_paula_t.cursor`
(the serial and the entry index next to process), so that no entry is
processed twice and the bus-owned record is never written by Paula. A TAP
entry produces one stereo sample by D1's arithmetic and appends it, with
the record's `(frame, vpos, serial)` and the entry's `hpos`, to a **sample
ring** Paula owns; a RESET entry zeroes `aud_flt_*` and nothing else (the
ring and the cursor are outside its reach). Entries are processed at four
points:

- **(i) the record's close** (the hpos-0 hook, and the reset-closed record
  of a machine reset), **on the host schedule only**: every entry not yet
  processed;
- **(ii) every barrier**: in `am_machine_line`, unconditionally, before
  the first barrier's hash, every pending record and then the **open**
  record's entries appended so far. Every TAP executed during the step is
  therefore produced before the step returns, which is fact 3's golden
  partition;
- **(iii) the audio sink's attach and detach**, in `am_bus_audio_attach`
  and `am_bus_audio_detach` themselves: every pending record and the open
  prefix, delivered to the current sink before the change, so the sink
  attached at a tap's clock is the one that receives it, as in the
  Reference;
- **(iv) the end of `am_machine_reset`**: every pending record (the
  reset-closed one included) and the open prefix. The board takes /KBRST
  in `ks_field` (`src/hal/rpi4/main.c`), the guest loop's per-field hook,
  which runs between steps after `am_machine_step` returns
  (`src/hal/rpi4/guest.c`); its display sink's `on_frame` is empty
  (`src/hal/rpi4/am_fb_rpi4.c`). (iv) therefore runs between steps, and the
  reset sequence's clocks (cck 1 to 20) hold no tap, as in the Reference.

**On cores**, by this decision, the audio sink's attach and detach and a
machine reset are accepted only at a barrier's step boundary — where the
machine-facing steps such as /KBRST already belong (ADR-0063 D1 (5)) — so
(iii) and (iv) coincide with (ii) and no wait exists inside a line, which
Manifest v2.1 §17.3 and ADR-0063 D5 require.
On the host and deferred schedules they run at whatever step boundary the
caller chooses, where the bus process is not running.

**Production and delivery alternate per record**: at every point above,
each record's samples are delivered before the next record is processed.

The **bus** delivers the ring — `am_bus_deliver_samples`, `on_sample(ctx,
left, right)` for every produced, undelivered sample in order — at the
hpos-0 hook **before** `am_bus_deliver_rows`, at every barrier after (ii),
and at (iii) and (iv). With no sink attached the samples are released
undelivered, so the filter runs as A1 requires. **The ring**: Paula owns the
slots and the write index; the bus owns the read index, in `am_bus_t`
(ADR-0066 D3's split, §15.6). **Its depth**: because production and
delivery alternate per record, at most one record's TAPs (four) are pending
at any delivery; the ring holds 8 on the host and deferred schedules, and
4 × (queue depth + 1) on cores. **Overflow is unreachable** by that
alternation, except on the error paths disclosed below. As a guard, Paula
sets her own sticky flag, `am_paula_t.ring_overflow`, instead of
overwriting a slot; the bus reads it, and the clock, `am_machine_line` and
`am_machine_reset` return it as `AM_ERROR_CAPACITY`. No sample is ever
dropped.

A driver that never calls `am_machine_line` (the board's image, which runs
`am_machine_step`) gets its samples at the next line's close, up to one line
(64 µs) after the tap. Its audio path is ring-buffered and has no field
partition, so the delay is immaterial; R-PA1 records it. A step that fails
mid-line skips (ii): the samples of its prefix are produced at the next
production point, or not at all on an aborted run — an error path. Paula's
duties run only on a bus composed with Denise's process, because they share
its record machinery; `am_machine_init` always composes both.

### D4 — The hash

The filter state remains outside the barrier hash (ADR-0063 D2 (e) already
excluded `aud_flt_*`). **Paula's record digest** is FNV-1a 64 over `n` (as `uint16_t`) and, for
each entry in record order, `kind` (`uint8_t`), `hpos` (`uint8_t`),
`outsample[0..3]` (`int8_t`) and `vol[0..3]` (`uint16_t`) — `outsample` and
`vol` both zero for a RESET entry — finalised at the close; the cursor is
not part of the record and never enters it. The digest travels in the
closed-record FIFO entry beside Denise's (`am_den_closed_t` gains
`paula_digest`) and is hashed **immediately after Denise's record digest
and before the collision mask**. A reset-closed record contributes both
digests, Denise's then Paula's, to the pending reset-only list. **That list
lives in `am_machine_t` and persists across `am_machine_line` calls** until
the first barrier whose serial is greater than the record's, as ADR-0066 D6
requires; it holds 128 digests (64 reset-closed records between two
barriers, each contributing two), and an overflow is `AM_ERROR_CAPACITY` from `am_machine_line`, where the list is filled as reset-closed records are popped, never a
truncated hash (ADR-0066 D6; ADR-0063 D5's barrier-hash check). There is no merge and no mask of Paula's.

### D5 — Schedules

The host schedule processes at the four points of D3. The test-only
deferred schedule of R0518 (`specs/denise_process.md` §6 T5 and §8,
`am_bus_den_defer`) also takes Paula's record pool and moves Paula's open
record into it, and `am_bus_den_wait` processes Paula's pending records with
Denise's. At a barrier Paula processes **every** closed record and then the
open prefix (D3 (ii)) — Paula has no merge, so it does not inherit Denise's
S+k−2 lag — delivering each record's samples before processing the next.
The barrier hashes and the per-boundary samples must equal the host
schedule's. On cores, D3 (ii) is a wait at the barrier for Paula's output to finish
the pending records and the open prefix, declared in §Amends against
ADR-0063 D1 (1); (iii) and (iv) coincide with it (D3); a record slot is reused only
once both Denise and Paula have finished with it (on the host and deferred
schedules Paula is never behind Denise, so Denise's pending count already
guards it); the queue depth is *Components on Cores*' decision under
ADR-0066 R-DN4's constraint.

### D6 — Structure checks

`tests/check_bus_discipline.sh` is retargeted: the stage's arithmetic and
the filter function in `am_paula.c` are called only from Paula's replay,
once per TAP; `am_bus_deliver_samples` is called only from `am_bus.c` and
`am_machine.c`; `aud_flt_*` appears nowhere outside `am_paula.c` and
`am_paula.h`; neither `am_chipset_audio_output` nor
`am_chipset_audio_filter` is defined or called anywhere in `src/machine`;
the TAP append sits in `enter_one_cck` after the chipset tick and the drive,
under `cck % AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 0`. The check of ADR-0046
D6 (R0438 condition C7) and the ADR-0045 A1 check are rewritten to these.
The determinism suites compare `am_paula_t`'s filter state between
instances (`am_paula_state_equal`), as they compared `aud_flt_*` inside the
chipset before.

## Amends — clauses of ratified ADRs this ADR changes (ratified with it)

- **ADR-0046 D2**: "in `enter_one_cck`, after a successful (`AM_OK`) tick,
  when a sink is attached and `timing->cck % 64 == 0` … the tap reads
  `am_chipset_audio_output` and MIXES" → the bus appends the stage's
  inputs at that clock and Paula's output produces the sample (ADR-0067
  D2–D3); the bus calls `on_sample` from `am_bus_deliver_samples` at the
  hpos-0 hook, at every barrier, and at the sink's attach/detach and the
  end of a machine reset; the sink's interface is unchanged.
- **ADR-0046 D2**, "so the bus gains no new state" → the cadence predicate
  stays stateless; the bus holds Paula's records and the ring's read index.
- **ADR-0046 D6** (R0438 condition C7): "`am_chipset_audio_output(`
  appears in `src/machine/*.c` only in `am_bus.c`" → the stage's arithmetic in `am_paula.c` is called
  only from Paula's replay, `am_bus_deliver_samples(` only from `am_bus.c`
  and `am_machine.c`, and the retired accessor nowhere (D6).
- **ADR-0046 D6**, the host-mock bullet and obligation (2), "matching the
  summed representation at the tap instants" → matching the summed
  representation of each tap, delivered by the step boundary that follows
  it (D3).
- **ADR-0045 D3**: the accessor `am_chipset_audio_output()` over
  `am_chipset_t`, volume read live at call time → retired for the new
  machine; the TAP entry's function in `am_paula.c` applies the same
  expressions to the recorded raw volume, the live value at the tap clock.
- **ADR-0045 D4**: the side map moves into `am_paula.c`, unchanged (0 and 3
  left, 1 and 2 right).
- **ADR-0045 Amendment A1.D1**: the `_Static_assert` beside the coefficient
  table moves with the table into `am_paula.c`.
- **ADR-0045 Amendment A1.D4**: "its state lives in `am_chipset_t` and is
  zeroed by `am_chipset_reset` … the chipset owns `aud_flt_*` and
  `am_chipset_audio_filter` is its only mutator; the bus owns the cadence"
  → the state lives in `am_paula_t`, zeroed by Paula's processing of a RESET
  entry, which the bus appends at the machine's two calls of
  `am_chipset_reset` (`am_machine_reset` and the `RESET` instruction's path
  in `am_machine_step`; a harness that calls `am_chipset_reset` directly
  does not zero it); Paula's output is its only mutator; the bus owns the cadence. The determinism
  coverage moves to `am_paula_state_equal`.
- **ADR-0063 D1 (1)** (as amended by ADR-0066): the boundary also waits
  for Paula's output to process every pending record and the open prefix
  (D3 (ii)); Paula's wait is not lagged to S+k−2.
- **ADR-0063 D1 (2)**, "the audio sink's per-sample call, which moves to
  Paula's output process" → the sample's computation moves to Paula's
  output; the sink call stays in the bus, at the delivery points of D3.
- **ADR-0063 D1 (4)**, "the Reference's arithmetic, one line behind" →
  the Reference's arithmetic, at the latest by the step boundary that
  follows the tap.
- **ADR-0063 D2 (e) and D5**: the barrier hash includes Paula's record
  digest after Denise's (D4).
- **ADR-0063 D4 (c)**: "a reset executed at the barrier is stamped at the
  head of the next line's record for Denise and Paula's output" → for
  Paula's record, as for Denise's under ADR-0066, a machine reset is
  appended to the record open at the reset, before the timing rewinds, and
  closes it.
- **ADR-0063 R-SK7** and **ADR-0066 D3's last sentence** (the audio
  partition closing on the wrap): a consumer partitioning samples by field
  keys the partition on the barrier that follows the wrap, not on the
  beam's frame (R-PA1).
- **ADR-0066 D6** (the by-name hash order: serial, reset-only digests,
  record digest, mask): Paula's record digest follows Denise's record
  digest, before the mask; the reset-only list carries both digests of each
  reset-closed record, Denise's first, and persists in `am_machine_t`
  across `am_machine_line` calls (D4).

- **ADR-0046 D2's Amendment A1 annotation**, "the tap's code block now
  also ADVANCES … the low-pass filter's own state, in `am_chipset_t`" → the
  filter's state is advanced by Paula's output, in `am_paula_t`.
- **ADR-0045 Amendment A1.D4**, "It is declared LAST in the struct, and the
  position is a decision" → moot for the new machine: the state leaves
  `am_chipset_t`; the Frozen Reference keeps it.
- **ADR-0063 Consequences**, "`den_tick`'s composition and the audio sink
  become processes" → `den_tick`'s composition and the audio output stage
  become processes; the sink call stays in the bus (D3).
- **ADR-0066 D1**, the by-name list of bus-side record state untouched by
  `am_chipset_reset` and `am_bus_reset` ("`line_serial`,
  `last_reset_key`, the two records") → also Paula's records and the
  sample ring's read index (D2).
- **R0518 `specs/denise_process.md` §1** (`am_bus_t`'s contents), **§2**
  (the barrier's hash order and the reset-only digests) and **§8** (the
  record pool and `am_bus_den_defer`): superseded for the new machine by this
  ADR's D2, D4 and D5 and R0519's specification.

At ratification these clauses are annotated inline in ADR-0046, ADR-0045,
ADR-0063 and ADR-0066, and R0518's specification carries a superseded note,
in the project's inline amendment form.

## Alternatives

- **Produce samples only at the record's close** (revision 1) — rejected
  by attempt 1: it moves a wrap step's tail taps into the next field (fact 3).
- **Close Paula's record at the barrier as well, as split segments** —
  equivalent to D3 (ii) in its samples; rejected because it would make
  Paula's records diverge from Denise's per-line serial, which D2 shares.
- **On cores, partition samples by stamp with no barrier wait** — possible
  for a consumer that orders samples by their stamps (R-PA1); rejected for
  this release because the host exporter's partition is by step boundary
  and the host schedule needs no wait; left to ADR-0069.
- **Keep the stage in the bus process** — rejected: Manifest v2.1 §17.3
  places Paula's output among the line-granular processes.
- **Move the channel state machines too** — rejected by ADR-0063 D1 (4).
- **Publish clamped, scaled samples** — rejected: the record would carry
  the stage's arithmetic instead of its inputs.

## Consequences

- No sample differs from the Reference's, and each is delivered within the
  same step boundary as in the Reference, so the three titles' audio hashes
  and sample counts stay identical to golden.
- `am_chipset_t` loses 80 bytes; `am_machine_t` gains `am_paula_t`, two
  Paula records and the persistent reset-only list; `am_den_closed_t` grows
  by the digest. `sizeof(am_machine_t)` is re-measured and asserted at its
  sites (ADR-0054 D5), and the disk-block offset assertions in
  `src/hal/rpi4/main.c` are re-measured.
- On a failure at an hpos-0 clock (the chipset tick or the drive returning
  an error), the clock returns after the record's close but before the
  delivery: those samples stay in the ring, undelivered. Error paths only.
- R0518's reset-only list, local to `am_machine_line`, discards a digest
  popped after a call's last barrier (blind review attempt 3, finding 3);
  D4's persistent list corrects it (R-DN7).

## Residuals and decisions for Francesco

- **R-PA1** samples carry their stamps inside the process only; a driver
  that runs on `am_machine_step` alone receives them up to one line late.
  Owner: ADR-0069 (R0521), which must key any stamp partition on the
  barrier that follows the wrap, not on the beam's frame; trigger: the
  exporter or presentation consuming samples on a core schedule.
- **R-PA2** the Gate 3 sweep, under Manifest §36.2 (frozen release tests
  are never modified; per ADR-0066 R-DN2's rule they are retargeted to
  `aminds_reference` in CMake or replaced by R0519 tests, and the shared
  suites under `tests/machine` are amended where their assertions live):
  `tests/machine/test_audio_sink.c` (its mock asserts `cck % 64 == 0` at
  delivery and 64-clock spacing, reads the live accessor and a shadow
  filter), `tests/machine/test_iack_esync.c` (injects a failure from the
  sink call at a cadence clock), `tests/machine/test_audio_output.c`, the
  two audio checks of `tests/check_bus_discipline.sh`, and R0498's frozen
  `test_audio_output_filter.c` (already linked to the Frozen Reference by
  R0518); `tools/refexport/refexport.c`, whose teardown closes the audio
  file before detaching the sink, which under D3 (iii) could write to the
  closed file on a failed run (detach first); and the frozen release tools
  `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` (reads the beam's
  `cck` inside `on_sample`, so its stamps move by up to one line) and
  `releases/R0459_Music_Stage_Valkyries/tests/host/valk_host_check.c`
  (samples unchanged, delivered later). Owner: R0519 Gate 3; trigger: Gate 3's entry, the sweep being its
  first step.
- **R-PA3** the reset-only list's 128 digests are a chosen bound, not a
  derived one: an API caller may call `am_machine_reset` any number of
  times between two barriers. Owner: the Scanline Skeleton milestone;
  trigger: any harness or driver that reaches the bound.
- **Decision for Francesco (1):** ratify D1–D6 and the Amends.
- **Decision for Francesco (2), Manifest §28.3:** R0518 left a latent
  defect, R-DN7 — a machine reset that closes a record after a call's last
  barrier drops that record's digest from the hash. D4 rewrites the same
  list and makes it persist, which corrects it. §28.3 admits a minor
  correction that changes no architectural behaviour into an active release
  only if explicitly approved. **Recommended: approve its inclusion in
  R0519**, because D4 rewrites that list anyway and a separate release
  would have to be serialised before R0519's Gate 3 for the same lines.
  The alternative is its own release, opened and frozen before R0519's
  Gate 3.
