# ADR-0067 — Paula's output: the stage's inputs on the line record, the sample produced by the end of the step

- **Status:** **RATIFIED by Francesco 2026-10-03** ("ratifico l'ADR-0067"; revision 12) — Scanline Skeleton milestone, R0519, decision 5 of R0516's seven. Ten blind Gate 2 reviews preceded ratification; their history is in `releases/R0519_Paula_Output/docs/adr_history.md`, not here. The ratification adopts D3 clause (b) as the Scanline Skeleton's reading of Manifest v2.1 §17.3 on one thread. **This ADR amends ratified ADR-0046, ADR-0045 (D3, D4 and Amendment A1), ADR-0063, ADR-0064 (D2), ADR-0066 and R0518's finalised specification in the clauses §Amends lists; the ratification covers those amendments, annotated inline in the ratification commit.** Implements Manifest v2.1 §17.3 (Paula's output stage is a line-granular process), ADR-0063 D1 (4) and D2 (c). Decision (2) (§28.3, R-DN7) was approved by Francesco separately the same day ("Approvo la correzione dei due difetti latenti di R0518 (R-DN7)").
- **Scope:** the new machine's audio output stage (`src/machine`) and the audio sink's delivery, on the single-threaded schedules. The channel state machines stay in the bus process with their ADRs (ADR-0029, ADR-0041, ADR-0045 D1 and D3's `aud_outsample` store). ADR-0045 Amendment A1's filter arithmetic is kept **as code** and moves with its state. The Frozen Reference is untouched.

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
5. **The stage's state changes only at its entries and the record is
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

- **(a) a TAP entry** (kind 1) at every cadence clock, appended where the
  Reference calls the stage — after a successful chipset tick and drive
  step and after the hpos-0 delivery (`am_bus_deliver_samples`, then
  `am_bus_deliver_rows`), under `cck % 64 == 0`: `{hpos, outsample[4],
  vol[4]}`, the eight raw values the stage reads, the volumes unclamped.
  The bus obtains them through one const chipset function,
  `am_status_t am_chipset_audio_inputs(const am_chipset_t *, int8_t
  outsample[4], uint16_t vol[4])` in `am_chipset.c`, which replaces the
  retired accessor as the bus's only read of audio state; as the
  Reference's tap did on a non-`AM_OK` accessor, no TAP is appended if it
  fails (structurally unreachable on a composed machine);
- **(b) a RESET entry** (kind 2) at the machine's two calls of
  `am_chipset_reset`: on the `RESET` instruction, appended with Denise's
  `RESET_INSTR`, before `am_chipset_reset`; on a machine reset, appended
  with Denise's `RESET_MACHINE`, before the timing rewinds, and the record
  closes reset-closed.

Paula's output never writes the record: it is append-only during the line
(ADR-0063 D2) and read-only from its close (ADR-0066 §Amends, D1 (3):
"immutable from then on"; ADR-0066 §Amends: "Record N cannot change after
its close").

> **[Amendment A1 to ADR-0066 (R0526), RATIFIED by Francesco 2026-10-05.]** Restated and made checkable: R12 reads `am_paula.c`; Paula's TEST-ONLY writer `am_paula_test_append` is in the list of writers.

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

### D3 — Production and delivery, on the single-threaded schedules

**The rule.** Two clauses, each with its source:

- **(a) Closed records — ADR-0066's rule.** A closed record may be processed
  at any time: "The replay of line N runs after record N has closed … On
  cores it runs whenever Denise's process reaches record N", and "Record N
  cannot change after its close; … rows go to presentation, which is outside
  the published state. Row content and order, the delta and the hash are
  therefore identical between the host's replay at the line's close and a
  core's replay later" (ADR-0066 D2; ADR-0066 §Amends, "Why the host
  schedule is §17.3's and §4.4's"). That paragraph is ADR-0066's method: the host schedule is shown to be
  §17.3's by being identical, in rows, delta and hash, to a cores schedule
  that replays each closed record later, and §17.3's line-start clause is
  met because Denise publishes only at barrier N+1 (ADR-0066 §Amends,
  D1 (3)). Paula's records are the same records.
- **(b) The open record on a single-threaded schedule — this ADR's own
  extension of that method.** Where Paula's processing runs on the bus
  process's thread, Paula may also process the entries already appended to
  the open record, at any point where the bus process is stopped — between
  two of its steps, or inside the hpos-0 hook, which runs between two of its
  colour clocks. The text being read is Manifest v2.1 §17.3: at line start "Denise and
  Paula's output [receive] the bus process's line record", and Paula's output
  runs "beside them from published state", where what a component may
  observe is "any deterministic function of (a) the state published at the
  previous barrier, (b) its own writes in this line, (c) closed-form
  durations … and (d) the positioned writes and raises of processes
  scheduled before it in the line" (rule (d) is not invoked: §17.3 places
  Paula's output "beside" the bus process, not after it). The argument is
  this ADR's: each appended entry is never altered (D2, fact 5); Paula
  publishes nothing back to the bus process (fact 2); delivery to the sink
  is presentation. So record N's samples are the same deterministic
  function of record N whether computed from its entries as they are
  appended or from record N as published at barrier N, which line N+1 may
  consume under (a); their order and the barrier hashes are identical too.
  It is the rule's *function* form that makes this a reading rather than a
  deviation needing an erratum. Denise publishes record N's one output only
  at barrier N+1 (ADR-0066 §Amends, D1 (3)); Paula publishes nothing. **This
  is this ADR's reading of Manifest v2.1 §17.3, offered to Francesco under
  Decision (1)**: ADR-0066's method extended to entries of the open
  record. What separates it from a cores schedule
  is Manifest v2.1 §13.5: "Parallel execution is therefore allowed by
  construction wherever the barrier contract holds, and forbidden wherever a
  component would read another's *unpublished, non-derivable* state between
  barriers". §17.3 is met by equivalence on a single-threaded schedule where Paula reads
  only appended entries while the bus process is stopped (whether the same
  argument carries a cores barrier read is C-0067-CORES's question); §13.5 forbids the read
  wherever it would run in parallel with the bus process, which on one
  thread it never does; on cores, C-0067-CORES.

The audit *Independent Components* owes each process — "the component
observes nothing outside Manifest §17.3's rule (a)–(d) — a structural check,
not a test" (Roadmap v2.1 §9B, line 298) — is that milestone's to pass. This
ADR does not decide how: whether Paula's open-record reads on the host pass
its structural check, or Paula's host schedule must move to closed records
with consumers re-partitioning samples by stamp, is left to it as an open
question (register row A-0067-AUDIT).

Paula's output processes records **in serial order** and each record's
entries **in record order**, from a cursor it owns, `am_paula_t.cursor`
(the serial and the entry index next to process), so that no entry is
processed twice. A TAP entry produces one stereo sample by D1's arithmetic
and appends it, with the record's `(frame, vpos, serial)` and the entry's
`hpos`, to a **sample ring** Paula owns; a RESET entry zeroes `aud_flt_*`
and nothing else (the ring and the cursor are outside its reach). Paula's
processing function, `am_paula_process`, takes `am_paula_t`, a const record,
the number of entries to process and the ring's **free-slot count**, passed
by value by the bus (which owns the read index); if no slot is free, Paula
stops **before** the entry — cursor not advanced, filter untouched — and
sets her sticky flag `am_paula_t.ring_overflow`.

**The host schedule** processes, and the bus delivers, at these points:

- **(i) the record's close** (the hpos-0 hook, and the reset-closed record
  of a machine reset): every entry not yet processed;
- **(ii) the end of every `am_machine_step`**: the open record's entries
  appended so far. Every tap's sample is therefore delivered by the end of
  the step that executed the tap — facts 3 and 4 — for every step-driven
  driver: the exporter's `am_machine_line` (a sequence of steps), the
  board's guest loop, and the release tools that run on `am_machine_step`;
- **(iii) the audio sink's attach and detach**, in `am_bus_audio_attach`
  and `am_bus_audio_detach` themselves: every pending record and the open
  prefix, delivered to the current sink before the change, so the sink
  attached at a tap's clock is the one that receives it, as in the
  Reference (after (ii) nothing is pending between steps; this point
  matters for a harness that drives the bus without steps);
- **(iv) the end of `am_machine_reset`**: every pending record (the
  reset-closed one included) and the open prefix. On the board, /KBRST is
  taken in `ks_field` (`src/hal/rpi4/main.c`), between steps; a harness
  that resets from inside `on_frame` nests (iv) inside the hpos-0 hook,
  which is still exact: samples are delivered before rows, so the ring is
  empty, and the reset sequence's clocks (cck 1 to 20) hold no tap.

**Production and delivery alternate per record**: at every point, each
record's samples are delivered before the next record is processed, and
each record's samples before its row where both are delivered at one point.
**Re-entrancy**: `on_sample` must not call `am_bus_audio_attach`,
`am_bus_audio_detach` or `am_machine_reset`; a call made during a *sample*
delivery — from inside `on_sample` — returns `AM_ERROR_INVALID_ARGUMENT`, so
no sample is delivered twice or skipped. A reset from `on_frame`, during row
delivery, is admitted ((iv) above). The bus holds the delivering flag in
`am_bus_t`; it is zero at every barrier, outside the hash, and untouched by
`am_bus_reset`.

> **[Amendment A1 to ADR-0066 (R0526), RATIFIED by Francesco 2026-10-05.]** Kept: the row is released before `on_frame` is called (A1.D2 (c)).

The **bus** delivers the ring — `am_bus_deliver_samples`, `on_sample(ctx,
left, right)` for every produced, undelivered sample in order — at the
hpos-0 hook **before** `am_bus_deliver_rows`, after (ii), at (iii) and
(iv), and, on the deferred schedule, in `am_bus_den_wait`. With no sink attached the samples are released undelivered, so the
filter runs as A1 requires. **The ring**: Paula owns the slots, the write
index and `ring_overflow`; the bus owns the read index, in `am_bus_t`
(ADR-0066 D3's split, §15.6). On the host, `bus_den_open` guards a slot on
Paula's cursor as well as Denise's pending count, and `am_paula_process`
refuses a record ahead of an unfinished cursor record, so a run that
continues after a ring-overflow `AM_ERROR_CAPACITY` cannot overwrite
Paula's unprocessed entries. **Its depth**: by the alternation, at most one
record's TAPs (four) are pending at any delivery — `am_bus_den_wait`
included, which alternates per record too — eight on the error path below;
the ring holds 8. An overflow is therefore unreachable; the bus reads
`ring_overflow`, and the clock, the step, `am_machine_line`,
`am_machine_reset` and the attach/detach return it as `AM_ERROR_CAPACITY`.
No sample is ever dropped.

**The deferred schedule** (R0518 `specs/denise_process.md` §6 T5 and §8,
`am_bus_den_defer`, whose signature is unchanged because Paula's entries
ride in the same records) is single-threaded too: it skips (i) and (ii),
and Paula processes at `am_machine_line`'s boundary, unconditionally — every
closed record and then the open prefix, with no S+k−2 lag, since Paula has
no merge — and at (iii) and (iv); at the boundary each record's samples are
delivered before its row. It emulates a later production time, not cores'
concurrency. Because `am_bus_den_wait` is public and may be called after direct steps,
on the deferred schedule it also has Paula process **and the bus deliver**
each closed record's samples up to the same serial, alternating per record
and each record's samples before its row; if `ring_overflow` is set it
stops freeing slots, so no slot holding Paula's unprocessed entries is
reused, and the sticky flag is returned by the next step or
`am_machine_line` (its own signature, frozen by R0518, returns nothing). On
this schedule an attach or detach from `on_line` sends later records'
samples to the old sink: (iii)'s sink attribution is exact on the host
only, consistent with a schedule that emulates a later production
time. The barrier hashes and the per-boundary samples must equal the
host schedule's.

**A driver that does not step** — a harness calling `am_bus_elapse`,
`am_bus_cpu_cycle` or `am_bus_settle` directly — receives samples at line
closes and at (iii) and (iv). The board's bring-up tone stage
(`src/hal/rpi4/main.c`, under `AMINDS_BRINGUP_STAGES`, off by default) is
one: it refills its ring with one 64-clock `am_bus_elapse` per sample, an
assumption R-PA2 corrects.

**Error paths.** A step that fails returns before (ii); an
`am_machine_reset` that fails before its end skips (iv); a failure at an
hpos-0 clock returns after the record's close but before the delivery. In
each case the samples produced stay in the ring, undelivered, until the next
delivery point, or for ever on an aborted run.

**The lag is within Manifest v2.1 §17.6's disclosure**, "Paula's samples
are synthesised one line behind the bus process, which changes no sample",
read as an upper bound: on the host they are produced by the end of the
tap's step. On the deferred schedule they are produced at the first
`am_machine_line` boundary at or after the tap's line end — up to one line
and a step later, and more inside a k-line step; that exceeds §17.6's "one
line" only on this test-only schedule, which changes no sample.

**Cores** are outside this decision (Roadmap v2.1 §9B: the Scanline
Skeleton is "single core, deliberately"). Clause (a) holds there unchanged.
What *Components on Cores* must decide for the open record — read at a
barrier's step boundary under a reading of Manifest v2.1 §17.3 that a
barrier publishes the entries appended between the line's end and that
boundary, or read only after the line closes with consumers re-partitioning
samples by stamp (ADR-0069) — together with the sink's attach/detach and the machine reset between barriers, the
ring's depth, a record slot's reuse only once both Denise and Paula have
finished with it, and the fate of ADR-0066 R-DN4's compaction branch
("records without entries are compact"), which no longer applies as written
because every record now carries three or four TAP entries — it must compact
records holding only TAPs or fall away — is recorded as the constraint
C-0067-CORES.

Paula's duties run only on a bus composed with Denise's process, because
they share its record machinery; `am_machine_init` always composes both.
`am_paula_process` reads only `am_paula_t`, the const record and the values
passed to it, so ADR-0063 D5's "a debug build asserts no other read" is met
structurally, as ADR-0066 met it for Denise.

### D4 — The hash

The filter state remains outside the barrier hash (ADR-0063 D2 (e) already
excluded `aud_flt_*`); so do all of `am_paula_t` and the ring's read index
in `am_bus_t`, whose values depend on the schedule. **Paula's digest** is
written by the bus at the record's close, as Denise's is: FNV-1a 64, in the
host's native little-endian byte order as `am_den_record_close` computes
Denise's, over `pa_n` (`uint16_t`) and, for each entry in record order,
`kind` (`uint8_t`: TAP 1, RESET 2), `hpos` (`uint8_t`), `outsample[0..3]`
(`int8_t`) and `vol[0..3]` (`uint16_t`) — `outsample` and `vol` both zero for
a RESET entry. The cursor is not part of the record and never enters it. The
digest travels in the closed-record FIFO entry beside Denise's
(`am_den_closed_t` gains `paula_digest`) and is hashed **immediately after
Denise's record digest and before the collision mask**. A reset-closed
record contributes both digests, Denise's then Paula's, to the pending
reset-only list. **That list lives in `am_machine_t` and persists across
`am_machine_line` calls** until the first barrier whose serial is greater
than the record's, as ADR-0066 D6 requires; it holds 128 digests (64
reset-closed records between two barriers, each contributing two), and an
overflow is `AM_ERROR_CAPACITY` from `am_machine_line`, where the list is
filled as reset-closed records are popped, never a truncated hash (ADR-0066
D6; ADR-0063 D5's barrier-hash check). There is no merge and no mask of
Paula's.

> **[Amendment by ADR-0068 (R0520), RATIFIED by Francesco 2026-10-03.]** The list persists while the line stays attached; `am_line_attach` empties it, and with no line attached no digest is kept (ADR-0068 D1). On the deferred schedule Paula processes at `am_machine_line_advance`'s boundary, unchanged in content (ADR-0068 D2).

### D5 — Structure checks, test surface and determinism

`tests/check_bus_discipline.sh` is retargeted: `am_paula.c` joins the
participant loops of checks (2) and (3), as R0518 added `am_denise.c`; the
stage's arithmetic and the filter function in `am_paula.c` are called only
from `am_paula_process`, once per TAP; `am_bus_deliver_samples` is called
only from `am_bus.c` and `am_machine.c`; `am_chipset_audio_inputs` is called
only from the TAP append in `am_bus.c`; within `src/machine`, `aud_flt_*`
appears only in `am_paula.c` and `am_paula.h`, and neither
`am_chipset_audio_output` nor `am_chipset_audio_filter` is defined or
called; the TAP append sits in `enter_one_cck` after the chipset tick, the
drive and the hpos-0 delivery, under
`cck % AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 0`. The check of ADR-0046 D6
(R0438 condition C7) and the ADR-0045 A1 check are rewritten to these.

**Test-only surface**, as ADR-0066 named its continuation: R0519's suite
reaches the capacity paths through `am_paula_test_append` (a TAP or RESET
appended outside the bus's call sites) and `am_paula_test_shrink_ring` (a
ring smaller than 8), both declared under a test-only header section and
confined by a D5 check to tests. The determinism suites compare
`am_paula_t`'s filter state between instances (`am_paula_state_equal`), as
they compared `aud_flt_*` inside the chipset before.

## Amends — clauses of ratified texts this ADR changes (ratified with it)

- **ADR-0046 D2** (declared under Manifest §6.3 and §14.4, as ADR-0066 did
  for ADR-0044 D2): "in `enter_one_cck`, after a successful (`AM_OK`) tick,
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
  in `am_paula.c` is called only from `am_paula_process`,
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
  later from them" → on the single-threaded schedules Paula's output
  produces the sample by the end of the tap's step (D3); on cores, at most
  one line behind (§17.6), its timing C-0067-CORES.
- **ADR-0063 D1 (2)**, "Two things are removed from the loop and nothing is
  added" → the bus process also gains a delivery of produced samples at the
  end of every step on the host (D3 (ii)); the mix goes through the moved
  side table, so ADR-0046 D2's "never a hardcoded channel list" stays true.
- **ADR-0063 D1 (2)**, "the audio sink's per-sample call, which moves to
  Paula's output process" → the sample's computation moves to Paula's
  output; the sink call stays in the bus, at the delivery points of D3.
  **Citation correction** in the same clause: "the audio DMA request engine
  (ADR-0029, its delivery ADR-0056)" → "(ADR-0029)" — ADR-0056 is the
  Raspberry Pi 4's audio DMA delivery to the PWM FIFO, a Platform Output
  decision, not a part of the audio DMA request engine.
- **ADR-0063 D1 (4)**, "the Reference's arithmetic, one line behind" →
  the Reference's arithmetic, by the end of the tap's step on the
  single-threaded schedules; Paula's output reads entries of the open record
  there (D3 clause (b)), as ADR-0066's amendment of D1 (3) declared Denise's
  work from a record closed at the line's close; on cores, at most one line
  behind (§17.6), its timing C-0067-CORES.
- **ADR-0063 D2 (c)**, "`am_chipset_reset` zeroes the filter state, on
  machine reset and on the `RESET` instruction" → the bus process appends a
  RESET entry where the machine calls `am_chipset_reset`, and Paula's
  processing of it zeroes the filter.
- **ADR-0063 D2 (e)**, the hashed state "`am_bus_t` … by value" with its
  exceptions → also excepting the sample ring's read index and the
  delivering flag (zero at every barrier); and the hash
  includes Paula's digest after Denise's (D4).
- **ADR-0063 D5**, "§17.3's four: published state; its own writes;
  closed-form durations; the positioned publications of processes scheduled
  before it" → for Paula's output on the single-threaded schedules, also the
  entries already appended to the open record, admitted by equivalence (D3
  clause (b)); the barrier hash includes Paula's digest (D4).
- **ADR-0063 D4 (c)**: "a reset executed at the barrier is stamped at the
  head of the next line's record for Denise and Paula's output" → for
  Paula's entries, as for Denise's under ADR-0066, a machine reset is
  appended to the record open at the reset, before the timing rewinds, and
  closes it.
- **ADR-0063 Consequences**, "`den_tick`'s composition and the audio sink
  become processes" → `den_tick`'s composition and the audio output stage
  become processes; the sink call stays in the bus (D3).
- **ADR-0063 R-SK7** and **ADR-0066 D3's last two sentences** (the audio
  partition staying on and closing on the wrap): a consumer partitioning
  samples by field keys the partition on the step boundary that follows the
  wrap, not on the beam's frame (R-PA1).
- **ADR-0066 D1**, the by-name list of bus-side record state untouched by
  `am_chipset_reset` and `am_bus_reset` ("`line_serial`,
  `last_reset_key`, the two records") → also the sample ring's read index
  and the delivering flag; the records now also carry Paula's entries
  (D2).
- **ADR-0066 D2**, "Records in flight", "a queue whose depth bounds how far
  the bus process may run ahead of Denise" → … ahead of Denise and of
  Paula's output; and **ADR-0066 R-DN4**, the record queue's depth on cores,
  covers both consumers, and its branch "or records without entries are
  compact" no longer applies as written — every record carries Paula's TAP
  entries — and must compact records holding only TAPs or fall away
  (C-0067-CORES).
- **ADR-0066 D6** (the by-name hash order: serial, reset-only digests,
  record digest, mask): Paula's digest follows Denise's record digest,
  before the mask; the reset-only list carries both digests of each
  reset-closed record, Denise's first, and persists in `am_machine_t`
  across `am_machine_line` calls (D4).
- **R0518 `specs/denise_process.md` §1** (the record's and `am_bus_t`'s
  contents), **§2** (the barrier's hash order and the reset-only digests)
  and **§8** (the record pool and `am_bus_den_defer`): extended for the new
  machine by this ADR's D2–D4 and R0519's specification; the signatures are
  unchanged; §1's "its only effective entry is the reset" applies to
  Denise's list only, Paula processing a reset-closed record's TAPs before
  its RESET.

At ratification these clauses are annotated inline in ADR-0046, ADR-0045,
ADR-0064, ADR-0063 and ADR-0066, and R0518's specification carries an
extension note headed by the formula "The text below is R0518's as frozen",
in the project's inline amendment form.

## Alternatives

- **Produce samples only at the record's close** (revision 1) — rejected
  by attempt 1: a wrap step's tail taps move into the next field (fact 3).
- **Produce the open prefix only at barriers, on the host too** (revisions
  2–5 and 7) — rejected: a driver without barriers, the board among them,
  would receive samples up to a line late, breaking the premise of ADR-0056
  A3.5's bound and eroding A3.2(1)'s margin (attempt 6, finding 2); under
  §7.3 the board's exact queue (Historical Fidelity) ranks above one cursor
  compare per step (Performance).
- **A separate record pool for Paula** (revisions 2–5) — rejected by
  attempt 5: it changes `am_bus_den_defer`'s signature, which R0518's frozen
  test calls and cannot be retargeted (the Reference has no deferred
  schedule).
- **Decide the cores schedule's open-record timing here** (revisions 2–9)
  — deferred to *Components on Cores* (C-0067-CORES): the Scanline Skeleton
  runs on one core, and the cores timing turns on a reading of Manifest
  §17.3 that the milestone which first needs it can put to Francesco with
  its own design.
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
  by the end of the same step as in the Reference, for every step-driven
  driver. The three titles' audio hashes and sample counts stay identical to
  golden, and the board's elastic controller sees the Reference's queue at
  every field; ADR-0056 is not touched.
- `am_chipset_t` loses 80 bytes; `am_den_record_t` gains Paula's list and
  digest; `am_machine_t` gains `am_paula_t` and the persistent reset-only
  list; `am_den_closed_t` gains Paula's digest. `sizeof(am_machine_t)` is
  re-measured and asserted at its sites (ADR-0054 D5); the disk-block
  offset assertions in `src/hal/rpi4/main.c` are confirmed unchanged, since
  those fields precede `aud_flt_*`, the struct's last members.
- R0518's frozen test compiles and runs unchanged; its deferred-schedule run
  now exercises Paula's entries too.
- No record is empty any more (each carries its line's TAPs), so ADR-0066
  R-DN4's compaction branch must compact TAP-only records or fall away
  (C-0067-CORES).
- R0518's reset-only list, local to `am_machine_line`, has two latent
  defects that D4's persistent, bounded list corrects (R-DN7): a digest
  popped after a call's last barrier is discarded (attempt 3, finding 3),
  and digests past 64 are dropped silently (`if (n_reset < 64u)`, attempt 8,
  finding 4).

## Residuals and decisions for Francesco

- **R-PA1** samples carry their stamps `{frame, vpos, serial, hpos}` inside
  the process only. A driver that does not step (`am_bus_elapse`,
  `am_bus_cpu_cycle`, `am_bus_settle`) receives them at line closes. Owner:
  ADR-0069's release (R0521, per R0517's release document), which must key
  any stamp partition on the step boundary that follows the wrap, not on the
  beam's frame — and for that also needs the clock of that boundary, or a
  per-sample step index, which no stamp carries today; successor owner, if
  R0521 freezes first: the milestone that adopts a stamp consumer; trigger:
  a consumer of samples by stamp, which is C-0067-CORES's second option or
  A-0067-AUDIT's closed-records outcome.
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
  file before detaching the sink: detach first), the board's bring-up tone
  stage in `src/hal/rpi4/main.c` (refill on four or more free pairs, or
  drive with `am_machine_step`), and the frozen release tools
  `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` and
  `releases/R0459_Music_Stage_Valkyries/tests/host/valk_host_check.c`
  (step-driven: their samples arrive by the end of each step;
  `run_audiotap.c` reads the beam's `cck` inside `on_sample`, so its stamps
  move by up to one step, where the Reference stamped the tap's clock).
  R0518's frozen `test_denise_process.c` needs no change (D2). The ten shared
  determinism suites that compare chipsets through `am_chipset_state_equal`
  — `test_disk_fifo`, `test_denise_sprites`, `test_timing_master_clock`,
  `test_ports`, `test_machine_interrupts`, `test_machine_cia`,
  `test_blitter`, `test_machine_skeleton`, `test_audio_sink`,
  `test_serial_uart` — add `am_paula_state_equal`, or they lose the filter's
  coverage silently when `aud_flt_*` leaves the chipset. Owner: R0519 Gate 3; trigger: Gate 3's entry, the sweep being its first step.
- **R-PA3** the reset-only list's 128 digests are a chosen bound, not a
  derived one: an API caller may call `am_machine_reset` any number of
  times between two barriers. Owner: the Scanline Skeleton milestone;
  trigger: any harness or driver that reaches the bound.
- **C-0067-CORES** the cores schedule's open-record timing (a barrier read
  under a reading of Manifest v2.1 §17.3, or a read after the line closes
  with re-partition by stamp), the sink's attach/detach and the machine
  reset between barriers, the ring's depth, record-slot reuse gated on both
  consumers, and ADR-0066 R-DN4's compaction branch (D3, Cores). Owner:
  *Components on Cores*; triggers: that milestone's Gate 0, and for slot
  reuse also *Independent Components*' Gate 0, which owns "the copy
  discipline that lets the record cross a core" (Roadmap v2.1 §9B,
  line 296).
- **A-0067-AUDIT** an open question for *Independent Components*, whose
  audit is "a structural check, not a test" (Roadmap v2.1 §9B, line 298):
  whether Paula's open-record reads on the host (D3 clause (b)) pass it, or
  Paula's host schedule must move to closed records with consumers
  re-partitioning samples by stamp — which would also require amending
  ADR-0056 A3.1/A3.5 for the board's queue. Owner: *Independent
  Components*; trigger: its Paula release's Gate 0.
- **Decision (1) — RATIFIED 2026-10-03:** D1–D5 and the Amends, **including
  D3 clause (b) as the Scanline Skeleton's reading of Manifest v2.1 §17.3 on
  one thread**: Paula's output may process entries already appended to the
  open record wherever the bus process is stopped, because the result is
  identical to processing each record after its line closes, and §17.3's
  rule is a deterministic function of published state, which that result
  is. The rejected alternative is the closed-records reading — ADR-0066's
  ratified equivalence applied to Paula's entries, unextended — under which
  the exporter must re-partition samples by stamp (R-PA1) **and** the
  board's queue misses up to four pairs at its field sample, so ADR-0056
  A3.1/A3.5 must be amended and A3.2(1)'s margin reassessed (blind review
  attempt 6, finding 2). §17.3's literal publication reading — records only
  after their barrier — is unworkable for the board, which has no barriers,
  and is not offered. Whether *Independent Components*' later
  structural audit accepts clause (b) is left open to that milestone
  (A-0067-AUDIT).
- **Future implications.** The cores schedule (C-0067-CORES) and the later
  structural audit (A-0067-AUDIT) are where this ADR's single-threaded
  choices are revisited.
- **Decision (2), Manifest §28.3 — APPROVED 2026-10-03:** R0518's reset-only digest
  list has two latent defects — a digest popped after a call's last barrier
  is dropped from the hash, and digests past 64 between two barriers are
  dropped silently — neither reachable on today's paths (R-DN7). D4 rewrites
  the same list, persistent and bounded with a status error, which corrects
  both. §28.3 admits a minor correction that changes no architectural
  behaviour into an active release only if explicitly approved.
  **Recommended: approve their inclusion in R0519**, because D4 rewrites
  that list anyway and a separate release would have to be serialised
  before R0519's Gate 3 for the same lines. The alternative is its own
  release, opened and frozen before R0519's Gate 3.
