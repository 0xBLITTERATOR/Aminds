# ADR-0068 — The HAL-side models at the barrier: the boundary in every step, the input through a queue

- **Status:** **PROPOSED** (revision 2, 2026-10-03) — Scanline Skeleton milestone, R0520, decision 6 of R0516's seven. Blind Gate 2 attempt 1 FAIL, applied here; awaits attempt 2 and Francesco's ratification. **This ADR amends ratified ADR-0066 (D1, D3, D4, D6), ADR-0067 (D3), ADR-0063 (D1 (1), D1 (5), D4 (b), D5) and R0517's finalised specification (`line_loop.md` §2) in the clauses §Amends lists.** Implements Manifest v2.1 §17.3 (the HAL-side models' machine-facing steps execute at the barrier; their host-facing halves publish the events they gathered) and ADR-0063 D1 (5), and builds on the board, for the first time, ADR-0034 D2's "Deterministic Event Boundary".
- **Scope:** the new machine's line boundary (`src/machine/am_machine.c`, `am_machine.h`), a new common HAL unit (`src/hal/am_input_port.c`), the RP2040 bridge's recovery entry (`src/hal/am_input_bridge.c`), the board's Kickstart guest loop (`src/hal/rpi4/main.c`, `guest.c`, `kbd_input.c`) and the new machine's exporter loop (`tools/refexport/refexport.c` under `RX_NEW_MACHINE`). The keyboard and pointing models' behaviour is unchanged (ADR-0034 and its Amendment A1). The Frozen Reference is untouched.

## Context

Seven facts fix this ADR's shape (R0520 Gate 0,
`releases/R0520_HAL_Models_Barrier/R0520_HAL_Models_Barrier.md`):

1. **The board has never run the boundary.** It drives `am_machine_step`
   only (`src/hal/rpi4/guest.c:178, 400, 515, 633, 828`). Denise's collision
   merge is written only in `am_machine_line` (`am_machine.c:1014`), so on
   every board image since R0518 the guest reads `CLXDAT` as zero. The
   closed-record FIFO is emptied only by `am_machine_line`. It fills after
   about thirteen fields (4,095 usable entries ÷ 312.5 lines). A full FIFO
   drops the record and sets `den_closed_overflow` (`am_bus.c:1161`), which
   only `am_machine_line` checks (`am_machine.c:978`; the step's check at
   `:296` does not read it). Run on the host: steps only, `CLXDAT = 0000`;
   the line loop, `0267` (register R-DN9).
2. **The board enters the models mid-line.** `kbd_input_poll` runs from
   `ks_drain` every 32 steps (`main.c:2155`), from `hal_wait_cb`
   (`main.c:339`) and from `ks_field` (`main.c:2395`). Its sinks call
   `am_kbd_post_event`, `am_kbd_post_reset` and `am_pointing_post` at once
   (`kbd_input.c:43-78`), and `am_kbd_post_event` clocks bits into CIA-A
   through `try_present`. ADR-0034 D2 already requires otherwise: "the CIA
   model is mutated solely at the event boundary, with scanline-boundary
   visibility".
3. **In `ks_field` the poll precedes the field's tick** (`main.c:2395-2397`),
   so live events reach the models before the keyboard tick and the pointing
   hook. The exporter runs the tick, then the hook (`refexport.c:337-338`),
   then the script events due at the top of its next iteration
   (`refexport.c:301-305`). Manifest v2.1 §17.3 fixes that order for both: "on
   the boundary that closes a field, the keyboard model's tick and then the
   pointing model's field hook; then the input script's events ... or, on the
   board, the live input events the host-facing halves gathered, in the same
   place, through the same model entry points".
4. **The barrier hash is taken before the exporter's input steps.**
   `am_machine_line` runs its barriers before it returns
   (`am_machine.c:1026-1039`), and the exporter ticks, hooks and applies
   events after it returns. ADR-0063 D4 (d) hashes "the image of this
   barrier", which includes those steps (D4 (b)).
5. **/KBRST is taken in `ks_field`, between steps**, at a field-closing step
   boundary (`main.c:2424-2459`), not "inside `on_frame`, mid-step" as
   ADR-0066 D1 says (register R-DN8).
6. **`am_pointing_post` and `am_kbd_post_reset` touch model state only.**
   `am_pointing_post` writes `pend[]`, `btn`, `sw` and the present flags;
   `am_pointing_model_field` decrements `pend[]` and leaves a carry, so both
   halves read and write `pend`. `am_kbd_post_reset` never calls `try_present`
   or an `am_cia_*` function. ADR-0063 D1 (5) classes the first as host-facing
   and the second as machine-facing.
7. **The link and the bridge are bounded.** The link runs at 115,200 baud
   (`uart0.c`) with 5-byte packets (`AM_PKT_LEN`, `am_packet.h`): at most
   2,304 packets a second. Most packets give one event, but a SEQ gap or a
   detach gives up to 130 (`release_all`, up to 128 BREAKs, `am_input_bridge.c:65-75`;
   `clear_pointing`, 2, `:52-56`), and the gap packet's own event after them.

## Decision

### D1 — On the host schedule, the boundary's machine-side duties run in the step that closes a line, for every driver

At the end of every `am_machine_step` that closes one or more lines on the
host schedule (the bus's open serial changed during the step), after the
step's Paula duties (ADR-0067 D3 (ii)), the machine performs **the boundary's
machine-side duties**: it counts the non-reset-only serials the step closed
(S…S+k−1), waits for Denise to S+k−2 (a no-op on the host schedule, ADR-0066
D4), applies the collision merge into `CLXDAT` under ADR-0066 D4's rule and
Erratum E1, then delivers the rows (ADR-0066 D3). Today these duties run in
`am_machine_line` after the step loop (`am_machine.c:975-1017`). The step that
changes the serial is the last step of an `am_machine_line` call, so for the
line loop they run at the same step boundary, in the same order, on the same
state. Moving them into the step makes them independent of the driver: the
board, the measurement images, the research tools and every harness that
steps the machine get the merge where the line loop gets it.

- **The deferred schedule keeps its boundary in `am_machine_line`.** The
  deferred schedule (`am_bus_den_defer`, test-only: R0518 Gate 3 rendering R3,
  ADR-0067 D3) is an instrument of the line loop. On it, `am_machine_step` performs
  none of these duties, and `am_machine_line` performs them after its step
  loop, exactly as today, Paula's sync first (ADR-0067 D3). R0519's frozen
  sub-case of direct steps on the deferred schedule
  (`test_paula_output.c:355-381`) is therefore unchanged.
- **Attachment is per machine.** `am_machine_t` records whether a line is
  attached (`am_line_attach` sets it, `am_line_detach` clears it), replacing
  the process-wide `g_line_attached` (`am_machine.c:856`) as the state the
  step reads. The write taps stay process-wide, as R-SK12 decided.
- **With no line attached**, the step's boundary pops **every** closed record
  from the FIFO, reset-only ones included, after the merge. It keeps no digest
  and no mask, because without a line nothing is hashed.
- **With a line attached**, the step does not pop: the barriers consume the
  FIFO (ADR-0066 D6, ADR-0067 D4). The post-filter mask is **OR-accumulated**
  in `am_machine_t` across the boundaries that merge before a barrier runs.
  The first barrier of the next `am_machine_line_barriers` call (D2) hashes
  it and clears it. A machine reset and the `RESET` instruction clear it with
  `CLXDAT` (`am_chipset_reset`), so the hashed mask is the set of bits the
  merges ORed into `CLXDAT` that no reset has since zeroed. For the line loop,
  where only the call's last step closes lines, this is exactly today's mask.
  `am_line_attach` clears the mask and the reset-only digest list. Neither can
  be pending, since without a line the step empties the FIFO at every
  boundary.
- **A full FIFO fails the step.** `bus_den_closed_push` refuses to push into a
  full FIFO and raises the step's overflow flag (`den_record_overflow`, the
  R-DN1 pattern), so `am_machine_step` returns `AM_ERROR_CAPACITY` at the
  clock where it happened. The run is invalid from there, and the overflow is
  never silent. With no line attached, the FIFO is emptied at every boundary,
  so filling it needs 4,095 line ends inside one step. No upper bound on a
  step's line ends exists in the record (ADR-0066 D2: "at least 577–1,155 line
  ends in one step, more under display and other DMA"), so the capacity is
  registered like R-DN1 (R-0068-FIFO). With a line attached, a driver that
  steps 4,095 lines without a barrier gets the same error.

### D2 — The line call in two phases, so the barrier hashes the image after the HAL-side steps

`am_machine_line` is split into two public phases:

- `am_machine_line_advance(machine, line)` steps until the bus's open serial
  changes (D1's duties run at the end of the last step on the host schedule;
  on the deferred schedule this phase performs them after its steps), and
  reports `steps`;
- `am_machine_line_barriers(machine, line)` runs one barrier per closed,
  non-reset-only serial, in order, exactly as today's loop
  (`am_machine.c:1018-1039`), and reports `lines_ended`.

`am_machine_line` is the two in sequence and behaves exactly as today for
every caller. A driver runs the HAL-side models' machine-facing steps between
the phases, so every barrier of the boundary hashes the image after them
(ADR-0063 D4 (b), (d); fact 4). The phases are the line loop's own boundary,
with no callback into the driver, so nothing re-enters the machine from inside
a call.

A step spanning k line ends gives one boundary at its end, and the driver's
steps run once there, before the first of its k barriers. ADR-0063 D1 places
all k barriers at that one boundary. Its "merges and hashes applied in line
order" (D1) is read for the HAL-side steps the way ADR-0066 D4 read it for
Denise: one application at the boundary, hashed by the first barrier.

### D3 — The board's machine-facing steps in one function: `am_input_port`

A new common HAL unit, `am_input_port` (`src/hal/am_input_port.c`,
`include/aminds/am_input_port.h`), host-compilable, holds pointers to the
keyboard model and the pointing model, and an event queue (D4). Its one
machine-facing entry point, `am_status_t am_input_port_boundary(port,
machine, field_closed, field_us)`, executes at a boundary, in Manifest v2.1
§17.3's order:

1. if `field_closed`: `am_kbd_model_tick(kbd, field_us)`, then
   `am_pointing_model_field(ptr)`;
2. every queued event, in pop order, through the models' own entry points
   (`am_kbd_post_event`, `am_kbd_post_reset`, `am_pointing_post`). For a key
   event, an optional observer (the board's disk-select gesture,
   `am_disk_select_event`) is called after the model, so the guest still gets
   the event first (R0479);
3. if `field_closed` and `am_kbd_reset_asserted(kbd)`: `am_machine_reset`, the
   driver's `on_machine_reset` callback (the board's `gov_prime`), then
   `am_kbd_model_reset`. This is `ks_field`'s normative order, machine first
   and then the model (`check_kbd_reset.sh`). A failing `am_machine_reset` is
   returned as the function's status.

**Reach.** On the board, the keyboard and pointing models' machine-entry
functions (`am_kbd_post_event`, `am_kbd_post_reset`, `am_kbd_model_tick`,
`am_kbd_model_reset`, `am_pointing_post`, `am_pointing_model_field`) and the
/KBRST `am_machine_reset` (the call conditioned on `am_kbd_reset_asserted`)
are called from `am_input_port.c` and nowhere else. The one exception is
named: the R0422 bring-up smoke stage's unbound model (`main.c:2512-2539`),
which no bench image builds (`AMINDS_BRINGUP_STAGES`) and which is bound to no
machine. The exporter keeps its own code for the same order (D6).

**Forbidden inside the function's callbacks** (`on_machine_reset`, the
observer): `am_machine_step`, `am_machine_line*`, and any model entry point.
They run at the boundary, between the phases, and must not advance the
machine.

**/KBRST stays field-granular**: the reset is taken at a field-closing
boundary, as on today's board. The event that asserted it may arrive at any
boundary; if it arrives at the field-closing boundary itself (step 2), the
reset is taken at that same boundary (step 3).

**What changes against today's board, and why it is faithful.** A key now
reaches CIA-A at the next line boundary (at most one line, plus the decode
cadence, later) and after the field's tick, never mid-line before it. A
pointer event popped at a field-closing boundary reaches the **next** field's
hook, where today's `ks_field` polled before the hook so that packets reached
"this very field" (R0471's rationale, `check_pointing_integration.sh`). Both
follow Manifest v2.1 §17.3's order (fact 3) and ADR-0034 D2's invariant
(fact 2), and ADR-0063 D1 (5) announced them: "This changes today's board
image".

### D4 — The queue is the host-facing halves' publication, and a refusal recovers

The host-facing half of the keyboard and the pointing device is the RP2040
packet decode (`am_input_bridge`) up to the queued event. The bridge's three
sinks (`kbd_input.c`) only **push** an event: `{KEY, am_kbd_event_t}`,
`{RESET}` or `{POINTING, am_pointing_event_t}`. Only
`am_input_port_boundary` pops. The decode may run wherever the board runs it
today (`ks_drain`, `hal_wait_cb`, `ks_field`), because it touches no machine
state.

- **The queue is the snapshot ADR-0063 D1 (5) asks for.** `am_pointing_post`
  runs at the boundary when its event is popped, where the exporter calls it.
  So `pend[]` is written by both entry points, but only at boundaries, and its
  carry stays with the model (fact 6).
- **Capacity: 2,048 events.** The longest stop measured on the board is the
  whole-image write-back, 0.53 s (`R0466_SD_Write_Speed.md:119`), during which
  `hal_wait_cb` decodes. At a saturated link that is 1,222 packets, plus one
  recovery burst of 131 events (fact 7): 1,353, inside 2,048. The declared
  stop bound is longer (5 s, same line), so at a saturated link a refusal is
  possible. The next rule makes it recoverable.
- **A refusal is a link gap.** A full queue refuses the event, counts it
  (`port->refused`), and marks the bridge for recovery. Before decoding any
  further byte, the bridge runs its SEQ-gap recovery
  (`am_input_bridge_resync`, a new public entry for the existing
  `release_all` and `clear_pointing`, `am_input_bridge.c:52-75`), as soon as
  the queue has room for its 131 events. Every held key gets its BREAK and the
  buttons and switches are released, exactly as after a lost packet on the
  wire (contract §4), so no key or button stays stuck. Motion lost in a
  refusal is lost, as a lost DX on the wire is (R0471: no displacement is
  ever synthesised). The board's status line prints the count beside the
  UART's overruns. The queue is separate from the keyboard model's own 10-deep
  type-ahead, whose overflow the guest sees as $FA (ADR-0034), and leaves it
  unchanged.
- **The record of the publication** is the events in pop order, by kind and
  named field. Hashing it at the barrier is ADR-0063 D5's ("the host-facing
  halves' publications"), and goes to R0521 with the models' state:
  R-SK10's row is amended to carry D5's publications as well as D2 (e)'s
  state.

### D5 — The board: the boundary after every step that closes a line

`am_machine.h` gains a small watch, `am_line_watch_t` with
`am_line_watch_init(w, m)`, `am_line_watch_step(w, m)` (returns whether the
step just taken closed a line and whether `timing.frame` changed) and
`am_line_watch_rebase(w, m)`. It is host-testable and the guest loop uses it.
After every step:

- if it closed a line and the frame changed: `on_field(ctx)`, as today
  (`guest.c:850-854`). The frame advances only at the line wrap
  (`am_timing.c:179-181`), where the record closes at `hpos` 0
  (`am_bus.c:102-107`), so a frame change always closes a line;
- if it closed a line and the frame did not change: the new `on_line(ctx)`;
- then, after either callback, `am_line_watch_rebase`: a /KBRST reset inside
  `on_field` closes the open record as reset-only and changes the serial
  (`am_bus.c:1309-1327`), and without the rebase the next step would see a
  boundary that did not happen. R0475's `last_frame` rebasing is the
  precedent, and it stays as it is.

The callbacks:

- `ks_line`: `am_input_port_boundary(port, m, 0, 0)`.
- `ks_field`: `gov_field_paced(ctx)` first and complete (ADR-0056 A3.5,
  unchanged), then `kbd_input_poll()` (decode only), then
  `am_input_port_boundary(port, m, 1, AM_KS_FIELD_US)`, which replaces today's
  tick, hook and /KBRST block; then the disk change and the write-through,
  unchanged and in today's order (R0479, R0480).

The board attaches **no line** in this release: D1's duties and the HAL-side
steps run at every boundary, with no barrier hash (D7). The drain cadence
(`DRAIN_EVERY`: the audio producer, `vs_poll`, the console's transmit ring),
the LED sampling after every step and the per-step `max_step_cck` are
unchanged. They touch no state the boundary owns, and their placement is for
*Independent Components*' audit (Roadmap v2.1 §9B).

### D6 — The exporter: its input between the two phases, its code otherwise unchanged

Under `RX_NEW_MACHINE` the exporter's loop becomes:

1. before the loop: the events due at the start (today's predicate, evaluated
   once before the first line, where today's first iteration evaluates it);
2. each iteration: `am_machine_line_advance`; if `on_frame` fired, the F line,
   `s->field++`, the keyboard tick and the pointing hook (today's code, in
   today's order, `refexport.c:308-339`); then the events due, under the
   predicate unchanged (`refexport.c:301-306`, the SKIPPED-late rule
   included), with each event's `apply_event` result printed on its E line as
   today; then `am_machine_line_barriers`.

Step 2's events run on the same state, at the same step boundary, as the top
of today's next iteration: nothing runs between today's loop bottom and loop
top. So every E line (field, vpos, cck, applied/REFUSED, disk paths) and every
F line is unchanged, and their order is unchanged. Disk insert and eject stay
script events applied by `apply_event`, in script order among the keys. What
changes is that the barriers now hash the image after the input steps
(fact 4). The exporter does not use `am_input_port`: its script is not a queue
of live events, and its code keeps its order literally. The Reference build
(`am_machine_step`) is unchanged.

### D7 — What stays where it is, recorded

- **The board's barrier hash and its comparison with the host run** (ADR-0063
  D5: "the board hashes the same state against the host run of the same
  build") need the board's live events recorded with their boundaries and
  replayed on the host. They go to R0521 (the exporter's record and the
  complete hash) as R-0068-BOARD.
- **The field-closing test differs between the drivers** (Gate 0 question 3).
  The board keys on `timing.frame` changing; the exporter keys on `on_frame`,
  which the row delivery's `units > 0` guard suppresses for a row with no
  units at the wrap (`am_bus.c:1334-1339`), for example after a `RESET`
  instruction at `hpos` 226 in a field's last line. The two then disagree for
  that field. Unifying them is ADR-0069's (register R-SK7).
- **Disk-image I/O stays inline at the field boundary** (`ks_disk_swap`,
  `ks_write_through`, `ks_quiet`), on the bus process's thread, reading live
  state at a boundary, where that state is the boundary's image. Detaching it
  is *Independent Components*' work (Roadmap v2.1 §9B: "disk-image I/O —
  their host-facing halves detached").
- **The measurement images' disk insert** (`rpo_disk_drain_cb`, `main.c:568`)
  is made once from the drain within the first 32 steps of a non-Kickstart
  measurement run. ADR-0061 D6 admits an insert "only between machine steps",
  but ADR-0063 D1 (5) puts a disk change at the barrier's step boundary. It is
  an instrument's setup, not a live event, and is recorded as a departure
  (C-0068-RPO).
- **The serial line's far end** is absent on the board and in the exporter
  (`am_chipset_serial_rx` and `_tx` have no caller outside tests). When one
  exists it joins the port as a queue kind, with its machine-facing step in
  `am_input_port_boundary`.
- **Reset and STATUS events in the script grammar**, so that /KBRST gets an
  exporter-level determinism check (Gate 0 question 11): R0521's grammar
  (R-0068-GRAMMAR). R0520's own host test covers /KBRST through the port
  (D8 T4).

### D8 — Structure checks, the sweep and the tests

- **A new check, `tests/check_input_boundary.sh`:** (1) in `src/hal`, the six
  model machine-entry functions and the /KBRST `am_machine_reset` (the call
  inside a block conditioned on `am_kbd_reset_asserted`) appear only in
  `am_input_port.c`, plus the named bring-up stage; (2) the bridge's sinks in
  `kbd_input.c` call only the port's push; (3) the guest loop calls `on_line`
  and `on_field` only after `am_line_watch_step` reports a closed line, and
  calls `am_line_watch_rebase` after them; (4) `am_input_port_boundary`'s
  order is tick, hook, events, reset; (5) the exporter's new-machine loop
  calls `am_machine_line_advance`, then its tick, hook and events, then
  `am_machine_line_barriers`. Mutation-tested.
- **The guards that pin today's order**, amended where their assertions live
  (ADR-0066 R-DN2's rule and CLAUDE.md; Manifest §36.2 for the frozen half):
  `check_input_integration.sh` (governor, poll, then the port's boundary),
  `check_pointing_integration.sh:95-117` (the hook after the tick, now inside
  the port; the sink pushes), `check_uart_overrun.sh` (the decode in
  `ks_drain`, `ks_field`, `hal_wait_cb`, unchanged), `check_kbd_reset.sh`
  (machine then model, now inside the port), and
  `check_denise_process_structure.sh` check (14) (the merge's site: the step's
  boundary, and `am_machine_line_advance` on the deferred schedule).
- **Other sweep items:** the contract comments in `am_machine.h` for the step,
  the line call and `am_line_t`; `kbd_input.c`'s citation of
  Exec-Architecture v1.4 §10, replaced where the code changes (that document
  is not a design input, Francesco 2026-09-29); the board's `sizeof
  (am_machine_t)` assertion and disk-block offsets, predicted then measured
  (ADR-0054 D5).
- **R0520's tests** (`releases/R0520_HAL_Models_Barrier/tests/host/`):
  **T1** sprites colliding on every line: a step-only driver and the line loop
  give the same `CLXDAT` after every boundary (R-DN9's regression);
  **T2** a step-only run over 20,000 lines returns `AM_OK` with the FIFO empty
  after every boundary, and a FIFO forced full fails the step with
  `AM_ERROR_CAPACITY` without dropping the entry; **T3** the port's order: a
  key queued before a field-closing boundary reaches CIA-A after the tick and
  the hook, and a RESET queued there takes the machine reset at that boundary,
  machine before model; **T4** /KBRST on two machines driven identically
  through the port with a line attached: identical barrier hashes; **T5** a
  full queue refuses and counts, the bridge's recovery then releases every
  held key and the buttons, and the type-ahead's $FA is unchanged;
  **T6** `am_machine_line` against `am_machine_line_advance` plus
  `am_machine_line_barriers`: identical barrier hashes over a title;
  **T7** the line watch: boundaries detected exactly at serial changes, and a
  reset inside the field callback followed by `am_line_watch_rebase` gives no
  spurious boundary; **T8** the new-machine exporter against the Reference
  exporter on one script with an event at 0:0, an event at a field's line 0,
  a SKIPPED-late event, a disk insert and a type-ahead overflow: identical E
  and F lines; **T9** direct steps between line calls with a line attached:
  the mask OR-accumulates and a reset clears it.
- **Gate 4:** the three titles at ε = 0 against golden; the barriers identical
  across two runs; R0518's and R0519's frozen suites unchanged; `verify`; the
  cost measured solo against R0519.
- **Gate 3 runs escalated** (`gate-new-mechanism-implementation`): D1 changes
  `am_machine_step`'s contract.

## Alternatives considered

- **The board calls `am_machine_line` instead of `am_machine_step`.**
  Rejected: the board's drain needs a per-step cadence (the audio producer's
  deadline, R0453 and R0483), and its LED sampling must run after every step to
  catch a 15-clock pulse. Inside one call the line loop offers neither. The
  harnesses and tools that step the machine would also keep the defect.
- **A step-level merge only for the board, the line loop unchanged.**
  Rejected: two merge sites for one rule. D1 makes the step's the only one on
  the host schedule.
- **D1's duties on the deferred schedule too.** Rejected: that would change
  R0519's frozen sub-case (two checks at `test_paula_output.c:370, 380`) and
  amend ADR-0067 D3's deferred clause, for an instrument only the line loop
  uses.
- **A callback inside `am_machine_line` before the barriers** (revision 1's
  `on_boundary`). Rejected: it moved the exporter's events off their boundary
  at the first line and at a field's line 0 (attempt 1, B3), and it calls back
  into the driver from inside the machine. The two phases keep the exporter's
  code literally.
- **The exporter through `am_input_port`.** Rejected: its script carries disk
  events and a per-event result printed on its E line; routing them through
  the live queue would change both for no gain.
- **The models move into `am_machine_t`.** Rejected for now: they are the
  HAL's, initialised and bound by their drivers (`am_kbd_model_init` then
  `am_kbd_bind`, ADR-0034 D9's seam), and the board's size assertion would
  move for no behavioural gain.
- **A snapshot of `pend`/`btn`/`sw` taken at the boundary, with
  `am_pointing_post` left in the decode path.** Rejected: `pend` would be
  written mid-line by the decode and at the boundary by the hook, and the
  exporter calls `am_pointing_post` at the boundary already.
- **Coalescing queued pointing motion.** Rejected: `am_pointing_post` clamps
  `pend` per post (±128, `dropped`), so a summed delta is not the same as the
  sequence of posts.
- **A refusal without recovery.** Rejected: a refused BREAK leaves no SEQ gap,
  so nothing would release the key (attempt 1, C4).
- **/KBRST at any boundary.** Rejected: nothing asks for it, and today's board
  takes it per field (Smallest Correct Change).

## Consequences

- **R-DN9 closes for every driver on the host schedule.** Board images report
  hardware collisions again, one line late under Erratum E1 as the line loop
  does, and no FIFO overflow is silent.
- **The board's input timing changes.** A key reaches CIA-A at the next line
  boundary, after the field's tick when the boundary closes a field. A pointer
  event at a field-closing boundary reaches the next field's hook. ADR-0034
  D2's invariant holds on the board.
- **The barrier hash moves after the exporter's input steps.** The barrier
  stream is not a golden: the acceptance compares two runs of the same build,
  and the F and E lines are unchanged.
- **Cost.** One serial comparison per step. Per closed line on the host
  schedule: the merge and, with no line attached, the FIFO pop, which moved
  here from `am_machine_line` and now also runs on the board. On the board,
  one port call per line. Measured at Gate 4 on the host against R0519. The
  board's figure is Francesco's to take, and it matters while R-DN6 has fired
  without attribution.
- `am_machine_t` grows by the attach flag and the accumulated mask, and the
  board's size assertion is revised at Gate 3.

## Amends

- **ADR-0066 D4** ("The boundary that closes serials S…S+k−1 waits, before its
  first barrier, until Denise has processed every serial ≤ S+k−2 … its first
  barrier merges"): on the host schedule the wait, the merge and the row
  delivery run at the end of the step that closes the line, for every driver.
  The post-filter mask is OR-accumulated until a barrier hashes it, cleared by
  a reset. With no line attached the step pops the closed records. A full FIFO
  fails the step. On the deferred schedule, unchanged.
- **ADR-0066 D6** (`am_machine_line` "steps until the bus's open serial
  changes, then runs one barrier per closed, non-reset-only serial"): the
  barriers are `am_machine_line_barriers`; the merge is no longer at their
  first barrier on the host schedule, which hashes the accumulated mask.
- **ADR-0066 D3** (the bus delivers rows at the hpos-0 hook and "at every
  barrier"): at every boundary, the step's on the host schedule.
- **ADR-0066 D1** ("until R0520 moves the board's /KBRST to the barrier it
  runs inside `on_frame`, mid-step"): /KBRST is taken at a field-closing step
  boundary by `am_input_port_boundary`, between steps (R-DN8).
- **ADR-0067 D3**, clause on the deferred schedule ("Paula processes at
  `am_machine_line`'s boundary"): at `am_machine_line_advance`'s boundary.
  Unchanged in content.
- **ADR-0063 D1 (1)** ("the merges and hashes applied in line order"): the
  HAL-side steps of a k-line boundary run once, before its first barrier.
- **ADR-0063 D1 (5)**, "Where the split falls": the split falls at the queue.
  The host-facing half is the decode up to the queued event.
  `am_pointing_post`, `am_kbd_post_reset` and `am_kbd_post_event` run at the
  boundary when their event is popped, and no snapshot is taken. The
  measurement images' one-time insert is a recorded departure (C-0068-RPO).
- **ADR-0063 D4 (b)** ("the HAL-side models' machine-facing steps (D1 (5))
  against the bus process's live state, in the exporter's order"): on the
  board they are `am_input_port_boundary`'s steps 1 and 2, followed by the
  reset (step 3) and the disk change; in the exporter, its own code; in both,
  between `am_machine_line_advance` and `am_machine_line_barriers`.
- **ADR-0063 D5**: the board's hash against the host run is deferred to R0521
  (R-0068-BOARD); the publications' hashing is R0521's with R-SK10.
- **R0517 `specs/line_loop.md` §2** (events applied by the exporter before
  `am_machine_line`): for the new machine they are applied between the two
  phases, and once before the first line.

## Decisions for Francesco

1. **Ratify D1–D8 with the amendments above.**
2. **Approve, under Manifest §28.3, that R0520 corrects R0518's defect R-DN9
   for every driver (D1)**, not only on the board. R0520's objective is the
   board's boundary. Correcting `am_machine_step` for the harnesses and tools
   as well is a defect correction of R0518 inside it, the case ADR-0067
   Decision (2) put to him for R-DN7.

## Register

- **R-DN9** closed by R0520's freeze. **R-DN8** closed by this ADR's
  ratification (the premise restated in §Amends).
- **R-DN4**: its R0520 sentence (R0517's `now_index − start_index` across a
  rewound `cck`) is moot. The serial loop and the reset between steps leave
  nothing for R0520.
- **R-SK13**: R0520's half (events at the barrier) is disposed of by D2 and
  D6; R0521's half (the hash's field list) remains.
- **R-SK10** amended: it also carries ADR-0063 D5's publications (D4's
  record). Owner R0521.
- **R-0068-BOARD** the board's barrier hash and its comparison with the host
  run, with live input recorded and replayed. Owner: R0521. Trigger: R0521's
  Gate 0.
- **R-0068-GRAMMAR** reset and STATUS events in the script grammar. Owner:
  R0521. Trigger: R0521's Gate 0.
- **R-0068-FIFO** the closed-record FIFO's 4,095 entries against a step's line
  ends, which no bound in the record caps. Owner: the Scanline Skeleton
  milestone. Trigger: a title or harness that reaches it
  (`AM_ERROR_CAPACITY`).
- **C-0068-RPO** the measurement images' one-time insert from the drain.
  Owner: *Independent Components*. Trigger: its Gate 0, or the next release
  that changes those images.
- **C-0068-Q** the queue's capacity (2,048) and the refusal-as-gap rule.
  Owner: the Scanline Skeleton milestone. Trigger: a sitting that reports a
  nonzero refusal count.
