# ADR-0067 — Paula's output: the stage's inputs on the line record, the sample produced by the end of the step

- **Status:** **RATIFIED by Francesco 2026-10-03** ("ratifico l'ADR-0067"; revision 12) — Scanline Skeleton milestone, R0519, decision 5 of R0516's seven. Ten blind Gate 2 reviews preceded ratification; their history is in `releases/R0519_Paula_Output/docs/adr_history.md`, not here. The ratification adopts D3 clause (b) as the Scanline Skeleton's reading of Manifest v2.1 §17.3 on one thread. **This ADR amends ratified ADR-0046, ADR-0045 (D3, D4 and Amendment A1), ADR-0063, ADR-0064 (D2), ADR-0066 and R0518's finalised specification in the clauses §Amends lists; the ratification covers those amendments, annotated inline in the ratification commit.** Implements Manifest v2.1 §17.3 (Paula's output stage is a line-granular process), ADR-0063 D1 (4) and D2 (c). Decision (2) (§28.3, R-DN7) was approved by Francesco separately the same day ("Approvo la correzione dei due difetti latenti di R0518 (R-DN7)").
- **Scope:** the new machine's audio output stage (`src/machine`) and the audio sink's delivery, on the single-threaded schedules. The channel state machines stay in the bus process with their ADRs (ADR-0029, ADR-0041, ADR-0045 D1 and D3's `aud_outsample` store). ADR-0045 Amendment A1's filter arithmetic is kept **as code** and moves with its state. The Frozen Reference is untouched.

> **Amendment A1 (R0527) RATIFIED by Francesco 2026-10-06** ("ratifico A1 ad ADR-0067, A sì", revision 3) — see the end of this document.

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
   > **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Restated exactly: **no value the stage computes is read by the bus process's state transitions**; what the bus reads of Paula is the sample (to the sink: presentation), a latched capacity flag and monotonic counters, each a guard or a protocol that fails a step or decides *when*, never what (A1.D1–D2, the table of Context 3). There is nothing to merge at the barrier, as before.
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

> **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Restated as Context fact 2's annotation; the bus reads four words at fourteen sites and one word at wiring (fifteen sites), listed in A1.D1 and pinned by R15; the argument of (b) needs only that none is a decision input (A1.D2).

> **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** The sentence stands as the ADR's reading of the open-record read; it is **extended, on the Denise precedent, to the back-edges**: "publishes nothing" is true of what she publishes at a barrier and merges; the bus's reads of her flag and counters are not publications (A1.D2, *What this form is under §17.3 and §16.4*), and the Manifest sentence it echoes (`Aminds_Development_Manifest_v2.1.md:1976`) is **not edited**: ratification creates no deviation and no erratum is owed.

The audit *Independent Components* owes each process — "the component
observes nothing outside Manifest §17.3's rule (a)–(d) — a structural check,
not a test" (Roadmap v2.1 §9B, line 298) — is that milestone's to pass. This
ADR does not decide how: whether Paula's open-record reads on the host pass
its structural check, or Paula's host schedule must move to closed records
with consumers re-partitioning samples by stamp, is left to it as an open
question (register row A-0067-AUDIT).

> **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Decided by Francesco, 2026-10-06: Paula's open-record reads pass on one core, and the closed-records schedule moves to *Components on Cores* (A1.D3).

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

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **Withdrawn for a logged machine** (D4; Q3, ratified): from inside any sink callback of a logged machine `am_machine_reset`, `am_machine_step`, attach and detach return `AM_ERROR_INVALID_ARGUMENT` and change nothing. Kept for a machine without a log (R-PA5 stays open there).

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

> **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** The six reads of the flag are `am_bus.c:296, 910, 1317` and `am_machine.c:259, 329, 1287` (`am_machine_line` returns it through `am_machine_line_advance`'s step and its deferred boundary); the margin is measured (A1 Context 4); R15 (c) pins that each read is a failure or a stop.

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

> **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Restated and made checkable: R12 (the record `const`), R15 (e) (the six members read) and R1 (no identifier of another process); the free-slot count is the bus's read of `samples_produced` (class B).

> **[Annotated by ADR-0079 (R0540), RATIFIED by Francesco 2026-10-11 ("A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a).").]** **On a cores schedule Paula's output runs on core 0 at exactly the serial schedule's processing points** (D3 (i)-(iv): the record's close, the end of every successful step, the sink's attach and detach, the end of the machine reset); only Denise's replay is deferred (ADR-0079 D2.6 (c), D2.8). The closed-records reading stays rejected: the exporter's field partition is the Oracle's input. A delivery-point test with mutants is owed by R0541's Gate 3. ADR-0067 D3 clause (b) continues to apply.

> **[Annotated by ADR-0080 (R0541), RATIFIED by Francesco 2026-10-11 ("A-Q2: (a); A-Q1: sì a tutti i gruppi.").]** **Closed for the host** (ADR-0080 D8, Amends row 7): Paula stays on core 0 and runs the serial schedule's processing points (the close, the end of every successful step, the audio sink's attach and detach, the end of the machine reset); both `den_defer` gates are split, and a drain function (D8.4) empties the replay queue before any point that reads Denise's state. The equality of her output between the serial and the cores schedule is proved by T-SINKS.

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
  > **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** A-0067-AUDIT's closed-records outcome is **not** the outcome (A1.D3); owner moves to *Components on Cores* with the closed-records schedule; consumer check done at Gate 0 (S8): none in `src/` or `tools/` (only a test reads two stamps).

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **For a logged machine** the samples are received at the next drain — the next step's end, a reset's end, a sink's attach or detach, or when the log fills (ADR-0072 D3, D5).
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
  > **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Restated with the formula, the rate of resets, the failure mode run and the position (A1.D4); stays OPEN.
- **C-0067-CORES** the cores schedule's open-record timing (a barrier read
  under a reading of Manifest v2.1 §17.3, or a read after the line closes
  with re-partition by stamp), the sink's attach/detach and the machine
  reset between barriers, the ring's depth, record-slot reuse gated on both
  consumers, and ADR-0066 R-DN4's compaction branch (D3, Cores). Owner:
  *Components on Cores*; triggers: that milestone's Gate 0, and for slot
  reuse also *Independent Components*' Gate 0, which owns "the copy
  discipline that lets the record cross a core" (Roadmap v2.1 §9B,
  line 296).
  > **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Carried, with additions: the move of the flag reads to the barrier or their being unfireable, the counters' ordering, and the replacement of class D by that milestone's schedule (R-PA6); the row's text names the ring's depth, not the reads, so A1 states the addition.

  > **[Annotated by ADR-0079 (R0540), RATIFIED by Francesco 2026-10-11 ("A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i gruppi, 256; Manifest: (a).").]** **Carried, with ADR-0079's decisions** (the ring's depth, the Paula-cursor guard and the barrier-or-line-start question stay ADR-0080's to implement): Paula stays on core 0 and runs the serial schedule's processing points; the queue is 256 deep with a wait at the next line's start; the reset and sink-sync drains have per-progress deadlines (ADR-0079 D2.6 (c), (e); D10, R-DN4 and C-0067-CORES stay OPEN for ADR-0080's items, D2.12).

  > **[Annotated by ADR-0080 (R0541), RATIFIED by Francesco 2026-10-11 ("A-Q2: (a); A-Q1: sì a tutti i gruppi.").]** **C-0067-CORES closes at R0541's freeze** (ADR-0080 D8 and T-SINKS, Amends row 7).

- **A-0067-AUDIT** an open question for *Independent Components*, whose
  audit is "a structural check, not a test" (Roadmap v2.1 §9B, line 298):
  whether Paula's open-record reads on the host (D3 clause (b)) pass it, or
  Paula's host schedule must move to closed records with consumers
  re-partitioning samples by stamp — which would also require amending
  ADR-0056 A3.1/A3.5 for the board's queue. Owner: *Independent
  Components*; trigger: its Paula release's Gate 0.
  > **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** DECIDED by Francesco, 2026-10-06; closes at the freeze (A1.D3).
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
  > **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** Accepted on one core by Francesco's decision of 2026-10-06; the cores are *Components on Cores*'.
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

## Amendment A1 (R0527) — Paula's back-edges: the complete read set, the form, and what the audit decided

**Status: RATIFIED by Francesco 2026-10-06 ("ratifico A1 ad ADR-0067, A sì"; revision 3), with his decision A: the form of Paula's back-edges accepted, the same as Denise's.** Drafted by R0527 (`releases/R0527_Paula_Output/`); the ratified text is revision 3, tree `9492748b` (`src/`, `include/`, `tools/`, `tests/`, `reference/` and `golden/` are R0530's `3ebcf283`). The Gate 0 record is `releases/R0527_Paula_Output/docs/gate0_research.md` (cited **S1–S12**), its scratch experiments are in `releases/R0527_Paula_Output/docs/gate0_scratch/` (**X1–X6**), the specification is `releases/R0527_Paula_Output/specs/paula_output.md` and the citation and sweep check is `releases/R0527_Paula_Output/docs/check_citations.py` (it searches every quotation of this text in the lines it cites and recomputes the read set of Context 3 from the tree; it shows that a text is at the lines cited, never that a claim follows from it). The Gate 2 history is in `releases/R0527_Paula_Output/docs/adr_history.md`, not here. Line references to ADR-0067 and ADR-0066 are to those texts as drafted, before the annotations of the ratification commit. Manifest §6.3: the form of the reads across Paula's boundary is core architecture; this text amends clauses of ADR-0067, annotates its register rows and restates register rows. Inferences are marked **[inferred]**, derivations from code reading that were not run **[derived]**. Authority (Manifest §11.1): Manifest, then the Release Document, then this amendment, then the specification.

### A1 — Context

1. **What the ratified text says, and that it says two things.** ADR-0067 Context fact 2: "**Nothing the stage computes is read by the bus process**, so there is nothing to merge at the barrier." (`0067:22-23`). D3 clause (b)'s third premise, the one the equivalence argument for the open record rests on: "Paula publishes nothing back to the bus process (fact 2); delivery to the sink is presentation" (`0067:144-146`). The same Decision D3, a few paragraphs on, says the opposite of the second clause for the flag: "An overflow is therefore unreachable; the bus reads `ring_overflow`, and the clock, the step, `am_machine_line`, `am_machine_reset` and the attach/detach return it as `AM_ERROR_CAPACITY`." (`0067:234-236`) — and it has the bus deliver the ring: "The **bus** delivers the ring" (`0067:221`). So the ADR is not silent about the bus reading Paula; its two sentences do not agree, and no sentence says what the bus reads. A-0067-BACKEDGE (R0523's F5) is the register row for that. **The Manifest carries the same sentence:** the barrier bullet of §17.3 ends "Paula's output publishes nothing back." (`Aminds_Development_Manifest_v2.1.md:1976`), the bullet in which Denise "publishes" her collision deltas. ADR-0067's two sentences restate it; how the form stands under it is stated once, in *What this form is under §17.3 and §16.4* below, and put to you in Decision A.
2. **What R0523 listed, and what the tree holds.** R0523's F5 names "`paula.ring_overflow`, `paula->cursor.serial`, `samples_produced`" (`R0523_Independent_Components_Gate0.md:45`), at `am_bus.c:296, 910, 1223, 1294, 1314, 1455` and `am_machine.c:259, 329, 1287`. The complete set (Context 3) is **four words read at run time and one at wiring, at fifteen sites**: `cursor.serial` at six places rather than two, `cursor.entry` (not named) and `samples_produced` through two accessors as well as by name. ADR-0066 Amendment A1 says "Paula's three edges stay R0527's." (`0066:302`); that sentence counted the words F5 named, and stays as ratified (Register, E-IC-CITE).
3. **The read set, complete — method and result.** *What is being swept for:* Paula's words are the members of `am_paula_t` (`am_paula.h:62-84`): `aud_flt_bq`, `aud_flt_op`, `ring`, `samples_produced`, `cursor` (`serial`, `entry`), `ring_w`, `ring_cap`, `ring_overflow`, `initialized`. A unit outside `am_paula.c` can read one only by naming the member (after `->` or `.`), by calling one of the unit's functions, or by copying the struct. *Sweep:* (i) for each member name, the comment-stripped code of every `.c` and `.h` under `src/`, `include/` and `tools/` but `am_paula.c` and `am_paula.h` (the type's own definition) and, for the names Denise also has (`ring`, `ring_w`, `ring_overflow`, `cursor`-like cursors), `am_denise.c`/`am_denise.h`, which are Denise's — and which the script asserts name nothing of Paula's in code, apart from the one `#include` that gives the record its Paula list type (`am_denise.h:13`); (ii) every use of the word `paula` outside `am_paula.c` in code; (iii) every call of the unit's three functions that are reached from outside (`am_paula_process`, `am_paula_ring_free`, `am_paula_sample_at`); (iv) the type name `am_paula_t` (a whole-struct copy). The command is the one the script runs (`git ls-files src include tools`, comments blanked across lines); `LC_ALL=C grep -rnwE "paula" src include tools --include=*.c --include=*.h` gives (ii) by hand. **Result: fifteen sites in `am_bus.c` and `am_machine.c`, and nowhere else** — `src/hal`, `tools/`, `am_chipset.c`, `am_denise.c` hold none. `am_paula_t` is named outside the unit as a pointer, once (`am_bus.c:1447`, `am_paula_t *p = bus->paula;`) and as the member `paula` of `am_machine_t` (`am_machine.h:150`), never copied by value. **Tests are outside this sweep**: 25 test files name `paula` (`LC_ALL=C grep -rlw "paula" --include=*.c --include=*.h tests releases`: 22 under `tests/machine/` and the tests of R0519, R0520 and R0530); they read Paula's words outside the machine's schedule, by member name through a receiver spelled `paula` (R0519's `test_paula_output.c` and R0520's `test_hal_boundary.c` at least) or through the accessors or a shadow instance (`tests/machine/test_audio_sink.c:149`, `:174`) — the same standing as ADR-0066 A1.D4's item (4) for Denise. None is part of the machine and none is dispositioned one by one.

   The complete read set of Paula's words outside `am_paula.c` (**fifteen sites by name and two through accessors**; the script recomputes the fifteen and the two calls from the tree):

| class | word | site | function | the line |
|---|---|---|---|---|
| A | `ring_overflow` | `am_bus.c:296` | `enter_one_cck` | `if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) {` |
| A | `ring_overflow` | `am_bus.c:910` | `bus_audio_change` | `if (bus->paula != NULL && bus->paula->ring_overflow) {` |
| A | `ring_overflow` | `am_bus.c:1317` | `am_bus_den_wait` | `if (bus->paula != NULL && bus->paula->ring_overflow) break;` |
| A | `ring_overflow` | `am_machine.c:259` | `am_machine_reset` | `if (machine->paula.ring_overflow \|\| machine->chipset.den_record_overflow) {` |
| A | `ring_overflow` | `am_machine.c:329` | `am_machine_step` | `if (machine->paula.ring_overflow \|\| machine->chipset.den_record_overflow) {` |
| A | `ring_overflow` | `am_machine.c:1287` | `am_machine_line_advance` | `if (machine->paula.ring_overflow) {` |
| B | `samples_produced`, `ring_cap` | `am_bus.c:1461` | `bus_pa_through` | `st = am_paula_process(p, rec, rec->pa_n, am_paula_ring_free(p, bus->paula_ring_r));` — the read is `am_paula_ring_free`'s (`am_paula.c:405-413`) |
| B | `samples_produced`, the slot | `am_bus.c:1482` | `am_bus_deliver_samples` | `while (am_paula_sample_at(bus->paula, bus->paula_ring_r, &s)) {` — the read is `am_paula_sample_at`'s (`am_paula.c:415-422`) |
| C | `cursor` | `am_bus.c:1226` | `bus_den_open` | `if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {` |
| C | `cursor` | `am_bus.c:1297` | `am_bus_den_defer` | `if (bus->paula != NULL && bus->paula->cursor.serial < bus->den_serial) return AM_ERROR_INVALID_ARGUMENT;` |
| D | `cursor` | `am_bus.c:1450` | `bus_pa_through` | `while (p->cursor.serial <= last) {` |
| D | `cursor` | `am_bus.c:1451` | `bus_pa_through` | `uint64_t s = p->cursor.serial;` |
| D | `cursor` | `am_bus.c:1463` | `bus_pa_through` | `if (st != AM_OK \|\| p->cursor.serial == s) return; /* the ring is full, or the open prefix is done */` |
| D | `cursor` | `am_machine.c:281` | `machine_paula_idle` | `return m->paula.cursor.serial == m->bus.den_serial` |
| D | `cursor` | `am_machine.c:282` | `machine_paula_idle` | `&& m->paula.cursor.entry == m->bus.den_recs[m->bus.den_open].pa_n` |
| D | `samples_produced` | `am_machine.c:283` | `machine_paula_idle` | `&& m->paula.samples_produced == m->bus.paula_ring_r;` |
| E | `initialized` | `am_bus.c:1415` | `am_bus_paula_start` | `if (!paula->initialized) {` |

   *Reading the table.* **A** is the latched flag, six sites: Paula sets `ring_overflow` when a TAP finds no free slot and stops **before** the entry (`am_paula.c:355-358`: `free_slots == 0u`, flag set, `AM_ERROR_CAPACITY`, cursor and filter untouched); every read converts the latch into a failure or a stop. **B** is the bus's reads of the producer's monotonic counter through the unit's two accessors: `am_paula_ring_free` (`am_bus.c:1461`; `am_paula.c:405-413`, which reads `samples_produced` and `ring_cap`) computes the free-slot count the bus passes **by value**, and `am_paula_sample_at` (`am_bus.c:1482`; `am_paula.c:415-422`, which reads `samples_produced` and the slot) is the delivery loop's. **C** is the slot-return predicate, Paula's half: ADR-0066 A1.D3 states it once and R14 (b) already pins `bus_den_open`'s text; the second site is a test-only schedule switch's precondition. **D** is the call protocol of the open-record schedule: which record to hand Paula next, when to stop, and a shortcut for when a call would do nothing. The third `cursor.serial` read (`am_bus.c:1463`) shares its line with the one read of the return status of `am_paula_process`, which A1.D1 (D) classifies. **E** is wiring. **Paula reads nothing of the bus**: the free-slot count arrives by value, so — unlike Denise (ADR-0066 A1.D4 (2): her overflow guard reads `ring_r`) — the unit makes no read of a word another unit writes except the record (Gate 0 S1.1); she reads no field of Denise's part of the record (S1.1).
4. **The depth theorem, and the margin it has.** ADR-0067 D3: "at most one record's TAPs (four) are pending at any delivery" (`0067:231-232`); the ring holds 8 (`am_paula.h:33`: `AM_PA_RING 8u`). **Measured (X1, the three titles at full length, instrumented builds whose F lines equal the golden):** the ring was **empty before every `am_paula_process` call** (`min_free_slots=8`, eight free of eight) and the most ever pending after a call was **4** (*State of the Art*) and **3** (the other two) — half the ring (`docs/gate0_scratch/r0527_x1_state_of_the_art.log`, `r0527_x1_capricorn_one.log`, `r0527_x1_workbench_13.log`). The flag and the guards are therefore unreachable on the acceptance set with a margin of four slots; they are **asserted by the ADR's argument, measured on three titles, and not otherwise reached** (R0519's frozen group (d), `test_paula_output.c:462-484`, reaches the flag with a ring shrunk to 2).
5. **The open-record read is how the samples are made, not an edge of the schedule (S4).** Samples produced from an **open** record: 69 % (*State of the Art*: 9,818,808 of 14,164,800), 96 % (*Capricorn One*: 12,756,054 of 13,282,107), 99.6 % (*Workbench 1.3*: 6,616,151 of 6,639,750). Of the calls of `am_paula_process`, 9,397,295 of 13,390,896, 12,546,411 of 16,291,147 and 6,615,266 of 8,487,267 are on an open record (X1). R0523's Q2 said what is at stake in plain words: "so the **literal** reading fails and the equivalence is a *proof by argument, confirmable by a differential test*" (`R0523_Independent_Components_Gate0.md:119`), and what the other answer would cost: "the exporter re-partitions samples by stamp (R-PA1 fires), ADR-0056 A3.1/A3.5 and A3.2(1)'s margin are amended" (`R0523_Independent_Components_Gate0.md:119`).
6. **What Francesco decided (2026-10-06), before this Gate 0.** Answering R0523's Q2: "Sì spostiamo in Components in Core" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:96`). The milestone state file records it as: "ADR-0067 D3 (b)'s equivalence argument passes the milestone's structural audit for Paula's open-record reads on one core; the closed-records schedule moves to *Components on Cores* (with C-0067-CORES) — R0527 audits and records it, no schedule change" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:96`). That is a decision about **Paula's reads of the record**; the bus's reads of Paula's words, which this amendment adds, are the second half of the same edge and were not before him (Decision A).
7. **R-PA3 (the reset-only digest list's 128).** ADR-0067's register: "the reset-only list's 128 digests are a chosen bound, not a derived one: an API caller may call `am_machine_reset` any number of times between two barriers." (`0067:566-568`). Gate 0 re-derived it (S6) and ran what happens at the bound (X5). The derivation is restated in A1.D4.

### A1 — Decision

**Terms.** *A decision input*, in this amendment's sense, is a read of a Paula word whose value, if it were different, would make a **row, a sample, a timing or a barrier hash different in a run that continues** — as against making a step fail, or a call do nothing. *Conforming run*: a run in which the depth theorem of Context 4 holds. *The form* is the one Francesco ratified for Denise (ADR-0066 Amendment A1, Decision (b)).

**A1.D1 — The read set is the fifteen sites of Context 3, in five classes; after A1 the bus process and the machine read Paula's words in exactly these ways.** (A) the latched flag `ring_overflow`, read at six sites, each of which fails the step or stops a loop and does nothing else (R15 (c) pins this textually); (B) the counter `samples_produced`, read through `am_paula_ring_free` and `am_paula_sample_at` at one call site each (R15 (a)); (C) the slot-return predicate on `cursor.serial`, at `bus_den_open` and at the test-only `am_bus_den_defer`; (D) the call protocol: `bus_pa_through`'s loop control (three reads of `cursor.serial`) and `machine_paula_idle` (`cursor.serial`, `cursor.entry`, `samples_produced`) and, in the same line as the third read (`am_bus.c:1463`), **the return status of `am_paula_process`** (`st`), the one read of a value the unit returns rather than of a word of hers: it carries her flag's own condition (`AM_ERROR_CAPACITY`, `am_paula.c:355-358`) and her argument, wiring and record guards (`AM_ERROR_INVALID_ARGUMENT` and `AM_ERROR_NOT_INITIALIZED`, `am_paula.c:328-338`, `:385`), and its only use is to stop `bus_pa_through`'s loop (`return;`; the function is `static void`, so nothing is returned, raised or stored from it), pinned by R15 (h); (E) `initialized`, once, at wiring. **R15 pins the list by function and count** (A1.D5); a read of any Paula word elsewhere fails it, and so does the loss of one of these (a stale entry, as R12's writer list does); so does any other use of the status (R15 (h)). "Elsewhere" is every `.c` under `src/` and `tools/`: R15 (b) walks them all with `find_files`, as (a) and (f) do, and (a) is closed-world over the unit's call surface (`am_pa_*(`, `am_paula_*(`), so a new caller of `am_paula_state_equal(`, `am_paula_test_shrink_ring(` or any other function of the unit fails as well.

**A1.D2 — The form (A-0067-BACKEDGE, Paula's part), aligned with ADR-0066 Amendment A1, reading (b).** What Francesco ratified for Denise: "the read asserts ADR-0066's depth theorem and decides nothing, a failure being a latched error and never a different row" (`0066:420`); "This is a ratified reading, not an audit result" (`0066:420`); and "It closes Denise's part of A-0067-BACKEDGE by Francesco's ratification of the form" (`0066:420`). Paula's reads fit it **in kind** class by class, and differ in **count** and in one structure:

- **Capacity guards that assert the depth theorem (A, C).** The flag (A) is the guard of Context 4 latched: it cannot be set in a conforming run, and if it is set, every read turns it into `AM_ERROR_CAPACITY`, a refused attach or detach, or a slot not freed — a failed step, never a different row or sample. The slot-return predicate (C) refuses to reuse a record slot Paula has not finished, raising `den_record_overflow` and returning (`am_bus.c:1226`; R14 (b) pins its text), so a run that continues after a ring overflow cannot overwrite her unprocessed entries (ADR-0067 D3: "On the host, `bus_den_open` guards a slot on Paula's cursor" (`0067:227-228`)). Neither decides anything in a conforming run; in a non-conforming one the run ends (the flag is permanent: its only clear is `am_paula_init`'s `memset`, `am_paula.c:316`, A1.D6 P7; so are Denise's, ADR-0066 A1.D6). **None of the six flag reads is at a barrier on the host**: five are at the bus process's own stop points (the closing clock, the end of a step, the end of a reset, an attach or detach, the deferred wait) and one at the deferred schedule's line boundary (`am_machine.c:1287`); on cores the reads become barrier-defined or unfireable, which is C-0067-CORES's, as the move of Denise's one read is R-DN4's.
- **The consumer's and the driver's reads of a monotonic counter (B, D).** `samples_produced` only ever grows, and `cursor` only as the pair `(serial, entry)` in lexicographic order (`cursor.entry` returns to 0 at each serial advance, `am_paula.c:389-392`, so it is monotonic only as the pair); each is written only by `am_paula_process` and `am_paula_init` (every occurrence outside the unit in the table is a read, and R15 (b) fails on any other). (B) is ADR-0066 A1.D4 (1)'s form — "the consumer's read of the producer's counter" (`0066:300`) — and the only value of it that enters Paula's unit is the free-slot count, which enters as the guard of `free_slots == 0u` and reaches zero only if the theorem fails. (D) is the **schedule**, which clause (b) ratified: it decides **when** Paula computes, not **what**. **The status read (`am_bus.c:1463`) belongs to (D):** its content is class (A)'s (`AM_ERROR_CAPACITY` is the flag's own condition, which the six flag reads turn into a failure), its use is class (D)'s (it stops the loop, silently: no value is returned, no flag is raised from it), so it is not a new kind of read and not a decision input in the Terms' sense on the ground the next bullet gives for (D); R15 (h) pins that it stays a bare stop. `machine_paula_idle` is a pure shortcut: when it is true the call it skips would find the cursor at the open record's last entry and the ring empty and would do nothing [derived: `am_paula.c:343` `while`, `:389`, `am_bus.c:1482`]; **X3** removes it (the call made at the end of every step: 43 times the calls on *Workbench 1.3*, 6 times on the other two) and the stamped sample stream, the F lines and the barrier lines are identical on the three titles (`docs/gate0_scratch/x3_results.txt`). (D) **disappears** when Paula owns her cursor on another core: it exists because of clause (b).
- **None is a decision input in the Terms' sense, on different grounds for different classes.** For (A) and (C) the effect is a failure, never a row, a sample, a timing or a hash in a run that continues. For (B) and (D) (the status of `am_paula_process` included) the effect is **when** Paula computes or a sample is delivered (a free-slot count that matters only at zero; a loop's control; a shortcut), and the Terms count a changed *timing*: were Paula not caught up at a delivery point, the field partition could observe it. So (B) and (D) are not non-inputs by their own text. They rest on **the schedule equivalence ADR-0067 D3 (b) ratified and Francesco accepted on one core** (A1.D3: a sample is the same function of its record whenever it is computed) **and on its two differentials, X2 and X3** — the stamped sample stream of the host schedule equals the line-boundary schedule's (open share ≤ 3.6 %, A1.D3 L2), at every checkpoint and at the host's exact total, and the idle shortcut removed changes nothing (`docs/gate0_scratch/x2_exact_total_results.txt`, `docs/gate0_scratch/x3_results.txt`) — which A1 states as the dependence and does not turn into a pin. The **value** claim is the one X4 tests: with the stage's arithmetic removed (every sample zero, ring, cursor, counters, flag, entries and digest untouched) the chain of **every barrier hash** (3,993,600, 3,744,735 and 1,872,000 barriers: `a89174040b58e68a`, `be5155802e6a2b05`, `4a1b0497da8984ee`) and every F line but the audio hash are identical to the baseline's on the three titles at full length (`docs/gate0_scratch/x4_results.txt`) — **no value Paula computes is read by the bus process's state transitions**. The control is real on two titles (the blind build's audio hash differs from golden in 11,115 of 12,800 and 11,021 of 12,000 fields, `docs/gate0_scratch/x4_control.txt`) and has **no power on *Workbench 1.3*, whose golden audio is silent**. That is shown by a computation and by a re-run, not by the blank line of the old control file. *The computation:* `golden/workbench_13/manifest.txt` has only three distinct audio-hash values, `c0ce52246295c0e3` (1,106 samples, 2,252 fields; first at `golden/workbench_13/manifest.txt:9`), `00ca81e70177f493` (1,107 samples, 3,746 fields; `golden/workbench_13/manifest.txt:10`) and `720b3b82f0fc7b43` (1,108 samples, 2 fields; `golden/workbench_13/manifest.txt:1484`), and each equals FNV-1a-64 (offset basis `RX_FNV_INIT`, `tools/refexport/refexport.h:74`) over that many all-zero 4-byte samples (`docs/gate0_scratch/x4_workbench_control_rerun.py`; the check recomputes it). *The re-run:* the all-zero build, rebuilt and run on *Workbench 1.3* at 6,000 fields, gives an audio hash that differs from golden in **0** of 6,000 fields, its barrier chain `4a1b0497da8984ee` equal to the baseline's (`docs/gate0_scratch/x4_workbench_control_rerun.txt`). So that title's evidence is the other two's. **What X4 does not show:** the paths where a flag or counter *decides* — they do not fire on these runs. Those are carried by R15 (c) (textual: every read of the flag is the condition of an `if` whose controlled statement is a return of `AM_ERROR_CAPACITY` or a `break`), by R0519's frozen group (d) and by T-FLAG (spec §5; to be written at Gate 3), which drives each of the six sites.

**What this form is under §17.3 and §16.4.** Manifest §17.3 admits within a line only a deterministic function of (a)–(d) and says "These dependencies are the line's only ones." (`Aminds_Development_Manifest_v2.1.md:1972`). It gives Paula's output the record at line start ("Denise and Paula's output the bus process's line record" (`Aminds_Development_Manifest_v2.1.md:1970`)) and places her to "run beside them from published state (Paula's one-line output lag is disclosed in §17.6 and changes no sample)" (`Aminds_Development_Manifest_v2.1.md:1972`); and it has "No cross-core wait inside a line" (`Aminds_Development_Manifest_v2.1.md:1977`). §16.4 applies every cross-component effect at a defined position, "never at a position that depends on which core ran what, or when" (`Aminds_Development_Manifest_v2.1.md:1920`). **Reads (A)–(E) are outside the literal of §17.3 (a)–(d)**, as Denise's read of `ring_r` is; and so is the open-record read, which R0523 said in so many words (Context 5). **The erratum question for (a)–(d) themselves** ("These dependencies are the line's only ones." (`Aminds_Development_Manifest_v2.1.md:1972`)) **is answered as it was for Denise.** ADR-0066 A1's ratification text calls her read of `ring_r` "a ratified reading, not an audit result" (`0066:420`), says it "is outside the literal of Manifest §17.3 (a)–(d)" (`0066:420`), and records no erratum (`0066:420`); the "no deviation, no erratum" that Decision A states is said of `:1976`'s sentence, and for `:1972` the frame is that same ratified reading, with the Manifest's sentence left as it is. A1 therefore does **not** call the audit "met": it states that the reads are accepted **as the form of a latched error and monotonic counters on one core**, which §16.3's "implicit communication paths" (`Aminds_Development_Manifest_v2.1.md:1911`) requires to be explicit — the register row was the only place they were written, and the ADR said the opposite. **Across cores nothing is claimed**: release/acquire ordering of the counters is necessary and not sufficient; determinism needs the value read to be defined by the barrier, or the guard to be unfireable (§16.4), and showing it is *Components on Cores*' work, carried by C-0067-CORES (Register). **A-0067-BACKEDGE's Paula part is therefore closed by ratification of this form (Decision A), not by an audit pass**; R15 pins the form, not the cores' argument.

**The Manifest's last sentence of the barrier bullet, and how the form stands under it.** The barrier bullet of §17.3 ends: "Paula's output publishes nothing back." (`Aminds_Development_Manifest_v2.1.md:1976`). *The reading A1 takes* is the one ADR-0066 A1 took for the neighbouring sentence on Denise: "Denise publishes only her collision deltas" (`0066:302`), with the ring's counters "are not among the items §17.3 lists as published" (`0066:302`), so not called published, and each read stated for what it is. The sentence is about what a process **publishes at the barrier**, the items the merge takes into the bus process's state; nothing of Paula's output enters the merge or is applied at a barrier, and her flag and counters are not published at a barrier either: the bus process reads them, on one core, at its own stop points (A1.D1), and no value that decides a row or a sample is among them (X4, and the classes of A1.D2). **This is a reading, not an audit result and not a literal satisfaction**, in the words ADR-0067 already used for the open-record read — "a reading rather than a deviation needing an erratum" (`0067:150-152`) — and Francesco ratified at Decision (1) as "D3 clause (b) as the Scanline Skeleton's reading of Manifest v2.1 §17.3 on one thread" (`0067:587-588`). **Does ratification create a deviation needing an erratum? No: on this reading it follows the Denise precedent (ADR-0066 A1 ratified its reading (b) with no erratum), and the Manifest's sentence stays as it is.** *The other reading, stated so that the choice is yours:* if "publishes nothing back" means that the bus process reads **no word** of Paula's at all, then the code does something the sentence forbids, at fifteen sites, and ratifying the form would be a standing deviation that needs an erratum to the sentence (a Manifest edit, yours alone, §6.3), with no code change, since the reads are what they are. A1 proposes the first reading; Decision A says so in plain words.

**Where Paula's edges differ from Denise's, stated so that "the same form" is not read further than it goes.** (1) **Count:** Denise's flag is read at **one** site (`bus_den_process`, R13 (h)); Paula's at **six**. The six are kept, listed and pinned, not reduced (Alternative 2). (2) Paula's unit makes no cross-unit read except the record; Denise's guard reads `ring_r`. (3) Paula's samples are delivered **by value** (`am_audio_sample_fn`, `void (*)(void *ctx, int16_t left, int16_t right)`, `am_audio_sink.h:87`), so Denise's lent row (A1.D2 (c), (e)) has no analogue and ADR-0066 A1.D8 (iv), a sink's retention of a borrowed pointer, has nothing to retain. (4) **Class D has no Denise counterpart**: Denise's replay runs at the hand-off on a closed record, Paula's cursor runs over the open one.

**A1.D3 — The open-record read: A-0067-AUDIT is decided (Francesco, 2026-10-06), and what the audit rests on.** The decision is quoted in Context 6. A1 records it with its evidence, in the milestone's own terms (Roadmap v2.1 §9B: "the audit that each reads nothing but its record (Manifest §17.3 (a)–(d)) and the copy discipline that lets the record cross a core" (`Aminds_Strategic_Roadmap_v2.1.md:296`), accepted as "the component observes nothing outside Manifest §17.3's rule (a)–(d) — a structural check, not a test" (`Aminds_Strategic_Roadmap_v2.1.md:298`)):

- **L1, the structural check, passes.** `am_paula_process` reads only her own state, six members of a `const` record (`serial, pa_n, pa, closed, frame, vpos`) and two values by value; `check_component_observation.sh` row (8) PASSes at HEAD with R1, R2, R3, R6, R7 and R12, 17 of 17 rows (rerun at Gate 1: rc 0, 17 `[PASS]`, 0 `[FAIL]`, 0.37 s). Paula conforms to R12: her three writers are named and the pass takes the record `const` (Gate 0 S1.2).
- **L2, the equivalence, is the ratified reading, not an audit result.** ADR-0067 D3 (b) stays as ratified, and Francesco's decision accepts it on one core. The differentials — X2 (the host schedule against the **line-boundary schedule (open share ≤ 3.6 %)**, which at each boundary still processes "every closed record, then the open prefix" (`am_machine.c:1281-1285`), its open share at the exact total being 0.83, 3.34 and 3.59 % of the samples against the host's 99.6, 96.0 and 69.3 % (`logs/r0527_x2c_exact_total_workbench_13.log`, `logs/r0527_x2c_exact_total_capricorn_one.log`, `logs/r0527_x2c_exact_total_state_of_the_art.log`); the evidence is that when a sample is computed does not change it, not that the deferred schedule never reads an open record: the stamped sample stream identical at every 2^20-sample checkpoint over 94.7–96.2 % of each title's stream **and the line-boundary run's hash at the host's exact total equal to the host's whole-stream hash on all three titles**, `docs/gate0_scratch/x2_exact_total_results.txt`, re-run on the folded recipe, `logs/r0527_x2c_exact_total_*.log`), X3, X4 and X6 — **make the argument falsifiable; they are supporting evidence, never the audit** (Gate 0 S5), and the spec re-homes them as tests (§5).
- **What moves to *Components on Cores*:** the closed-records schedule (C-0067-CORES's second option, with R-PA1).

A1 changes no schedule. It states in one sentence what the decision leaves: **Paula's host schedule reads the open record, as ratified, and that reading is outside the literal of §17.3 (a)–(d), accepted on one core.**

**A1.D4 — R-PA3, restated (the derivation and the terminal failure mode).** *The bound.* `AM_MACHINE_RESET_DIGESTS 128u` (`am_machine.h:94`): "64 reset-closed records between two barriers, two digests each (R-PA3: chosen, not derived)" (`am_machine.h:92-93`). A machine reset closes the open record reset-only (`am_bus.c:1360-1362`); with a line attached its two digests (Denise's, Paula's) enter the persistent list as the barrier pops them (`am_machine.c:1335-1338`), and a record that would overfill it returns `AM_ERROR_CAPACITY` **before** it is popped (`am_machine.c:1331-1333`); the list empties at the next barrier (`am_machine.c:1234`) and at `am_line_attach` (`am_machine.c:984`). **The formula is 2 digests × 64 records = 128**; no Amiga bound is behind the 64.

*The rate of resets.* Every call of `am_machine_reset` in `src/` and `tools/` (a sweep: `LC_ALL=C grep -rn "am_machine_reset(" src tools --include=*.c`, fourteen sites outside `am_machine.c`, each opened at Gate 1; the script recomputes the list): **two repeat**, and each is at a field boundary and once per boundary — the board's `am_input_port_boundary`, which resets only when `field_closed` and the keyboard's reset is asserted (`am_input_port.c:366-367`), and the exporter's `rx_field_close` (`refexport.c:467-468`; "`rx_field_close`" is a **label for that boundary, not a function**: it is a local `int` of `rx_run` (`refexport.c:349`), set at `:530` and `:543` when a field closes and tested at `:465`, and the reset it guards is `am_machine_reset(&s->m)` at `refexport.c:468`); **twelve are single calls on a run's setup path** (`guest.c:156, 381, 496, 616, 852`; `main.c:2785, 3017, 3169`; `refexport.c:419`; `tools/research/run_guest_perf.c:60`, `run_guest_host.c:65`, `run_guest_hash.c:55`). So no driver in the tree takes more than one machine reset between two completed lines. R0519's own frozen test takes 64 and 65 on purpose (`test_paula_output.c:443-461`).

*What the hardware says, and what A1 does not claim.* The AHRM, node0179: "The keyboard Hard Resets the Amiga by pulling KCLK low and starting a 500 millisecond timer" (`node0179.txt:23-24`), "500 milliseconds is the minimum time KCLK must be held low" (`node0179.txt:25-26`) — at most one keyboard-initiated hard reset per 500 ms, 25 PAL fields. The node's own qualifier is "Valid for all keyboards except the Amiga 500" (`node0179.txt:20-21`), the sentence that follows "Hard Reset happens after Reset Warning". **That qualifier can be read two ways, and A1 does not choose.** *The model's recorded position is the first.* The keyboard model records the finding F-KB10 where it is built: "the AHRM documents NO A500 reset path, so none is invented" (`am_kbd_model.c:24-25`); and, at the reset itself, that the AHRM "excludes the A500 from Hard Reset outright (F-KB10)" (`am_kbd_model.c:420-421`). On it the 500 ms figure is not an A500 bound (Gate 0's reading). *The second reading is A1's own syntactic alternative*, recorded nowhere in the model: that "except the Amiga 500" qualifies only the Reset Warning sentence it follows, which node0178 restricts to "This feature is available on some A1000 and A2000 keyboards." (`node0178.txt:20`); the Hard Reset and its 500 ms would then bind the A500's keyboard path too, at one reset-only record between two barriers. **The keyboard model's comment "the A500 carve-out covers the Reset Warning feature" (`am_kbd_model.c:410-411`) is not a statement of that reading**: it is about node0178's carve-out on the queue-handling sentence, and the same comment records that "the release's own record rebutted the carve-out ground and this comment now agrees with it" (`am_kbd_model.c:412-413`); at most it is an analogy. **On either reading the one unbounded source is a host API caller**, so R-PA3's trigger and failure mode do not depend on the choice, and A1 rests on neither.

*The failure mode, run (X5, `docs/gate0_scratch/x5_rpa3_reset_storm.c`, `x5_rpa3_result.txt`).* With a line attached, **63 and 64 resets** between two lines: `am_machine_line` returns `AM_OK` and the next barrier hashes every digest. **The 65th reset:** `am_machine_line` returns `AM_ERROR_CAPACITY` (5) with 128 digests listed and the record left in the closed-record FIFO; **every later `am_machine_line` call returns it again and the FIFO grows by one each call (2, 3, 4, 5 in the run)**, because a barrier needs a non-reset-only record popped first and the head of the FIFO is the one that does not fit; `am_machine_step` itself keeps returning `AM_OK`; `am_line_detach` followed by `am_line_attach` (which empties the list and the FIFO) recovers, and the line then runs. **So the failure is terminal for the line until it is re-attached, not for the machine** — the class of R-DN-FLAG (a capacity failure with no recovery short of a restart), narrower. No title or driver reaches it (X1: one reset-only record in each run, the exporter's own initial reset [inferred], at most one between two barriers).

*Position.* The 128 stays **a chosen bound with its formula and its failure mode stated**; no code change (Manifest §6.5: "Changes should be limited to the smallest scope required to achieve the intended result." (`Aminds_Development_Manifest_v2.1.md:981`)): making the list unbounded would fold the reset digests into a running hash, a barrier-hash change and a baseline move (§36.2) for a path no driver reaches. R-PA3 stays **OPEN**, trigger restated (Register). **The trigger is earlier than the failure on purpose.** It fires at the **second** reset between two completed lines, and the failure is the 65th: the derived bound on the one path the tree has (the keyboard's, on the second reading) is one reset-only record between two barriers, so the first caller beyond one is the first case the derivation no longer covers, and it is wanted flagged while nothing yet fails, not at the failure.

**A1.D5 — Rule R15, the pins (the full text, parsing basis and mutants are `specs/paula_output.md` §2–§4).** `tests/check_component_observation.sh` row (8) reads `am_paula.c` (as today) and, new, `am_bus.c`, `am_machine.c` and `am_denise.c`, **and walks every `.c` under `src/` and `tools/` with `find_files` for (a) and (b)**, and asserts: (a) the **callers**, closed-world over the unit's call surface — every token `am_pa_*(` or `am_paula_*(` in a function body of any such `.c` outside `am_paula.c` is in the spec's table, each once: `am_paula_process`, `am_paula_ring_free`, `am_paula_sample_at` each called from exactly one function, `am_pa_record_append` from two, `am_pa_record_close` and `am_paula_init` from one, and **nothing else of the family** (a new caller of `am_paula_state_equal(`, `am_paula_test_shrink_ring(` or any other fails); `bus_pa_through` from exactly three, `am_bus_paula_sync` from exactly four, `am_bus_deliver_samples` from exactly three (the table of Context 3 and of the spec); (b) the **reads of Paula's words** by function and count: exactly the fifteen sites, **in `am_bus.c` and `am_machine.c`, and none in any other `.c` of `src/` and `tools/`** (`am_denise.c` excepted: it is Denise's, and R15 asserts it names `paula` nowhere in code), and none of `ring_w`, `ring_cap`, `aud_flt_*`, `ring[` in any of them; (c) **every read of `ring_overflow` is a failure or a stop**: the condition of an `if` whose controlled statement is `return AM_ERROR_CAPACITY;` (or `break;` in `am_bus_den_wait`), and Paula's flag (receivers `paula` and `p`) is assigned nowhere in `am_bus.c` and `am_machine.c` and once in `am_paula.c`, in `am_paula_process`, the two assignments of Denise's own `ring_overflow` (`am_denise.c:2031`, `:2162`) being R13 (f)'s and not pinned here; (d) in `enter_one_cck` the flag is read **after** `am_pa_record_append(` ("after its TAP, so no entry is lost to the return" (`am_bus.c:293-295`)); (e) the `rec->` members the unit names — `am_paula_process`: `serial` ×4, `pa_n` ×3, `pa`, `closed`, `frame`, `vpos`; the two writers: `closed`, `pa`, `pa_n`; `pa`, `pa_digest`, `pa_n` — and no other function of `am_paula.c` names a record member; (f) the **record's Paula list named outside the unit** only at the four sites of the sweep (`am_den_record_open`, `bus_den_closed_push`, `bus_pa_through`, `machine_paula_idle`); (g) the type `am_paula_t` named in `am_bus.c` and `am_machine.c` only as the pointer of `bus_pa_through`; (h) the **status** of `am_paula_process` is read once: in `bus_pa_through`, `st` occurs exactly three times (its declaration, the assignment from the call, and the condition `st != AM_OK || p->cursor.serial == s` of an `if` whose controlled statement is a bare `return;`).

**A1.D6 — What the check does not enforce: R-IC-OBS-X (i), re-read for Paula's pass, stated plainly.** ADR-0066 Amendment A1 lists eight things its check cannot see (A1.D8 (i)–(viii)), carries them in its register as R-IC-OBS-X (i), and says "R0527's Gate 0 re-reads (i) for Paula's pass, R0528's for the sink" (`0066:400`). The re-read, item by item against that list (P1–P8 here; the mapping is stated where it is not one to one). R15 reads names, groups, counts, write positions and the **textual** order of statements; it does **not** see:
- **P1 (= (i)) the producer's stores into a closed record outside the units.** The stores into Paula's list outside `am_paula.c` are one: the open's clearing of `pa_n` and `pa_digest` (`am_denise.c:1956`, a slot's first writer, ADR-0066 A1.D1 (a) (1)); and the test-only whole-record copy of the **open** record into the pool, `am_bus_den_defer`'s `open_copy` (`am_bus.c:1298`, `:1300`), which a name-based rule cannot see. R15 (f) pins the named sites.
- **P2 (≈ (iii)) execution order against source order.** R15 (d) pins one textual order (the flag read after the TAP append, in `enter_one_cck`); a `continue`, `goto` or early return between two statements passes it. T-FLAG sees each of the six sites on the paths it drives; a path it does not drive is the textual rule's alone.
- **P3 (≈ (vii)) the flag read at the right time** — at the clock of the close, after the TAP: R15 (d) textually, R0519's frozen group (d) and T-FLAG's site S1 by execution.
- **P4 (= (iv)) a sink's retention of a borrowed pointer.** Paula's samples are delivered by value (above), so there is nothing to retain. (ADR-0066's (ii), release only after a successful peek, and (vi), the cursor's exemption from reset, have no Paula analogue: her ring read index is the bus's own count and her cursor is not in the record.)
- **P5 (= (v)) memory ordering across cores:** C-0067-CORES.
- **P6 (= (viii)) a whole-struct read or write through an alias** (a `memcpy` of `am_paula_t` through a `void *`, a record reached through a byte pointer): R15 (g) pins the type's name and R12 (c) the casts to a record pointer; neither reads data flow.
- **P7 (new) the flag's permanence and the counters' monotonicity**: the flag's only clear is `am_paula_init`'s `memset` (`am_paula.c:316`) and the counters only grow (`cursor` as the pair `(serial, entry)`) because the unit's code says so (R1, R12 and a reading); T-FLAG characterises the first, nothing checks the second but T-OPEN-EQ's stream.
- **P8 (new) the value claim** — no value Paula computes is read by the bus — is X4's and L1's, on three titles, not R15's.

### A1 — What does not change

- **No `src/`, `include/` or `tools/` line.** The amendment restates, lists and pins; the code is R0530's `3ebcf283`. Gate 4's evidence is `git diff --stat 3ebcf283 <freeze> -- src include tools` printing nothing.
- **No sample, no audio hash, no barrier hash.** Evidence (Gate 0): the instrumented builds' F lines are equal to the goldens (12,800, 12,000 and 6,000 lines); the stamped sample streams of the host schedule against the line-boundary schedule (open share ≤ 3.6 %, A1.D3 L2) are identical at every checkpoint of a 94.7–96.2 % common prefix (X2); the idle shortcut removed changes nothing (X3); Paula's arithmetic removed leaves every barrier hash and every F line but the audio hash identical (X4); the unwritten tail of her entry list overwritten with `0xA5` before every call changes nothing (X6: the same barrier chain, the same stamped stream, F lines equal to golden). **What this evidence does not cover**, so that "identical" is not read further than it goes: (1) the three titles reach no capacity path, no sink change mid-line and no reset between steps; (2) X2's checkpoints cover a **prefix** (94.7–96.2 %) because the hashes print only at multiples of 2^20 samples; the deferred run, which was stopped by hand, covers more lines than the host's (`docs/gate0_scratch/x2_results.txt`). The deferred *Workbench 1.3* total is 1.1223 × the host's (7,452,012 samples against 6,639,750) and its closes are 1.1223 × the host's (2,101,009 against 1,872,001, `logs/r0527_x2b_def_workbench_13.log` and `logs/r0527_x2b_host_workbench_13.log`), so the excess is more lines, not more samples per line (3.54687 in both). The uncompared tail is **closed** (R-X2-TAIL): the deferred run's stamped-stream hash at the host's exact total sample count equals the host's whole-stream hash on all three titles (`docs/gate0_scratch/x2_exact_total_results.txt`), so the whole host stream is compared, not a prefix; the three exact-total runs were re-run on the recipe with the forward declaration folded into `x2_stamped_stream_and_defer.pl`, and give the same three samples-and-hash pairs, their stderr on file in `logs/r0527_x2c_exact_total_workbench_13.log`, `logs/r0527_x2c_exact_total_capricorn_one.log` and `logs/r0527_x2c_exact_total_state_of_the_art.log`; T-OPEN-EQ repeats it at Gate 3; (3) **X6's control is on file, and its recipe reproduces**: `docs/gate0_scratch/x6_poison_head.pl` (the fifth patch) overwrites the **live head** of the list, `pa[cursor.entry..pa_n-1]`, with `0xA5` before every `am_paula_process` call; *Workbench 1.3*, `--fields 300`, ends at once with `ERROR machine line failed at field 0`, in the exporter's `--out` text (`tools/refexport/refexport.c:499`, `:501`, `:553` print it with `fprintf(out`), recorded verbatim in `docs/gate0_scratch/x6_head_poison_control.txt`. So the tail poison of X6 has power against a reader of an entry. The tree of that run (`x1` and `x6head` on `src/machine/am_bus.c`, `x2` on the tree, `x4 <tree> 0`) builds under `-Werror` because the forward declaration of `r27_dump2` (the `atexit` in `r27_init`, `am_bus.c:10`, needs it) is part of `x2_stamped_stream_and_defer.pl`, and its `--out` text and stderr reproduce `x6_head_poison_control.txt` byte for byte; T-TAIL asserts the control again at Gate 3. A1 does not rest on X6 for anything R15 and L1 do not already carry; (4) the differentials cannot tell the order of events within a call (nothing runs between them on one core), only a read of a dead slot, not a misplaced one.
- **No schedule, no delivery point, no timing.** The host schedule's points (D3 (i)–(iv)) and the deferred schedule are as ratified.
- **The Reference** (`reference/`) and `golden/`: untouched.
- **No board image, no sitting.** The board code is byte-identical to R0530's; no image is rebuilt and none is owed (Gate 4 confirms by the diff above).

### A1 — Amends

Each sentence is quoted as it stands in the source (line breaks collapsed to spaces) and annotated inline, in the project's form, `> **[Amendment A1 to ADR-0067 (R0527), RATIFIED by Francesco 2026-10-06.]** …`. All quotations of this document were machine-checked (see the status note); the ADRs themselves are edited only by those annotations.

**ADR-0067** (`docs/adr/0067-paula-output.md`):

1. Context fact 2 (`:22-23`): "**Nothing the stage computes is read by the bus process**, so there is nothing to merge at the barrier." (`0067:22-23`) — Annotation: restated exactly: **no value the stage computes is read by the bus process's state transitions**; what the bus reads of Paula is the sample (to the sink: presentation), a latched capacity flag and monotonic counters, each a guard or a protocol that fails a step or decides *when*, never what (A1.D1–D2, the table of Context 3). There is nothing to merge at the barrier, as before.
2. D3 clause (b), the third premise (`:144-146`): "Paula publishes nothing back to the bus process (fact 2); delivery to the sink is presentation" (`0067:144-146`) — Annotation: restated as 1; the bus reads four words at fourteen sites and one word at wiring (fifteen sites), listed in A1.D1 and pinned by R15; the argument of (b) needs only that none is a decision input (A1.D2).
3. D3, "Its depth" (`:231-236`): "An overflow is therefore unreachable; the bus reads `ring_overflow`, and the clock, the step, `am_machine_line`, `am_machine_reset` and the attach/detach return it as `AM_ERROR_CAPACITY`." (`0067:234-236`) — Annotation: the six reads of the flag are `am_bus.c:296, 910, 1317` and `am_machine.c:259, 329, 1287` (`am_machine_line` returns it through `am_machine_line_advance`'s step and its deferred boundary); the margin is measured (Context 4); R15 (c) pins that each read is a failure or a stop.
4. D3, the audit paragraph (`:165-171`): "This ADR does not decide how: whether Paula's open-record reads on the host pass its structural check, or Paula's host schedule must move to closed records with consumers re-partitioning samples by stamp, is left to it as an open question (register row A-0067-AUDIT)." (`0067:165-171`) — Annotation: decided by Francesco, 2026-10-06 (A1.D3).
5. D3, the end (`:296-297`): "`am_paula_process` reads only `am_paula_t`, the const record and the values passed to it" (`0067:296-297`) — Annotation: restated and made checkable: R12 (the record `const`), R15 (e) (the six members read) and R1 (no identifier of another process); the free-slot count is the bus's read of `samples_produced` (class B).
6. Residuals, R-PA1 (`:537-539`): "trigger: a consumer of samples by stamp, which is C-0067-CORES's second option or A-0067-AUDIT's closed-records outcome" (`0067:537-539`) — Annotation: A-0067-AUDIT's closed-records outcome is **not** the outcome (A1.D3); owner moves to *Components on Cores* with the closed-records schedule; consumer check done at Gate 0 (S8): none in `src/` or `tools/` (only a test reads two stamps).
7. Residuals, R-PA3 (`:566-568`): "the reset-only list's 128 digests are a chosen bound, not a derived one: an API caller may call `am_machine_reset` any number of times between two barriers" (`0067:566-568`) — Annotation: restated with the formula, the rate of resets, the failure mode run and the position (A1.D4); stays OPEN.
8. Residuals, C-0067-CORES (`:570-578`): "the ring's depth, record-slot reuse gated on both consumers" (`0067:573-574`) — Annotation: carried, with additions: the move of the flag reads to the barrier or their being unfireable, the counters' ordering, and the replacement of class D by that milestone's schedule (R-PA6); Gate 0 read this row as already including the flag reads — its text names the ring's depth, not the reads — so A1 states the addition.
9. Residuals, A-0067-AUDIT (`:579-584`): "whether Paula's open-record reads on the host (D3 clause (b)) pass it, or Paula's host schedule must move to closed records with consumers re-partitioning samples by stamp" (`0067:581-583`) — Annotation: DECIDED by Francesco, 2026-10-06; closes at the freeze (A1.D3).
10. Decision (1) (`:599-601`): "Whether *Independent Components*' later structural audit accepts clause (b) is left open to that milestone (A-0067-AUDIT)." (`0067:599-601`) — Annotation: accepted on one core by Francesco's decision of 2026-10-06; the cores are *Components on Cores*'.
11. D3 clause (b), after the premises (`:150-152`): "a reading rather than a deviation needing an erratum" (`0067:150-152`), and, two lines on, "Paula publishes nothing." (`0067:152`) — Annotation: the sentence stands as the ADR's reading of the open-record read; it is **extended, on the Denise precedent, to the back-edges**: "publishes nothing" is true of what she publishes at a barrier and merges; the bus's reads of her flag and counters are not publications (A1.D2, *What this form is under §17.3 and §16.4*), and the Manifest sentence it echoes (`Aminds_Development_Manifest_v2.1.md:1976`) is **not edited**: ratification creates no deviation and no erratum is owed.

**Stays as ratified, not annotated:** ADR-0066 Amendment A1's "Paula's three edges stay R0527's." (`0066:302`) (counted F5's three words; Register, E-IC-CITE).

### A1 — Alternatives considered

1. **Closed records now: the closed-records reading, decided against by Francesco.** Paula's host schedule would process only closed records, consumers re-partitioning samples by stamp. Rejected by his decision, "Sì spostiamo in Components in Core" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:96`): it would have made R0527 "the milestone's second-highest risk" (`R0523_Independent_Components_Gate0.md:119`) and changed the board's audio queue: under that reading, ADR-0067's Decision (1) says, the board's queue "misses up to four pairs at its field sample" (`0067:594-595`). It is *Components on Cores*', with C-0067-CORES's second option. X2's deferred run is the nearest thing the tree can run to this alternative, **not the alternative itself**: it is the line-boundary schedule (open share ≤ 3.6 %), which at each boundary still processes "every closed record, then the open prefix" (`am_machine.c:1281-1285`); a run that holds the open prefix back entirely has not been made.
2. **Reduce the six flag reads to one, as Denise's.** Raise `den_record_overflow` in `bus_pa_through` after `am_paula_process` returns `AM_ERROR_CAPACITY` and read only that. **Not taken**, and a choice Francesco could have made (Decision A, "if"), and did not ("A sì"): it changes **where inside the closing clock the failure returns** on the error path — `den_record_overflow` returns right after `am_chipset_tick` and before the drive step, the hpos-0 delivery and the TAP append (`am_bus.c:121-123`), whereas Paula's flag returns at the end of the clock, "after its TAP, so no entry is lost to the return" (`am_bus.c:293-295`) — so R0519's frozen ring-overflow assertions (`test_paula_output.c:462-484`, a ring of 2) would need retargeting under Manifest §36.2, for a path no title reaches, against §6.5, and for no observation gained. It would be a code change on the error path, Gate 3 on Opus (Release Document, the re-decision trigger (i)).
3. **Expose the four channels' DMA streams to the Oracle (O-AUDIO-DMA): decided no, now (Gate 0, the orchestrator; his to reverse).** The mixed sample is already compared at ε = 0 field by field on every title; the sink is mix-only by ADR-0046 D1; exposing channels needs a new HAL interface or an instrument accessor, a change of the goldens (a column on 30,800 lines, or three side files) and its own release (Manifest §28.3: "new acceptance tests are required" (`Aminds_Development_Manifest_v2.1.md:2738`)). It would add detection only of errors that cancel in the mix or hide in a muted channel (Gate 0 S7). Registered, not exposed. **What "no" leaves unmet:** Manifest §17.8's audio bullet names "the DMA sample stream compared **exactly**" (`Aminds_Development_Manifest_v2.1.md:2058`); not exposing the channels leaves that literal clause unmet, a deviation standing since the Oracle milestone and registered there as O-AUDIO-DMA: "§17.8's exact comparison is applied to the Reference's mixed output stream, not to the four channels' DMA streams" (`PERCEPTUAL_ORACLE_MILESTONE_STATE.md:109`). A1 does not close it and does not widen it.
4. **Fold Paula's samples into the barrier hash (R-IC-ORACLE, Paula's part): decided not, now (Gate 0; his to reverse).** As Denise's (ADR-0066 A1, Alternatives 4): her samples are already compared exactly per field, and any digest in the hash moves every recorded barrier hash, a baseline move (Gate 0 S8). Trigger kept: a board/host audio divergence from a sitting.
5. **A numbered ADR-0072 instead of an amendment.** Not owed: the text restates ratified clauses (Context 1) and the form already ratified for Denise, no machine or CPU state is new, no observation or timing changes, no code mechanism. It **would become owed**, and Gate 3's model be re-decided, if Francesco reads the form (Decision A) as new architecture; see Decision A.

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **The number 0072 is now this ADR's** (R0528, presentation leaving the bus's clock): in this sentence it named the numbered ADR that R0527's change did not need, and that decision — an amendment, not an ADR — is untouched. ADR-0072 is owed for a different change (its Context 11).
6. **Make R-PA3's list unbounded, raise its bound, or add a recovery.** Not taken: a baseline move for a path no driver reaches (A1.D4), and a recovery is R-DN-FLAG's, its own decision.
7. **Leave class D unpinned** (it vanishes on cores). Rejected: the loop control and the idle shortcut are reads of Paula's words by the bus; a pin by function costs a table row and a mutant each, and makes a new reader of `cursor.entry` fail the check.

### A1 — Consequences

- **Code: none.** No sample, row, hash or timing moves; no `sizeof` moves.
- **The check:** row (8) gains R15 and reads three more files; `check_component_observation.sh`'s header is rewritten to name R15 and the register's lettering; a mutation runner proves R15 (spec §4); `verify` gains the release's short tests.
- **Tests:** this release's own `tests/host/` (spec §5): T-OPEN-EQ, T-IDLE, T-BLIND, T-TAIL (the Gate 0 differentials as tests, each with a control), T-FLAG (the six sites) and T-RPA3 (the terminal failure). Nothing is appended to another release's file.
- **ADR annotations at the ratification commit:** ADR-0067 (the clauses of Amends 1–10) and the register rows below in `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md`.
- **Images, sitting: none.** **Cost: none** (no `src/` change; the check runs in 0.37 s today and R15 is the same order).
- **The Oracle sees only rows, samples' hash and barrier hash**, which this release does not change; it does not see R15's rules. The evidence for those is the check and the tests, not the Oracle.

### A1 — Future implications

What *Components on Cores* inherits for Paula, as for Denise: the move of the flag reads to the barrier or their being unfireable, the counters' ordering, the replacement of class D, the open-record timing, the sink's attach/detach and the machine reset between barriers, and the proof that every read across the boundary is barrier-defined or unfireable (C-0067-CORES, R-PA6). R0528 owns nothing of Paula's.

### A1 — Register

Every row has an owner and a reopening trigger. State-file lines are those of `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` at HEAD.

- **A-0067-BACKEDGE** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:117`) — **Paula's part closes at R0527's freeze, by ratification of the form A1.D2 states** (Decision A) and by R15 — not by an audit pass; Denise's part closed at R0526's freeze. Owner: R0527 until the freeze, then *Components on Cores* (the cores' proof). Reopened if R15 fails, i.e. a read of a Paula word outside A1.D1's list, a change of a listed read's effect, or a second use of `am_paula_process`'s status.
- **A-0067-AUDIT** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:96`) — **DECIDED by Francesco, 2026-10-06**; recorded with its evidence (L1 by row (8), L2 by the ratified reading and X2–X4, X6, R15; A1.D3); **closes at the freeze**, residual C-0067-CORES. Owner: *Independent Components*. Reopening trigger: any divergence of X2–X4 or X6 when they are re-run as tests (back to Gate 1), or Francesco's reversal.
- **R-PA3** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:106`) — **restated, stays OPEN** (A1.D4): a chosen bound, formula 2 × 64, the failure terminal for the line until re-attach; no Amiga bound is claimed either way (the node's qualifier read two ways: the model's F-KB10 and A1's own syntactic alternative, A1.D4). Owner: *Independent Components*, until the milestone's closure, then Francesco's to carry or release. Trigger: **a driver or harness that takes more than one machine reset between two completed lines** (a sitting script with a reset storm) — **deliberately earlier than the failure** (the 65th reset), because the derived bound is one (A1.D4, *Position*); T-RPA3 pins the failure mode.
- **R-PA1** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:97`) — **owner moves to *Components on Cores*** at the freeze, with the closed-records schedule; consumer check done (none in `src/` or `tools/`). Trigger: C-0067-CORES's second option (a consumer of samples by stamp); it fires on neither A-0067-AUDIT's outcome nor, until that milestone, anything else.
- **O-AUDIO-DMA** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:111`) — **restated, stays OPEN, not exposed** (Alternative 3). Owner: *Independent Components*, then *Components on Cores*. Trigger: the row's own — "the new machine's trace exposes channel streams" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:111`) (its two parts: the Reference's half is available, its callback fires at the tap clock and the accessor is public; the new machine's is not) — **and, added here (Gate 0, his to reverse), the release that moves Paula to another core, where per-channel streams cross a core.**
- **C-0067-CORES** (`0067:570-578`) — **carried, restated with additions** (Amends 8). Owner: *Components on Cores*. Triggers: that milestone's Gate 0 (and, for slot reuse, as ratified).
- **R-PA6** (new) — the bus's synchronous protocol reads of class D: `bus_pa_through`'s loop control (the status of `am_paula_process` included) and `machine_paula_idle`. Owner: *Components on Cores*. Trigger: C-0067-CORES's Gate 0 (they vanish when Paula owns her cursor; what replaces them is that milestone's schedule).
- **R-IC-OBS-X** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:125`) — **(c)** the bus reading its consumers' state back: **restated for Paula, closed within R15's pins** (A1.D1, A1.D5), A1 being ratified; **(b)** the consumer writing into the record: closed for Paula's unit by R12 (Gate 0 S1.2); **(i)** (ADR-0066 A1's register: the producer's stores into a closed record and the seven further items of its A1.D8): **re-read for Paula's pass** in A1.D6 (the stores into her list: one at the open, the test-only whole-record copy), the rest restated there; (a), (d)–(h) untouched. Owner: *Independent Components*. Trigger: R0528's Gate 0 re-reads the list for the sink; the milestone's closure restates what remains.
- **R-IC-ORACLE** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:119`), Paula's part — **decided not folded, now** (Alternative 4; his to reverse). Owner: the milestone. Trigger: a board/host audio divergence reported by a sitting, or the release that moves Paula to another core (the question is reopened there).
- **E-IC-CITE** (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:121`) — adds (the ADRs stay as ratified): the R-PA1 row of the state file and ADR-0069's cite the trigger as `0067:533-535`, where the trigger sentence is now at `0067:537-539`; R0523's F5 line numbers (`am_bus.c:1223, 1294, 1314, 1455`) are now `1226, 1297, 1317, 1461` and its F5 list is completed by A1.D1; R0523 gives `am_paula.h` as `src/machine/am_paula.h` and the header is `include/aminds/am_paula.h` (`:40-45` right); ADR-0066 A1's "Paula's three edges" (`0066:302`) are four words at fifteen sites; R0523 S1.6 cites `test_audio_sink.c:149, 173` for the stamps, which are read at `:174` (`:149` is the shadow's `am_paula_sample_at` call, whose `left` and `right` are read at `:151-152`) (Gate 0 S9). Owner: the milestone. Trigger: the next edit of the rows that cite them.
- **R-DN-FLAG** (ADR-0066 A1's register) — **extended to Paula's flag and to R-PA3's failure**: every capacity failure of Paula's is terminal for its scope (the machine for the flag; the line for R-PA3) with no recovery short of re-initialising or re-attaching. Owner: the milestone. Trigger: unchanged (a sitting or a harness that reaches `AM_ERROR_CAPACITY` and needs to continue).
- **R-X2-TAIL** (new at Gate 1) — **CLOSED, on evidence:** T-OPEN-EQ's checkpoints covered a **prefix** (94.7–96.2 %) of each stream; the deferred run's hash at the host's exact total sample count equals the host's whole-stream hash on all three titles (`docs/gate0_scratch/x2_exact_total_results.txt`); the excess of the deferred totals is more lines, not more samples per line (What does not change, item (2)). T-OPEN-EQ asserts the exact-total equality at Gate 3 (spec §5); **reopened if that assertion fails**. Nothing is carried to *Components on Cores*, whose second option (a consumer by stamp) is R-PA1's.
- **R-X6-CTRL** (new at Gate 1) — **CLOSED, on evidence:** the control is re-obtained and on file (`docs/gate0_scratch/x6_head_poison_control.txt`, the fifth patch `x6_poison_head.pl`: poisoning the live head ends *Workbench 1.3* at once with `ERROR machine line failed at field 0`). T-TAIL asserts it again at Gate 3 and fails if that line is absent from the run's `--out` text (spec §5); **reopened if it does**, and X6 is then withdrawn as evidence and the release returns to Gate 1.
- The rest — **R-IC-PORTCORE, R-0068-TA, R-DN4, R-DN6, C-0068-Q**, Denise's and the disk rows — untouched.

### A1 — Decisions (ratified 2026-10-06)

Francesco ratified A1 ("ratifico A1 ad ADR-0067") and answered Decision A in these words: **"A sì".** Decision B and the decisions taken at Gate 0 under his standing autonomy stand as written.

1. **Decision A — the form of Paula's back-edges, accepted** ("A sì"): the same form as Denise's (ADR-0066 A1 reading (b)). The bus reads a few of Paula's own words — an overflow flag (six places), her progress marker (six places), two counters, and a "ready" flag once at start — in the fifteen sites of A1.D1, held in place by R15; **these reads are accepted as guards and counters on one core, as a ratified reading and not an audit result**: they are outside the literal text of Manifest §17.3 (a)–(d), like the open-record read he accepted on 2026-10-06; whether they are safe across cores is *Components on Cores*' proof and is not claimed. **Under the Manifest's sentence** ("Paula's output publishes nothing back.", `Aminds_Development_Manifest_v2.1.md:1976`) the form stands as a **reading**: "publishes nothing back" is read as "publishes nothing at the barrier and merges nothing", which is true of Paula, and the bus's reads of her flag and counters are not publications; this is the position ADR-0066 A1 took for Denise's neighbouring sentence, and the one ADR-0067 took for the open-record read ("a reading rather than a deviation needing an erratum", `0067:150-152`). **Ratifying creates no deviation and no erratum is owed, as for Denise**, and the same holds for the sentence before it, "These dependencies are the line's only ones." (`Aminds_Development_Manifest_v2.1.md:1972`). ADR-0067 stays as the numbered ADR that this amendment annotates: the form is ratified ownership text brought to the code, not new architecture, so no ADR-0072 is owed and Gate 3 stays on Sonnet. The six flag reads are **kept, not reduced** (Alternative 2): no code change, no retarget of R0519's frozen ring-overflow assertions. It closes Paula's part of A-0067-BACKEDGE by Francesco's ratification of the form, at R0527's freeze.

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **The number 0072 is now this ADR's** (R0528, presentation leaving the bus's clock): in this sentence it named the numbered ADR that R0527's change did not need, and that decision — an amendment, not an ADR — is untouched. ADR-0072 is owed for a different change (its Context 11).
2. **Decision B — O-AUDIO-DMA: not exposed, registered** (decided at Gate 0 by the orchestrator under his standing autonomy; his to reverse; it stands as written). Today the Oracle compares the **mixed** sound exactly, field by field, on every title. Comparing each channel separately would also catch an error that cancels in the mix or hides in a muted channel (*Workbench 1.3* is silent, so it would test nothing there); it needs an interface that does not exist (the sink is mix-only by ADR-0046), a change of the golden files and its own release. The row stays open; its trigger gains the release that moves Paula to another core. Not exposing the channels leaves §17.8's literal "the DMA sample stream compared **exactly**" (`Aminds_Development_Manifest_v2.1.md:2058`) unmet (the Manifest names the row itself: the same bullet says "under v2.1 the output stream too is compared exactly, sample by sample (R0514 Rule 1 applied to the output stream, per O-AUDIO-DMA)" (`Aminds_Development_Manifest_v2.1.md:2058`), which is what the Oracle compares today, so the open part is the DMA-stream clause, not the output stream), a deviation standing since the Oracle milestone and registered there as O-AUDIO-DMA (`PERCEPTUAL_ORACLE_MILESTONE_STATE.md:109`); it was not created by this release and this release does not close it.

*Taken at Gate 0 by the orchestrator, under his standing autonomy; his to reverse; they stand as written:* (1) Paula's samples are **not** folded into the barrier hash (R-IC-ORACLE, Alternative 4); (2) **R-PA3 stays a chosen bound** with its formula and failure mode, the AHRM's qualifier read two ways and rested on neither; (3) **R-PA1 moves to *Components on Cores***; (4) the six flag reads are **kept, not reduced**; (5) A-0067-AUDIT is recorded as **his** decision and closes at the freeze with C-0067-CORES as its residual; (6) **Gate Model Policy:** Sonnet for Gates 0–5, no escalation of Gate 2 or Gate 3, the recorded re-decision triggers of the Release Document; (7) **no board image and no sitting**; (8) **R15 reads three more files and walks the `.c` files of `src/` and `tools/`** and is a Gate 3 change to `tests/check_component_observation.sh` only; (9) **R-X2-TAIL and R-X6-CTRL are closed on evidence** (Register); (10) R15 gains **(h)**, the pin on the status of `am_paula_process`, and the runner has **35 mutants** (P33–P35; spec §2, §4), the status being read as class D with class A's content; (11) X2's schedule is named the **line-boundary schedule (open share ≤ 3.6 %)** and the share is asserted in T-OPEN-EQ.

Ratifying the amendment also ratified its Consequence that no observation, sample, hash or timing changes: the rows, the samples and the barrier hash are those of HEAD. Gate 3's differentials (T-OPEN-EQ, T-IDLE, T-BLIND, T-TAIL) are the acceptance obligation: a divergence when they are run returns the release to Gate 1 and Gate 2 (A-0067-AUDIT's reopening trigger).

---

## Annotation by R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)", form B "a: assembly, forma B (Recommended)"); placed at R0583's Gate 3, 2026-12-08

The clauses above are kept as they were ratified; this note records what ADR-0094 (docs/adr/0094-neon-kernels.md, its Amends table 0094.A) changes or annotates in them.

- **D1, "moved, not rewritten" (row 13, AMENDS).** The arithmetic now has a second text, the lane form `am_pa_tap_neon`; the first text stays and is its contract (ADR-0094 D1, D2.2).
- **D5 and tests/check_bus_discipline.sh (row 14, AMENDS (check)).** The participant lists name Paula's and Denise's second units and their private headers; check (8) (a) follows the TAP branch's move into `pa_tap_scalar` (each of the stage and the filter called once, inside it; it and the kernel called once each in `am_paula_process`, as the two branches of one #ifdef AM_SIMD_NEON); (b) admits `am_pa_neon_layout.h`'s offset pins and requires that no `.S` names `aud_flt_`.
