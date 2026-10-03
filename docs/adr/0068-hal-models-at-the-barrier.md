# ADR-0068 — The HAL-side models at the barrier: the boundary in every step, the input through a queue

- **Status:** **PROPOSED** (revision 1, 2026-10-03) — Scanline Skeleton milestone, R0520, decision 6 of R0516's seven. Awaits its blind Gate 2 and Francesco's ratification. **This ADR amends ratified ADR-0066 (D1, D4), ADR-0063 (D1 (5), D2 (b)) and R0517's finalised specification (`line_loop.md` §2) in the clauses §Amends lists.** Implements Manifest v2.1 §17.3 (the HAL-side models' machine-facing steps execute at the barrier; their host-facing halves publish the events they gathered) and ADR-0063 D1 (5), and restores ADR-0034 D2's invariant on the board.
- **Scope:** the new machine's line boundary (`src/machine/am_machine.c`), the HAL-side models' entry at the boundary (a new common HAL unit, `src/hal/am_input_port.c`), the board's Kickstart guest loop (`src/hal/rpi4/main.c`, `guest.c`, `kbd_input.c`) and the new machine's exporter (`tools/refexport/refexport.c` under `RX_NEW_MACHINE`). The keyboard and pointing models' behaviour is unchanged (ADR-0034, its Amendment A1). The Frozen Reference is untouched.

## Context

Seven facts fix this ADR's shape (R0520 Gate 0,
`releases/R0520_HAL_Models_Barrier/R0520_HAL_Models_Barrier.md`):

1. **The board has never run the barrier.** It drives `am_machine_step` only
   (`src/hal/rpi4/guest.c:178, 400, 515, 633, 828`). Denise's collision merge
   lives in `am_machine_line` alone (`am_machine.c:1014`), so on every board
   image since R0518 the guest reads `CLXDAT` as zero. The closed-record FIFO,
   emptied only by `am_machine_line`, fills after about sixteen fields; a full
   FIFO drops the record and sets `den_closed_overflow` (`am_bus.c:1161`),
   which only `am_machine_line` checks (`am_machine.c:978`, against `:296`).
   Run on the host: steps only, `CLXDAT = 0000`; the line loop, `0267`
   (register R-DN9).
2. **The board enters the models mid-line.** `kbd_input_poll` runs from
   `ks_drain` every 32 steps (`main.c:2155`), from `hal_wait_cb`
   (`main.c:339`) and from `ks_field` (`main.c:2395`). Its sinks call
   `am_kbd_post_event`, `am_kbd_post_reset` and `am_pointing_post` at once
   (`kbd_input.c:43-78`), and `am_kbd_post_event` clocks bits into CIA-A
   through `try_present`. ADR-0034 D2 already requires otherwise: "the CIA
   model is mutated solely at the event boundary, with scanline-boundary
   visibility".
3. **In `ks_field` the poll precedes the field's tick** (`main.c:2395-2397`):
   live events reach the models before the keyboard tick and the pointing
   hook. The exporter runs the tick, then the hook, then the script events
   (`refexport.c:301-305, 337-338`), and Manifest v2.1 §17.3 fixes that order
   for both: "on the boundary that closes a field, the keyboard model's tick
   and then the pointing model's field hook; then the input script's events
   ... or, on the board, the live input events the host-facing halves
   gathered, in the same place, through the same model entry points".
4. **The barrier hash is taken before the exporter's input steps.**
   `am_machine_line` runs its barriers before it returns
   (`am_machine.c:1026-1039`); the exporter ticks, hooks and applies events
   after (`refexport.c:301-305, 337-338`). ADR-0063 D4 (d) hashes "the image
   of this barrier", after the merge, which includes those steps.
5. **/KBRST is taken in `ks_field`, between steps**, at a field-closing
   step boundary (`main.c:2424-2459`), not "inside `on_frame`, mid-step" as
   ADR-0066 D1 says (register R-DN8).
6. **`am_pointing_post` touches model state only** (`pend[]`, `btn`, `sw`, the
   present flags), and `am_pointing_model_field` decrements `pend[]` and
   leaves a carry: both halves read and write `pend`. **`am_kbd_post_reset`
   touches model state only** (it never calls `try_present` or an `am_cia_*`
   function). ADR-0063 D1 (5) classes the first as host-facing and the second
   as machine-facing.
7. **The link is bounded**: 115,200 baud (`uart0.c`), 5-byte packets
   (`AM_PKT_LEN`, `am_packet.h`), so at most 2,304 packets a second reach the
   bridge.

## Decision

### D1 — The boundary's machine-side duties run in the step that closes a line, for every driver

At the end of every `am_machine_step` that closes one or more lines (the
bus's open serial changed during the step), after the step's existing Paula
duties (ADR-0067 D3), the machine performs **the boundary's machine-side
duties**: Denise's wait to S+k−2 and the collision merge into `CLXDAT` under
ADR-0066 D4's rule and Erratum E1, then the row delivery (ADR-0066 D3). These
are the duties ADR-0066 placed in `am_machine_line`, at the same step
boundary: `am_machine_line` steps until the serial changes, so the step that
closes the line is the step at whose end its boundary ran. Moving them into
the step makes them independent of the driver. The board, the measurement
images, the research tools and every harness that steps the machine now get
the merge exactly where the line loop gets it.

- **The post-filter mask** the merge ORs into `CLXDAT` is kept in
  `am_machine_t` until a barrier hashes it. The first barrier of the next
  `am_machine_line` call hashes it and clears it (ADR-0066 D6's "first
  barrier" rule, unchanged in content). A step-only driver hashes nothing,
  and the mask is replaced at the next boundary that merges.
- **The closed-record FIFO** is consumed by the barriers when a line is
  attached (`am_line_attach`), as today. With no line attached, the step's
  boundary consumes the records it merged and keeps no digest, since without a
  barrier nothing is hashed. **A full FIFO is a status error of
  `am_machine_step`** (`AM_ERROR_CAPACITY`), never a dropped record; with
  either consumer the FIFO cannot fill: it is emptied at every boundary, and
  a single step's line ends are bounded far below its 4,096 entries (ADR-0066
  R-DN4; R0518 Gate 3 rendering R4).
- **Nothing else moves.** The barriers, their hash and the reset-only digest
  list stay in `am_machine_line` (ADR-0066 D6, ADR-0067 D4).

### D2 — The line loop gains a boundary hook, so the barrier hashes the image after the HAL-side steps

`am_line_t` gains `on_boundary(void *ctx, am_machine_t *m)` and its context.
`am_machine_line` calls it once per call, after the last step (whose end ran
D1's duties) and before the first barrier. The HAL-side models' machine-facing
steps and the due events run there, so every barrier of the call hashes the
image after them, as ADR-0063 D4 (d) requires (fact 4). With no hook set, the
loop behaves exactly as today.

A step that spans k line ends gets one hook call, at its end: the machine
offers no boundary inside a step. ADR-0063 D1 places all k barriers of such
a step at that one boundary, and the exporter tests its predicate once per
`am_machine_line` call today.

### D3 — One implementation of the machine-facing steps and their order: `am_input_port`

A new common HAL unit, `am_input_port` (`src/hal/am_input_port.c`,
`include/aminds/am_input_port.h`), holds pointers to the keyboard model and the
pointing model, and an event queue (D4). Its one machine-facing entry point,
`am_input_port_boundary(port, field_closed, field_us)`, executes at a
boundary, in Manifest v2.1 §17.3's order:

1. if `field_closed`: `am_kbd_model_tick(kbd, field_us)`, then
   `am_pointing_model_field(ptr)`;
2. every queued event, in order, through the models' own entry points
   (`am_kbd_post_event`, `am_kbd_post_reset`, `am_pointing_post`); for a key
   event, an optional observer (the board's disk-select gesture,
   `am_disk_select_event`) is called after the model, so the guest still gets
   the event first (R0479);
3. if `field_closed` and `am_kbd_reset_asserted(kbd)`: `am_machine_reset`, the
   driver's `on_machine_reset` callback (the board's `gov_prime`), then
   `am_kbd_model_reset`, in `ks_field`'s normative order (machine first, then
   the model).

Every call to those five model entry points, and to `am_machine_reset` for
/KBRST, is made from this function and from nowhere else in `src/hal` or in
the exporter's new-machine path. **/KBRST stays field-granular**: the reset is
taken at a field-closing boundary, as on today's board. The event that
asserted it may arrive at any boundary, and if it arrives at the field-closing
boundary itself (step 2), the reset is taken at that same boundary (step 3).
The exporter has no reset event and never asserts it.

**What changes against today's board, and why it is faithful.** A key now
reaches CIA-A at the next line boundary (at most one line plus the decode
cadence later) and after the field's tick, never mid-line before it. That is
Manifest v2.1 §17.3's order (fact 3) and ADR-0034 D2's invariant (fact 2).
ADR-0063 D1 (5) already announced it: "This changes today's board image".

### D4 — The queue is the host-facing halves' publication

The host-facing half of the keyboard and the pointing device is the RP2040
packet decode (`am_input_bridge`) up to the queued event. The bridge's three
sinks (`kbd_input.c`) only **push** an event: `{KEY, am_kbd_event_t}`,
`{RESET}` or `{POINTING, am_pointing_event_t}`. Only
`am_input_port_boundary` pops. The decode may run anywhere the board runs it
today (`ks_drain`, `hal_wait_cb`, `ks_field`), because it touches no machine
state.

- **The queue is the snapshot ADR-0063 D1 (5) asks for.** `am_pointing_post`
  runs at the boundary when its event is popped, exactly where the exporter
  calls it. So `pend[]` is written by both entry points, but only at
  boundaries, and its carry stays with the model (fact 6).
- **Capacity: 1,024 events**, about 0.44 s of a saturated link (fact 7),
  covering the board's longest stops between boundaries (the SD write-back
  stops, during which `hal_wait_cb` decodes). It is separate from the
  keyboard model's own 10-deep type-ahead, whose overflow the guest sees as
  $FA (ADR-0034); the queue never changes that buffer's behaviour.
- **A full queue refuses the event at the push** and counts it
  (`port->refused`). It is host-side input loss of the same class as a UART
  receive overrun, which the board already counts and reports. It is not a
  machine record: the machine sees only what the queue published, so the run
  stays a deterministic function of the published events. The board's status
  line prints the count beside the UART's.
- **Hashing.** The events popped at a boundary are the publication ADR-0063 D5
  names ("the host-facing halves' publications"). Their place in the barrier
  hash is R0521's, with the models' state (R-SK10). This ADR defines the
  record: the events in pop order, by kind and named field.

### D5 — The board: the boundary after every step that closes a line

The Kickstart guest loop (`guest.c`) remembers the bus's open serial. After
every step whose serial changed, it calls `on_field(ctx)` when
`timing.frame` changed too, as today (`guest.c:850-854`), and the new
`on_line(ctx)` otherwise. A field change always closes a line, at the same
step boundary (Gate 0 B4).

- `ks_line`: `am_input_port_boundary(port, 0, 0)`.
- `ks_field`: `gov_field_paced(ctx)` first and complete (ADR-0056 A3.5,
  unchanged), then `kbd_input_poll()` (decode only), then
  `am_input_port_boundary(port, 1, AM_KS_FIELD_US)`, which replaces today's
  tick, hook and /KBRST block; then the disk change and the write-through,
  unchanged and in today's order (R0479, R0480).

The board attaches **no line** in this release: it runs D1's duties and the
HAL-side steps at every boundary, but no barrier hash (D6). The drain cadence
(`DRAIN_EVERY`, the audio producer, `vs_poll`, the console's transmit ring),
the LED sampling after every step and the per-step `max_step_cck` are
unchanged. They touch no state the barrier owns, and their placement is
*Independent Components*' audit to make (Roadmap v2.1 §9B).

### D6 — The exporter: its input in the hook

Under `RX_NEW_MACHINE` the exporter's tick, pointing hook and due script
events move into `on_boundary` (D2), through `am_input_port_boundary`. Script
events are pushed to the port's queue, under the exporter's predicate
unchanged, and popped by the same call; the field tick fires when `on_frame`
fired during the call. The order and the boundary are today's, so every F line
is unchanged: the input steps change no row and no sample. What changes is
that the barriers now hash the image after them (fact 4). The Reference build
(`am_machine_step`) is unchanged.

### D7 — What stays where it is, recorded

- **The board's barrier hash and its comparison with the host run**
  (ADR-0063 D5: "the board hashes the same state against the host run of the
  same build") need the board's live events recorded with their boundaries and
  replayed on the host. They go to R0521 (the exporter's record and the
  complete hash) as R-0068-BOARD.
- **Disk-image I/O stays inline at the field boundary** (`ks_disk_swap`,
  `ks_write_through`, `ks_quiet`), on the bus process's thread, reading live
  state at a barrier, where that state is the barrier's image. Detaching it as
  a process is *Independent Components*' work (Roadmap v2.1 §9B: "disk-image
  I/O — their host-facing halves detached").
- **The measurement images' disk insert** (`rpo_disk_drain_cb`, `main.c:568`)
  is made once from the drain within the first 32 steps of a non-Kickstart
  measurement run. ADR-0061 D6 admits an insert between steps; it is an
  instrument's setup, not a live event. Recorded as C-0068-RPO.
- **The serial line's far end** is absent on the board and in the exporter
  (`am_chipset_serial_rx` and `_tx` have no caller outside tests). When one
  exists, it joins the port as a queue kind, with its machine-facing step in
  `am_input_port_boundary`.
- **A determinism check of /KBRST** comes from R0520's own host test, which
  drives the port (D8). The exporter's script grammar gains no reset event
  here; that grammar is R0521's.

### D8 — Structure checks, the sweep and the tests

- A new check, `tests/check_input_boundary.sh`: (1) the five model entry
  points and `am_machine_reset` for /KBRST are called only from
  `am_input_port.c` in `src/hal` and in `refexport.c`'s new-machine path;
  (2) the bridge's sinks in `kbd_input.c` call only the port's push; (3) the
  guest loop calls `on_line` and `on_field` only after a serial change;
  (4) `am_input_port_boundary`'s order is tick, hook, events, reset.
  Mutation-tested.
- The three guards that pin today's order are amended where their assertions
  live (Manifest §36.2): `check_input_integration.sh` (governor, poll, then
  the port's boundary instead of the tick), `check_uart_overrun.sh` (the
  decode in `ks_drain`, `ks_field`, `hal_wait_cb`, unchanged) and
  `check_kbd_reset.sh` (its order, machine then model, now inside the port).
- `kbd_input.c`'s citation of Exec-Architecture v1.4 §10 is replaced where the
  code changes; that document is not a design input (Francesco, 2026-09-29).
- R0520's tests (`releases/R0520_HAL_Models_Barrier/tests/host/`):
  **T1** sprites colliding on every line: a step-only driver and the line
  loop give the same `CLXDAT` after every boundary (R-DN9's regression);
  **T2** a step-only run over 20,000 lines returns `AM_OK` with the FIFO
  empty, and a FIFO forced full returns `AM_ERROR_CAPACITY`; **T3** the
  port's order: a key queued before a field-closing boundary reaches CIA-A
  after the tick and the hook, and a RESET queued at it takes the machine
  reset at that boundary, machine before model; **T4** /KBRST twice on two
  machines: identical barrier hashes; **T5** a full queue refuses and counts,
  and the type-ahead's $FA is unchanged; **T6** the line loop with and
  without a hook that does nothing: identical barrier hashes.
- Gate 4: the three titles at ε = 0 against golden, the barriers identical
  across two runs, R0518's and R0519's frozen suites unchanged, `verify`,
  the cost measured solo against R0519.

## Alternatives considered

- **The board calls `am_machine_line` instead of `am_machine_step`.**
  Rejected: the board's drain needs a per-step cadence (the audio producer's
  deadline, R0453/R0483), and its LED sampling must run after every step to
  catch a 15-clock pulse. Inside one call the line loop offers neither. The
  harnesses and tools that step the machine would also keep the defect.
- **A step-level merge only for the board, the line loop unchanged.**
  Rejected: two merge sites for one rule. D1 is that merge, made the only one.
- **The input steps stay after `am_machine_line` returns (no hook).**
  Rejected: the barrier would hash an image without them, against ADR-0063
  D4 (d) (fact 4).
- **The models move into `am_machine_t`.** Rejected for now: they are the
  HAL's, initialised and bound by their drivers (`am_kbd_model_init` then
  `am_kbd_bind`, ADR-0034 D9's seam), and the board's size
  assertion and disk-block offsets would move for no behavioural gain. The
  port is the driver's, like the models.
- **A snapshot of `pend`/`btn`/`sw` taken at the boundary, `am_pointing_post`
  left in the decode path.** Rejected: `pend` would be written mid-line by the
  decode and at the boundary by the hook, and the exporter calls
  `am_pointing_post` at the boundary already. The queue is simpler and is
  what the exporter does.
- **Coalescing queued pointing motion.** Rejected: `am_pointing_post` clamps
  `pend` per post (±128, `dropped`), so a summed delta is not the same as the
  sequence of posts.
- **/KBRST at any boundary.** Rejected: no behaviour asks for it, and today's
  board takes it per field (Smallest Correct Change).

## Consequences

- **R-DN9 closes for every driver**: board images report hardware collisions
  again, one line late under Erratum E1, as the line loop does; no FIFO can
  overflow silently.
- **The board's input timing changes**: a key reaches CIA-A at the next line
  boundary, after the field's tick when the boundary closes a field. ADR-0034
  D2's invariant holds on the board again.
- **The barrier hash changes position** relative to the input steps. The
  barrier stream is not a golden: the acceptance compares two runs of the same
  build, and the F lines are unchanged.
- **Cost**: one serial comparison per step, and per line one boundary call on
  the board. Measured at Gate 4 on the host against R0519; the board's figure
  is Francesco's (R-DN6 has fired and is not yet attributed).
- `am_machine_t` grows by the mask kept for the first barrier. The board's
  size assertion is revised at Gate 3, predicted, then measured (ADR-0054 D5).

## Amends

- **ADR-0066 D4** ("the merge ... in `am_machine_line`"): the wait, the merge
  and the row delivery run at the end of the step that closes the line, for
  every driver; the post-filter mask is kept until the first barrier hashes
  it; with no line attached the step consumes the closed records; a full FIFO
  is `AM_ERROR_CAPACITY` from `am_machine_step`.
- **ADR-0066 D1** ("until R0520 moves the board's /KBRST to the barrier it
  runs inside `on_frame`, mid-step"): /KBRST is taken at a field-closing step
  boundary by `am_input_port_boundary`, between steps (R-DN8).
- **ADR-0063 D1 (5)**, "Where the split falls": the split falls at the queue.
  The host-facing half is the decode up to the queued event; `am_pointing_post`
  and `am_kbd_post_reset`, with `am_kbd_post_event`, run at the boundary when
  their event is popped, so no snapshot is taken.
- **ADR-0063 D2 (b)**: "the HAL-side models' machine-facing steps ... in the
  exporter's order" are `am_input_port_boundary`'s steps 1 and 2, called from
  `on_boundary` before the barriers; the board's reset follows in step 3, and
  the disk change after it in `ks_field`.
- **R0517 `specs/line_loop.md` §2** (events applied by the exporter before
  `am_machine_line`): for the new machine they are applied in `on_boundary`.

## Register

- **R-DN9** closed by R0520's freeze. **R-DN8** closed by this ADR's
  ratification (the premise restated).
- **R-0068-BOARD** the board's barrier hash and its comparison with the host
  run, with live input recorded and replayed. Owner: R0521. Trigger: R0521's
  Gate 0.
- **C-0068-RPO** the measurement images' one-time insert from the drain.
  Owner: *Independent Components*. Trigger: its Gate 0, or the next release
  that changes those images.
- **C-0068-Q** the queue's capacity (1,024) and the refusal rule. Owner: the
  Scanline Skeleton milestone. Trigger: a sitting that reports a nonzero
  refusal count.
