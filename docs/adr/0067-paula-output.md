# ADR-0067 — Paula's output: the stage's inputs on the line record, the sample produced by the end of the step

- **Status:** **PROPOSED 2026-10-03** (revision 9, after blind Gate 2 attempts 1–7: FAIL on the field partition, then on citations four times, then on an inconsistently applied rule, then on that rule's attribution. Attempt 6 showed that revision 7's barrier-only production rested on a stricter rule than the one the design actually used; revision 6's withdrawal on that stricter rule is retracted, and per-step production on the host is this ADR's own extension of ADR-0066's rule for closed records (D3). Each attempt is recorded with its dispositions in `releases/R0519_Paula_Output/docs/gate2_blind_review_{1..7}.md`) — Scanline Skeleton milestone, R0519, decision 5 of R0516's seven. Implements Manifest v2.1 §17.3 (Paula's output stage is a line-granular process), ADR-0063 D1 (4) and D2 (c). **It amends ratified ADR-0046, ADR-0045 (D3, D4 and Amendment A1), ADR-0063, ADR-0064 (D2), ADR-0066 and R0518's finalised specification in the clauses §Amends lists.** Awaiting its blind Gate 2, then Francesco's ratification.
- **Scope:** the new machine's audio output stage (`src/machine`) and the audio sink's delivery. The channel state machines stay in the bus process with their ADRs (ADR-0029, ADR-0041, ADR-0045 D1 and D3's `aud_outsample` store). ADR-0045 Amendment A1's filter arithmetic is kept **as code** and moves with its state. The Frozen Reference is untouched.

## Context

The Reference's bus calls the output stage at every colour clock with
`cck % 64 == 0`, after the chipset tick (`am_bus.c`, `enter_one_cck`). The
stage reads the four channels' current output sample `aud_outsample[x]` and
the raw volume register `aud_vol[x]`, clamps the volume to
`min(v & 0x7F, 64)`, scales, mixes channels 0 and 3 to the left and 1 and 2
to the right (ADR-0045 D4), runs ADR-0045 A1's two biquads and real pole per
side, and hands one stereo sample to the audio sink when one is attached.
Since A1 the filter runs whether or not a sink is attached.

Five facts fix this ADR's shape (R0519 Gate 0, corrected by attempts 1, 5
and 6):

1. **The stage's only state is the filter's** (80 bytes), zeroed by
   `am_chipset_reset` on a machine reset and on the `RESET` instruction.
2. **Nothing the stage computes is read by the bus process**, so there is
   nothing to merge at the barrier.
3. **The exporter partitions samples into fields by step boundary.** Its
   `on_frame` only sets a flag (`tools/refexport/refexport.c:145`); the F
   line is written, and the audio hash and count reset, after
   `am_machine_step` (the Reference) or `am_machine_line` (the new machine)
   returns (`refexport.c:313–336`). Every sample delivered during the step
   that contains the field wrap belongs to the closing field.
4. **The board's elastic audio controller samples between steps**: once per
   field, in `gov_present_and_track` (`src/hal/rpi4/main.c`; the controller
   is `am_audio_rpi4_elastic_field` in `am_audio_rpi4.c`), reached from the
   guest loop's `on_field` — `ks_field` on the Kickstart image,
   `gov_field_paced` or `gov_field_measure` on the other stages — which the
   loop calls after the step whose frame changed (`src/hal/rpi4/guest.c`).
   The board drives `am_machine_step` and has no barrier. ADR-0056 A3.5's
   bound rests on "the deadline is computed from `m->timing.cck` itself …
   the same count the tap has produced to".
5. **The stage's state changes only at taps and the record is
   append-only**, so the samples of any prefix of a line's taps can be
   produced early and the rest later with the same result.

Facts 3 and 4 together say: **every tap's sample must be delivered by the
end of the step that executed the tap**, which is exactly what the Reference
does.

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

### D2 — Paula's entries, inside the line record

The line record already carries the audio output stage's inputs in ADR-0063
D2 (c). Paula's entries are therefore a **second entry list inside the same
line record** as Denise's (`am_den_record_t` gains `pa_n`, `pa[16]` and
`pa_digest`), so they share its serial, frame and `vpos` (ADR-0066 D1), its
close at the line's end (ADR-0066 D2) and its pool slot (R0518
`specs/denise_process.md` §8), and every signature R0518 froze stays as it
is. Entries, in execution order:

- **(a) a TAP entry** at every cadence clock, appended where the Reference
  calls the stage — after a successful chipset tick and drive step and after
  the hpos-0 delivery (`am_bus_deliver_samples`, then
  `am_bus_deliver_rows`), under `cck % 64 == 0`: `{hpos, outsample[4],
  vol[4]}`, the eight raw values the stage reads, the volumes unclamped.
  The bus obtains them through one const chipset function,
  `am_chipset_audio_inputs(const am_chipset_t *, int8_t outsample[4],
  uint16_t vol[4])` in `am_chipset.c`, which replaces the retired accessor
  as the bus's only read of audio state;
- **(b) a RESET entry** at the machine's two calls of `am_chipset_reset`:
  on the `RESET` instruction, appended with Denise's `RESET_INSTR`, before
  `am_chipset_reset`; on a machine reset, appended with Denise's
  `RESET_MACHINE`, before the timing rewinds, and the record closes
  reset-closed.

Paula's output never writes the record: it is append-only during the line
(ADR-0063 D2) and read-only from its close (ADR-0066 §Amends, D1 (3):
"immutable from then on"; ADR-0066 §Amends: "Record N cannot change after
its close").

**The bound.** A 227-clock record holds at most four cadence clocks. The
`RESET` instruction takes 132 CPU clocks, 66 colour clocks
(`am_cpu.c`, `k_timing_reset`), so at most ⌈227/66⌉ = 4 fall in one line.
A machine reset adds one. The bound is 4 + 4 + 1 = **9**; the list holds
**16**. A full list raises the record-overflow flag the bus process already
uses for Denise's entries (R0518 `specs/denise_process.md` §8),
`am_chipset_t.den_record_overflow` (`include/aminds/am_chipset.h`); the rule
— a status error, never a drop — is ADR-0066 R-DN1's. It is checked after
the TAP append in `enter_one_cck` (the clock returns `AM_ERROR_CAPACITY`)
and after each reset append (the step or `am_machine_reset` returns it). No
entry is ever dropped.

Paula's bus-side state — the sample ring's read index — is untouched by
`am_bus_reset` and `am_chipset_reset`, extending ADR-0066 D1's by-name
exclusion of the bus-side record state; `am_machine_reset` leaves the
persistent reset-only digest list (D4) untouched.

### D3 — Production and delivery

**The rule, in three clauses.**

- **(a) Closed records — ADR-0066's rule.** A closed record may be processed
  at any time, on any schedule: "The replay of line N runs after record N
  has closed … whenever Denise's process reaches record N", and "Record N
  cannot change after its close; … rows go to presentation, which is
  outside the published state. Row content and order, the delta and the hash
  are therefore identical between the host's replay at the line's close and
  a core's replay later" (ADR-0066 D2; ADR-0066 §Amends, "Why the host
  schedule is §17.3's and §4.4's"). Paula's records are the same records.
- **(b) The open record on a single-threaded schedule — this ADR's own
  extension.** On a schedule where Paula's processing runs on the bus
  process's thread, Paula may also process the entries already appended to
  the open record, at any point where the bus process is stopped. The
  argument is this ADR's: each appended entry is never altered (D2, fact 5);
  Paula publishes nothing back to the bus process (fact 2; Manifest v2.1
  §17.3 runs Paula's output beside the bus process, feeding nothing into
  it); delivery to the sink is presentation. So the samples, their order and
  the barrier hashes equal those of a cores schedule that uses (a) alone and
  delivers later. That is why the host needs no reading of §17.3: it
  produces exactly what (a) would produce, only earlier.
- **(c) The open record on cores — conditional on Decision (3).** On cores,
  where the bus process runs while Paula does, the open record is read only
  at a barrier's step boundary, and only if Francesco confirms the reading of
  Manifest v2.1 §17.3 put to him as Decision (3). Without that reading, the
  open prefix is read at the next barrier after its line closes — clause (a)
  — and a consumer that partitions samples by field re-partitions by stamp
  (R-PA1, ADR-0069).

The independent audit *Independent Components* owes each process ("reads
nothing but its record", Roadmap v2.1 §9B, line 296) applies to Paula under
clause (b), not under Manifest §17.3 (a) read literally.

Paula's output processes records **in serial order** and each record's
entries **in record order**, from a cursor it owns, `am_paula_t.cursor`
(the serial and the entry index next to process), so that no entry is
processed twice. A TAP entry produces one stereo sample by D1's arithmetic
and appends it, with the record's `(frame, vpos, serial)` and the entry's
`hpos`, to a **sample ring** Paula owns; a RESET entry zeroes `aud_flt_*`
and nothing else (the ring and the cursor are outside its reach). If the
ring is full, Paula stops **before** the entry — cursor not advanced, filter
untouched — and sets her sticky flag `am_paula_t.ring_overflow`.

**The host schedule** processes, and the bus delivers, at these points:

- **(i) the record's close** (the hpos-0 hook, and the reset-closed record
  of a machine reset): every entry not yet processed;
- **(ii) the end of every `am_machine_step`**: the open record's entries
  appended so far. Every tap's sample is therefore delivered by the end of
  the step that executed the tap — facts 3 and 4 — for every driver: the
  exporter's `am_machine_line` (a sequence of steps), the board's guest
  loop, and the release tools that run on `am_machine_step`;
- **(iii) the audio sink's attach and detach**, in `am_bus_audio_attach`
  and `am_bus_audio_detach` themselves: every pending record and the open
  prefix, delivered to the current sink before the change, so the sink
  attached at a tap's clock is the one that receives it, as in the
  Reference (after (ii) nothing is pending between steps; this point
  matters for a harness that drives `am_bus_elapse` directly);
- **(iv) the end of `am_machine_reset`**: every pending record (the
  reset-closed one included) and the open prefix. On the board, /KBRST is
  taken in `ks_field` (`src/hal/rpi4/main.c`), between steps; a harness
  that resets from inside `on_frame` nests (iv) inside the hpos-0 hook,
  which is still exact: samples are delivered before rows, so the ring is
  empty, and the reset sequence's clocks (cck 1 to 20) hold no tap.

**Production and delivery alternate per record**: at every point, each
record's samples are delivered before the next record is processed.

The **bus** delivers the ring — `am_bus_deliver_samples`, `on_sample(ctx,
left, right)` for every produced, undelivered sample in order — at the
hpos-0 hook **before** `am_bus_deliver_rows`, after (ii), and at (iii) and
(iv). With no sink attached the samples are released undelivered, so the
filter runs as A1 requires. **The ring**: Paula owns the slots, the write
index and `ring_overflow`; the bus owns the read index, in `am_bus_t`
(ADR-0066 D3's split, §15.6). **Its depth**: by the alternation, at most one
record's TAPs (four) are pending at any delivery; the ring holds 8. An
overflow is unreachable except on the error paths below; the bus reads
`ring_overflow`, and the clock, the step, `am_machine_line`,
`am_machine_reset` and the attach/detach return it as `AM_ERROR_CAPACITY`.
No sample is ever dropped.

**The deferred schedule** (R0518 `specs/denise_process.md` §6 T5 and §8,
`am_bus_den_defer`, whose signature is unchanged because Paula's entries
ride in the same records) emulates cores' production timing: it skips (i)
and (ii), and Paula processes at `am_machine_line`'s boundary,
unconditionally — every closed record and then the open prefix, with no
S+k−2 lag, since Paula has no merge — and at (iii) and (iv). It does not
emulate cores' refusal of an attach, detach or reset between barriers
(R-PA4): it is single-threaded, so clause (b) admits them. The barrier hashes and the per-boundary samples must equal the host
schedule's.

**On cores**, Paula may process any **closed** record at any time (clause
(a)); under clause (c), and only if Decision (3) is confirmed, it reads the
**open** record at a barrier's step boundary, while the bus process is
stopped, and the boundary waits for Paula to finish the pending records and
the open prefix. That reading of Manifest v2.1 §17.3, **Decision (3)**, is that the state the
bus process publishes at a barrier — the first step boundary at or after
the line's end (ADR-0064 D3) — includes the entries it appended between the
line's end and that step boundary, which belong to the next line's record
(ADR-0064 D3: "a straddling instruction's clocks fall in the lines they
belong to"). By this decision the audio sink's attach and detach and a machine reset are
accepted on cores only at a barrier's step boundary or before the first step
after `am_machine_init`, and are otherwise refused with
`AM_ERROR_INVALID_ARGUMENT`; an accepted one performs (iii) or (iv)
synchronously — a wait at that boundary, never inside a line — so a reset
followed by an attach, as the exporter does before its first step, is
accepted; so no wait exists inside a line, which Manifest
v2.1 §17.3 and ADR-0063 D5 require. On cores the ring's depth is
4 × (queue depth + 1) and an overflow is unreachable by that depth, as
ADR-0066 D3 argues for Denise's row ring; a record slot is reused only once
both Denise and Paula have finished with it; the queue depth is *Components
on Cores*' decision under ADR-0066 R-DN4's constraint.

**The lag is within Manifest v2.1 §17.6's disclosure**, "Paula's samples
are synthesised one line behind the bus process, which changes no sample",
read as an upper bound: on the host they are produced by the end of the
tap's step, on cores by the next barrier.

**Error paths.** A step that fails returns before (ii): its prefix's samples
are produced at the next production point, or not at all on an aborted run.
A failure at an hpos-0 clock returns after the record's close but before the
delivery: those samples stay in the ring, undelivered.

Paula's duties run only on a bus composed with Denise's process, because
they share its record machinery; `am_machine_init` always composes both.
Paula's processing function takes only `am_paula_t` and a const record, so
ADR-0063 D5's "a debug build asserts no other read" is met structurally, as
ADR-0066 met it for Denise.

### D4 — The hash

The filter state remains outside the barrier hash (ADR-0063 D2 (e) already
excluded `aud_flt_*`); so do all of `am_paula_t` and the ring's read index
in `am_bus_t`, whose values depend on the schedule. **Paula's digest** is
written by the bus at the record's close, as Denise's is: FNV-1a 64, in the
host's native little-endian byte order as `am_den_record_close` computes
Denise's, over `pa_n` (`uint16_t`) and, for each entry in record order,
`kind` (`uint8_t`), `hpos` (`uint8_t`), `outsample[0..3]` (`int8_t`) and
`vol[0..3]` (`uint16_t`) — `outsample` and `vol` both zero for a RESET
entry. The cursor is not part of the record and never enters it. The digest
travels in the closed-record FIFO entry beside Denise's (`am_den_closed_t`
gains `paula_digest`) and is hashed **immediately after Denise's record
digest and before the collision mask**. A reset-closed record contributes
both digests, Denise's then Paula's, to the pending reset-only list. **That
list lives in `am_machine_t` and persists across `am_machine_line` calls**
until the first barrier whose serial is greater than the record's, as
ADR-0066 D6 requires; it holds 128 digests (64 reset-closed records between
two barriers, each contributing two), and an overflow is
`AM_ERROR_CAPACITY` from `am_machine_line`, where the list is filled as
reset-closed records are popped, never a truncated hash (ADR-0066 D6;
ADR-0063 D5's barrier-hash check). There is no merge and no mask of Paula's.

### D5 — Structure checks and determinism

`tests/check_bus_discipline.sh` is retargeted: the stage's arithmetic and
the filter function in `am_paula.c` are called only from Paula's processing,
once per TAP; `am_bus_deliver_samples` is called only from `am_bus.c` and `am_machine.c`;
`am_chipset_audio_inputs` is called only from the TAP append in
`am_bus.c`; `aud_flt_*` appears nowhere outside `am_paula.c` and
`am_paula.h`; neither `am_chipset_audio_output` nor
`am_chipset_audio_filter` is defined or called anywhere in `src/machine`;
the TAP append sits in `enter_one_cck` after the chipset tick, the drive and
the hpos-0 delivery, under `cck % AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 0`.
The check of ADR-0046 D6 (R0438 condition C7) and the ADR-0045 A1 check are
rewritten to these. The determinism suites compare `am_paula_t`'s filter
state between instances (`am_paula_state_equal`), as they compared
`aud_flt_*` inside the chipset before.

## Amends — clauses of ratified texts this ADR changes (ratified with it)

- **ADR-0046 D2**: "in `enter_one_cck`, after a successful (`AM_OK`) tick,
  when a sink is attached and `timing->cck % 64 == 0` … the tap reads
  `am_chipset_audio_output` and MIXES" → the bus appends the stage's inputs
  at that clock and Paula's output produces the sample (ADR-0067 D2–D3); the
  bus calls `on_sample` from `am_bus_deliver_samples` at the hpos-0 hook, at
  the end of every step, at the sink's attach/detach and at the end of a
  machine reset; the sink's interface is unchanged.
- **ADR-0046 D2**, "so the bus gains no new state" → the cadence predicate
  stays stateless; the bus appends Paula's entries to the line record and
  holds the ring's read index.
- **ADR-0046 D2**, "a faulting cycle publishes no sample" → and a failure
  at an hpos-0 clock also leaves the closed record's samples undelivered
  until the next delivery point (D3, error paths).
- **ADR-0046 D2's Amendment A1 annotation**, "the tap's code block now
  also ADVANCES … the low-pass filter's own state, in `am_chipset_t`" → the
  filter's state is advanced by Paula's output, in `am_paula_t`.
- **ADR-0046 D6** (R0438 condition C7): "`am_chipset_audio_output(`
  appears in `src/machine/*.c` only in `am_bus.c`" → the stage's arithmetic
  in `am_paula.c` is called only from Paula's processing,
  `am_bus_deliver_samples(` only from `am_bus.c` and `am_machine.c`, and the
  retired accessor nowhere (D5).
- **ADR-0046 D6**, the host-mock bullet and obligation (2), "matching the
  summed representation at the tap instants" → matching the summed
  representation of each tap, delivered by the end of the step that executed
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
  does not zero it); Paula's output is its only mutator; the bus owns the
  cadence. The determinism coverage moves to `am_paula_state_equal`.
- **ADR-0045 Amendment A1.D4**, "It is declared LAST in the struct, and the
  position is a decision" → moot for the new machine: the state leaves
  `am_chipset_t`; the Frozen Reference keeps it.
- **ADR-0064 D2**, "Paula's output (ADR-0067) produces the sample one line
  later from them" → Paula's output produces the sample by the end of the
  tap's step on the host, and by the next barrier on cores (D3).
- **ADR-0063 D1 (1)** (as amended by ADR-0066): on cores the boundary also
  waits for Paula's output to process every pending record and the open
  prefix (D3); Paula's wait is not lagged to S+k−2.
- **ADR-0063 D1 (2)**, "the audio sink's per-sample call, which moves to
  Paula's output process" → the sample's computation moves to Paula's
  output; the sink call stays in the bus, at the delivery points of D3.
  **Citation correction** in the same clause: "the audio DMA request engine
  (ADR-0029, its delivery ADR-0056)" → "(ADR-0029)" — ADR-0056 is the
  Raspberry Pi 4's audio DMA delivery to the PWM FIFO, a Platform Output
  decision, not a part of the audio DMA request engine.
- **ADR-0063 D1 (4)**, "the Reference's arithmetic, one line behind" →
  the Reference's arithmetic, by the end of the tap's step on the host and by
  the next barrier on cores; Paula's output reads entries of the open
  record (D3 clause (b) on the host, clause (c) on cores), as ADR-0066's
  amendment of D1 (3) declared Denise's work from a record closed at the
  line's close.
- **ADR-0063 D2 (c)**, "`am_chipset_reset` zeroes the filter state, on
  machine reset and on the `RESET` instruction" → the bus process appends a
  RESET entry where the machine calls `am_chipset_reset`, and Paula's
  processing of it zeroes the filter.
- **ADR-0063 D2 (e)**, the hashed state "`am_bus_t` … by value" with its
  exceptions → also excepting the sample ring's read index; and the hash
  includes Paula's digest after Denise's (D4). **ADR-0063 D5**: the same
  digest.
- **ADR-0063 D4 (c)**: "a reset executed at the barrier is stamped at the
  head of the next line's record for Denise and Paula's output" → for
  Paula's entries, as for Denise's under ADR-0066, a machine reset is
  appended to the record open at the reset, before the timing rewinds, and
  closes it.
- **ADR-0063 Consequences**, "`den_tick`'s composition and the audio sink
  become processes" → `den_tick`'s composition and the audio output stage
  become processes; the sink call stays in the bus (D3).
- **ADR-0063 R-SK7** and **ADR-0066 D3's last two sentences** (the audio
  partition staying on and closing on the wrap): a consumer partitioning samples by field
  keys the partition on the step boundary that follows the wrap, not on the
  beam's frame (R-PA1).
- **ADR-0066 D1**, the by-name list of bus-side record state untouched by
  `am_chipset_reset` and `am_bus_reset` ("`line_serial`,
  `last_reset_key`, the two records") → also the sample ring's read index;
  the records now also carry Paula's entries (D2).
- **ADR-0066 D6** (the by-name hash order: serial, reset-only digests,
  record digest, mask): Paula's digest follows Denise's record digest,
  before the mask; the reset-only list carries both digests of each
  reset-closed record, Denise's first, and persists in `am_machine_t`
  across `am_machine_line` calls (D4).
- **R0518 `specs/denise_process.md` §1** (the record's and `am_bus_t`'s
  contents), **§2** (the barrier's hash order and the reset-only digests)
  and **§8** (the record pool and `am_bus_den_defer`): extended for the new
  machine by this ADR's D2–D4 and R0519's specification; the signatures are
  unchanged.

At ratification these clauses are annotated inline in ADR-0046, ADR-0045,
ADR-0064, ADR-0063 and ADR-0066, and R0518's specification carries an
extension note, in the project's inline amendment form.

## Alternatives

- **Produce samples only at the record's close** (revision 1) — rejected
  by attempt 1: a wrap step's tail taps move into the next field (fact 3).
- **Produce the open prefix only at barriers, on the host too** (revisions
  2–5 and 7) — rejected: a driver without barriers, the board among them,
  would receive samples up to a line late, breaking the premise of ADR-0056
  A3.5's bound and eroding A3.2(1)'s margin (attempt 6, finding 2); under
  §7.3 the board's exact queue (Historical Fidelity) ranks above one cursor
  compare per step (Performance). Revision 7 adopted it on a stricter rule
  than ADR-0066's, which attempt 6 showed the design itself did not follow.
- **A separate record pool for Paula** (revisions 2–5) — rejected by
  attempt 5: it changes `am_bus_den_defer`'s signature, which R0518's frozen
  test calls and cannot be retargeted (the Reference has no deferred
  schedule).
- **On cores, partition samples by stamp with no barrier wait** — possible
  for a consumer that orders samples by their stamps (R-PA1); left to
  ADR-0069, and the fallback if Decision (3) is not confirmed.
- **Paula's output calls the sink itself** — as the Roadmap's "(mix,
  filter, sink)" (§9B, line 290) and ADR-0063 D1 (2)'s "moves to Paula's
  output process" could suggest; rejected: ADR-0046 D2 gives the bus the
  call site, ADR-0066 D3 set the precedent (Denise produces rows, the bus
  delivers them), and on cores the HAL sink would be called from another
  core.
- **Keep the stage in the bus process** — rejected: Manifest v2.1 §17.3
  places Paula's output among the line-granular processes.
- **Move the channel state machines too** — rejected by ADR-0063 D1 (4).
- **Publish clamped, scaled samples** — rejected: the record would carry
  the stage's arithmetic instead of its inputs.

## Consequences

- No sample differs from the Reference's, and on the host each is delivered
  by the end of the same step as in the Reference, for every driver. The
  three titles' audio hashes and sample counts stay identical to golden, and
  the board's elastic controller sees the Reference's queue at every field;
  ADR-0056 is not touched.
- `am_chipset_t` loses 80 bytes; `am_den_record_t` gains Paula's list and
  digest; `am_machine_t` gains `am_paula_t` and the persistent reset-only
  list; `am_den_closed_t` gains Paula's digest. `sizeof(am_machine_t)` is re-measured and asserted at its sites (ADR-0054
  D5); the disk-block offset assertions in `src/hal/rpi4/main.c` are
  confirmed unchanged, since those fields precede `aud_flt_*`, the struct's
  last members.
- R0518's frozen test compiles and runs unchanged; its deferred-schedule run
  now exercises Paula's entries too.
- R0518's reset-only list, local to `am_machine_line`, discards a digest
  popped after a call's last barrier (attempt 3, finding 3); D4's persistent
  list corrects it (R-DN7).

## Residuals and decisions for Francesco

- **R-PA1** samples carry their stamps inside the process only. A harness
  that drives the bus without steps (`am_bus_elapse`, `am_bus_cpu_cycle`,
  `am_bus_settle`) receives them at line closes; a
  core schedule delivers them at barriers. Owner: ADR-0069's release (R0521,
  per R0517's release document), which must key any stamp partition on the
  step boundary that follows the wrap, not on the beam's frame; trigger: the
  exporter, presentation or the board's audio path consuming samples on a
  core schedule.
- **R-PA2** the Gate 3 sweep, under Manifest §36.2 (frozen release tests
  are never modified; per ADR-0066 R-DN2's rule they are retargeted to
  `aminds_reference` in CMake or replaced by R0519 tests, and the shared
  suites under `tests/machine` are amended where their assertions live):
  `tests/machine/test_audio_sink.c` (its mock asserts `cck % 64 == 0` at
  delivery and 64-clock spacing, reads the live accessor and a shadow
  filter), `tests/machine/test_iack_esync.c` (injects a failure from the
  sink call at a cadence clock), `tests/machine/test_audio_output.c`, the
  two audio checks of `tests/check_bus_discipline.sh`, R0498's frozen
  `test_audio_output_filter.c` (already linked to the Frozen Reference by
  R0518), `tools/refexport/refexport.c` (whose teardown closes the audio
  file before detaching the sink: detach first), and the frozen release
  tools `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` and
  `releases/R0459_Music_Stage_Valkyries/tests/host/valk_host_check.c`
  (step-driven: their samples arrive by the end of each step;
  `run_audiotap.c` reads the beam's `cck` inside `on_sample`, so its stamps
  move by up to one step, where the Reference stamped the tap's clock).
  R0518's frozen `test_denise_process.c` needs no change (D2). Owner: R0519
  Gate 3; trigger: Gate 3's entry, the sweep being its first step.
- **R-PA3** the reset-only list's 128 digests are a chosen bound, not a
  derived one: an API caller may call `am_machine_reset` any number of
  times between two barriers. Owner: the Scanline Skeleton milestone;
  trigger: any harness or driver that reaches the bound.
- **R-PA4** on cores, the audio sink's attach/detach and a machine reset are
  accepted only at a barrier's step boundary or before the first step, each
  then performing (iii) or (iv) synchronously, and refused otherwise (D3). Owner: *Components on Cores*; trigger: that milestone's Gate 0.
- **Decision for Francesco (1):** ratify D1–D5 and the Amends.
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
- **Decision for Francesco (3), a reading of Manifest v2.1 §17.3, needed
  for cores only:** confirm that the state the bus process publishes at a
  barrier includes the entries it appended between the line's end and the
  barrier's step boundary (D3 clause (c)). The host does not depend on it:
  it follows this ADR's clause (b), which produces exactly what ADR-0066's
  rule for closed records would, only earlier. On cores, without it, the
  open prefix is read only after its line closes, and the exporter keeps
  ε = 0 only by re-partitioning samples by stamp (ADR-0069). D3's clause (c)
  takes effect only if this is confirmed. **Recommended: confirm**; it may
  also wait for *Components on Cores* (register row D-0067-3).
