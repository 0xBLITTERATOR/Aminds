# ADR-0068 — The HAL-side models at the barrier: the boundary in every step, the input through a queue

- **Status:** **RATIFIED by Francesco 2026-10-03** ("Ratifico ADR-0068"; revision 5) — Scanline Skeleton milestone, R0520, decision 6 of R0516's seven. Four blind Gate 2 reviews preceded ratification; their history is in `releases/R0520_HAL_Models_Barrier/docs/adr_history.md`, not here. The ratification covers the two decisions in §Decisions, including the confirmation of R0520's scope as amended at Gate 0. **This ADR amends ratified ADR-0066 (D1, D3, D4, D6), ADR-0067 (D3, D4), ADR-0063 (D1's opening paragraph, D1 (5), D4 (b), D5) and ADR-0044 D2's inline ADR-0066 annotation, annotated inline in the ratification commit; it supersedes, by declaration and never by edit (Manifest §36.2), the clauses §Amends lists in the frozen specifications of R0517 (`line_loop.md` §2, §5), R0518 (`denise_process.md` §2, §4, §8) and R0519 (`paula_output.md`). It changes a HAL boundary (Manifest §6.3, §14.4): the HAL→model call becomes a queued event, the change ADR-0063 D1 (5) assigned to this ADR.** Implements Manifest v2.1 §17.3 (the HAL-side models' machine-facing steps execute at the barrier; their host-facing halves publish the events they gathered) and ADR-0063 D1 (5), and builds on the board, for the first time, ADR-0034 D2's "Deterministic Event Boundary".
- **Scope:** the new machine's line boundary (`src/machine/am_machine.c`, `am_machine.h`), a new common HAL unit (`src/hal/am_input_port.c`), the RP2040 bridge's recovery entry (`src/hal/am_input_bridge.c`), the board's Kickstart guest loop (`src/hal/rpi4/main.c`, `guest.c`, `kbd_input.c`) and the new machine's exporter loop (`tools/refexport/refexport.c` under `RX_NEW_MACHINE`). The keyboard and pointing models' behaviour is unchanged (ADR-0034 and its Amendment A1). The Frozen Reference is untouched.

> **Erratum E1 to ADR-0068, approved by Francesco 2026-10-03** ("ADR-0068 approvata"; register E-0068-1, found by R0520's Gate 3). Three editorial inconsistencies in the text above, corrected here without editing it; no decision changes, and the code has followed D1 throughout:
> 1. §Amends, the ADR-0066 D4 bullet, says that "with no line attached the step pops the closed records". Read with D1: with no line attached the machine **retains no closed record**, so nothing is popped.
> 2. D1's list of `clx_merged`'s writers ("the merge, the first barrier's clear and `am_chipset_reset`") omits **`am_line_attach`**, which clears it by D1's own definition ("`am_line_attach` discards any mask … left from an earlier attachment") and in R0520's spec.
> 3. The Scope line names `src/hal/am_input_bridge.c` ("the RP2040 bridge's recovery entry"), but D4 leaves the bridge **unchanged**; the recovery is the port's. The bridge was not modified.

> **Amendment A1 (R0524) RATIFIED by Francesco 2026-10-04** ("Ratifico Aq e Adr-0068", revision 2) — see the end of this document.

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
7. **The link is bounded and has no flow control.** It runs at 115,200 baud
   (`uart0.c`) with 5-byte packets (`AM_PKT_LEN`, `am_packet.h`): at most
   2,304 packets a second. The PL011 is enabled with UARTEN, TXE and RXE only,
   without RTSEn or CTSEn (`uart0.c:160`), so the Pi cannot hold the RP2040
   back. Most packets give one event; a SEQ gap gives up to 131 (`release_all`,
   up to 128 BREAKs, `am_input_bridge.c:65-75`; `clear_pointing`, 2, `:53-57`;
   then the packet's own event), a detach up to 129. **The bridge forgets a key
   before it emits the BREAK** (`held_set(..., false)` then `emit_event`,
   `am_input_bridge.c:71-72, 110-111`), so its held set records what it
   decoded, not what the models received.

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
- **Attachment is per machine, the taps stay process-wide.** `am_machine_t`
  records whether a line is attached (`am_line_attach` sets it,
  `am_line_detach` clears it), and `am_line_attach`/`am_line_detach` mirror
  it into `am_bus_t` (`den_retain`), because the decision to push a closed
  record is the bus's own (`bus_den_hand_over`, `am_bus.c:1211-1213`). The write
  taps stay process-wide, as R-SK12 decided, with their owner pointer
  (`g_line_attached`, `am_machine.c:856`): `am_line_attach` is refused
  (`AM_ERROR_INVALID_ARGUMENT`) while any line holds the taps, so at most one
  machine per process has a line attached at a time. `am_line_detach`
  matches the line against the taps' owner pointer, so a line can be
  detached even after its machine was cleared by `memset`.
- **The line phases require the attached line.** `am_machine_line`,
  `am_machine_line_advance` and `am_machine_line_barriers` return
  `AM_ERROR_INVALID_ARGUMENT` unless `line` is the machine's attached line. An
  unattached caller would otherwise step a machine whose step consumes the
  closed records, and get no barriers silently.
- **With no line attached, the machine retains no closed record.** The bus
  does not push to the FIFO; it counts, per step, the first non-reset-only
  serial closed and how many were closed (S and k), which is all the merge
  needs. The two counters live in `am_bus_t`, are zeroed at the start of
  every `am_machine_step`, and are not touched by `am_bus_reset`, so a machine
  reset inside a step (admitted from `on_frame`) does not lose a count. No
  digest and no mask are kept, because without a line nothing is hashed. So a
  step-only driver cannot fail on the FIFO's capacity, however many line ends
  one step holds. A record closed before a line attaches, reset-only records
  included, is therefore never hashed: a driver that wants a reset's record in
  its first barrier attaches its line before that reset (D6 does, for the
  exporter).
- **With a line attached**, the step does not pop: the barriers consume the
  FIFO (ADR-0066 D6, ADR-0067 D4). The post-filter mask is **OR-accumulated**
  across the boundaries that merge before a barrier runs, in `am_chipset_t`
  beside `clxdat` (`clx_merged`), so that `am_chipset_reset`, which the `RESET`
  instruction reaches from inside the CPU's step, zeroes it with `clxdat`. Its
  writers are the merge, the first barrier's clear and `am_chipset_reset`,
  pinned by `check_denise_process_structure.sh` checks (13) and (14), amended.
  It is placed after the disk block, so the board's disk-block offset
  assertions (`main.c:226, 237`) do not move; if the layout forces otherwise
  they are re-measured (ADR-0054 D5).
  The first barrier of the next `am_machine_line_barriers` call (D2) hashes
  it and clears it. A machine reset and the `RESET` instruction clear it with
  `CLXDAT` (`am_chipset_reset`), so the hashed mask is the set of bits the
  merges ORed into `CLXDAT` that no reset has since zeroed. For the line loop,
  where only the call's last step closes lines, this is exactly today's mask.
  By definition, `am_line_attach` discards any mask, reset-only digest list
  and closed record left from an earlier attachment: it empties the FIFO
  (records left by a detach between the two phases, or by a `CAPACITY`
  return), so a new attachment's barriers hash only records closed while it
  was attached.
- **With a line attached, a full FIFO fails the step.** `bus_den_closed_push`
  refuses to push into a full FIFO and raises the step's overflow flag
  (`den_record_overflow`, the R-DN1 pattern), so `am_machine_step` returns
  `AM_ERROR_CAPACITY` at the clock of the refused push. Denise and Paula have
  still processed the record (`bus_den_hand_over` processes before it
  returns); only its barrier is lost, and the run is invalid from there.
  `den_closed_overflow` is kept as it is (`bus_den_open` sets it, and R0519's
  frozen T6 reads it, `test_paula_output.c:471, 479`). No upper bound on a
  step's line ends exists in the record (ADR-0066 D2: "at least 577–1,155 line
  ends in one step, more under display and other DMA"), so the capacity with a
  line attached is registered like R-DN1 (R-0068-FIFO).
- **Lines closed outside a step get no boundary.** `am_bus_elapse` advances
  the bus without a step (the harnesses `test_sprite_dma`, `test_ports`,
  `test_machine_cia`, `test_serial_uart`, R0518's `denise_scenario`, and the
  board's bring-up uses at `main.c:2946, 3136`). Their close counts are
  discarded at the next step's start, and their collision bits merge at the
  next boundary through Denise's fold, as they do today. Nothing frozen
  depends on it; it is named so that no reader takes `am_bus_elapse` for a
  driver.

### D2 — The line call in two phases, so the barrier hashes the image after the HAL-side steps

`am_machine_line` is split into two public phases:

- `am_machine_line_advance(machine, line)` steps until the bus's open serial
  changes (D1's duties run at the end of the last step on the host schedule;
  on the deferred schedule this phase performs them after its steps), and
  reports `steps`;
- `am_machine_line_barriers(machine, line)` runs one barrier per closed,
  non-reset-only serial, in order, exactly as today's loop
  (`am_machine.c:1018-1039`), and reports `lines_ended`.

`am_machine_line` is the two in sequence. For every caller that attached its
line and steps only through it (the exporter, R0518's and R0519's suites) it
behaves exactly as today. A caller that also steps the machine directly
across a line end between calls now gets `CLXDAT` merged at that step, not at
its next line call; the hashed mask is the same (T9). A driver runs the HAL-side models' machine-facing steps between
the phases, so every barrier of the boundary hashes the image after them
(ADR-0063 D4 (b), (d); fact 4). The phases are the line loop's own boundary,
with no callback into the driver, so nothing re-enters the machine from inside
a call.

A step spanning k line ends gives one boundary at its end, and the driver's
steps run once there, before the first of its k barriers. ADR-0063 D1 places
all k barriers at that one boundary. Its "merges and hashes applied in line
order" (D1) is read for the HAL-side steps the way ADR-0066 D4 read it for
Denise: one application at the boundary, hashed by the first barrier.

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** "No callback into the driver" stands: the driver's hash terms (`model_hash`, `pub_digest`, `pub_count`) are data it sets outside both phases' calls (ADR-0069 D5).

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
   and then the model (`check_kbd_reset.sh`). If `am_machine_reset` fails,
   the port **skips `on_machine_reset`**, still runs `am_kbd_model_reset`
   (so `reset_asserted` clears), and returns the failure as its status. On
   the board, `ks_field` (whose type is `void`, `guest.c:754`) prints
   `[R0520 KS] [FAIL] /KBRST am_machine_reset -> status N` and calls a new
   `guest_request_halt()`; the Kickstart loop checks that request after every
   `on_field`/`on_boundary` and returns 2, the path a failing step already
   takes (`guest.c:830-841`), which reaches `main.c`'s "the Kickstart stage
   STOPPED" line and its halt (`main.c:3413-3420`). The machine is no longer
   in a defined state. Today's board ignores the status (`main.c:2425` casts
   it to `(void)`), so this is a decision (§Decisions).

"Every queued event" means the events in the queue when the boundary starts:
the function takes the queue's tail at entry and pops up to it. The pop loop
takes an element and advances the head before it calls out, so a push from a
decode inside a wait hook during a callback cannot corrupt the queue; such a
push waits for the next boundary.

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** The queue's length is fixed at the first call of `port_take` (made after step 1, before any dispatch); `port_take` takes an element and advances the head before it returns it, so the same holds; the boundary's loop dispatches what `port_take` yields (A1.D2).

**Reach.** On the board, the keyboard and pointing models' machine-entry
functions (`am_kbd_post_event`, `am_kbd_post_reset`, `am_kbd_model_tick`,
`am_kbd_model_reset`, `am_pointing_post`, `am_pointing_model_field`) and the
/KBRST `am_machine_reset` (the call conditioned on `am_kbd_reset_asserted`)
are called from `am_input_port.c` and nowhere else. The one exception is
named: the R0422 bring-up smoke stage (`main.c:2512-2539`, the stage at
`:3950-3987`). It is compiled into **every** image, outside the
`AMINDS_BRINGUP_STAGES` and `AM_ENGINE_PROFILE` blocks; it runs after the
profile in the engine-profile image (whose block, `:3719-3949`, has no
`return`), after the stages in the non-Kickstart (R-PO) images, and is
unreachable in the Kickstart image (the `return` at `:3423`). Its model is initialised unbound (`am_kbd_model_init`, `:3978`, with
no `am_kbd_bind`), so it reaches no CIA and no machine. The exporter keeps its
own code for the same order (D6).

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** Reach: unchanged in content. Within `am_input_port.c` the entry points are called from the machine group only (A1.D3); the host group calls none.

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

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** The port gains an optional record sink, called for each call of `am_kbd_post_event`, `am_kbd_post_reset` and `am_pointing_post` at the pop loop and in the recovery, with the result (0 for true or `void`, 1 for false); the sink joins the callbacks that must not call `am_machine_step`, `am_machine_line*` or a model entry point, and the sink alone must not push to the port (ADR-0070 D3).

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** Read: "for each call of `am_kbd_post_event`, `am_kbd_post_reset` and `am_pointing_post` at the pop loop and in the recovery" means each call the machine half makes to dispatch an event `port_take` yielded, the queue's events and the recovery's alike (A1.D2; ADR-0070 D3 annotated likewise).

### D4 — The queue is the host-facing halves' publication, and a refusal recovers from what the models received

The host-facing half of the keyboard and the pointing device is the RP2040
packet decode (`am_input_bridge`) up to the queued event. The bridge's three
sinks (`kbd_input.c`) only **push** an event to the port: `{KEY,
am_kbd_event_t}`, `{RESET}` or `{POINTING, am_pointing_event_t}`. Only
`am_input_port_boundary` pops. The decode may run wherever the board runs it
today (`ks_drain`, `hal_wait_cb`, `ks_field`), because it touches no machine
state. The bridge itself is unchanged.

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** "Only `am_input_port_boundary` pops": the queue is popped only inside `port_take`, a function of the host half that the boundary pulls (A1.D2); no other function reads `head`, `q` or `count` to remove an event.

- **The queue is the snapshot ADR-0063 D1 (5) asks for.** `am_pointing_post`
  runs at the boundary when its event is popped, where the exporter calls it.
  So `pend[]` is written by both entry points, but only at boundaries, and its
  carry stays with the model (fact 6).
- **Capacity: 4,096 events.** The longest stops in which `hal_wait_cb`
  decodes without a boundary are the board's SD operations. `ks_disk_swap`
  runs, in one stop (`main.c:2316-2390`), the write-through of the outgoing
  image and then the load of the incoming one. The load measured 0.81 s
  (`releases/R0463_SD_Storage_Path/docs/gate4_board/board_session.md:31`).
  The write-through writes changed sectors straight to their LBAs, one device
  write per contiguous run (R0482, `R0482_Write_Through_Cost.md:11-16`), and
  `ks_field` already runs it last on every field (`main.c:2482`), so at a swap
  it finds only the field's last commit and any failed-span retries. No figure
  for that remainder is recorded; the whole-image write-back's 0.53 s
  (`R0466_SD_Write_Speed.md:119`, 15 coalesced runs) is kept as a conservative
  ceiling. That gives 1.34 s: 3,087 packets at a saturated link. **Events are
  not packets**: a keyboard DETACH adds up to 128 BREAKs (every key the bridge
  holds, `am_input_bridge.c:119-125`) and a SEQ gap up to 130 (fact 7), so
  events ≤ packets + 128 per DETACH + 130 per gap. With one DETACH and one
  gap's burst, 3,345 events, inside 4,096. The declared bound is 5 s **per
  operation** (R0466's write-back, R0463's load), and the swap's one stop
  carries two. About 1.78 s of saturated packets fills the queue (4,096 ÷
  2,304, the packet-only figure); runs of MAKEs followed by DETACHes fill it
  sooner. So a refusal is possible inside one stop, and it must recover.
- **Why a refusal, not a status error.** The link has no flow control
  (fact 7): the Pi cannot pause the RP2040, so an event that finds the queue
  full can only be lost or stop the machine. Gate 0's question 7 asked for
  "overflow as a status, never a drop"; for a host-facing input stream, a
  recovered drop is the faithful answer, the one the wire's own SEQ-gap rule
  already gives (contract §4).
- **The port keeps what the models received.** It holds two 128-bit sets
  over the raw key codes: `down`, the keys whose MAKE it accepted and whose
  BREAK it has not; and `refused_make`, the keys whose MAKE it refused. A
  BREAK for a key in `refused_make` is dropped and clears the bit (a missed
  MAKE "simply never registers", contract §4). An accepted MAKE clears the
  key's `refused_make` bit. A keyboard STATUS ATTACHED also clears
  `refused_make` (a fresh keyboard holds nothing; the bridge clears its held
  set then, `am_input_bridge.c:127-130`). The sets are updated at push,
  whether the event is accepted or refused. A refused keyboard STATUS is
  simply lost: the model ignores STATUS (`am_kbd_model.c:371-379`).
  Every other BREAK is pushed, so without refusals the events the models
  receive are today's, BREAKs for keys the guest does not have down included
  (after a RESET or a type-ahead drop, as today).
- **A refusal closes the queue until the next boundary recovers.** On the
  first refused event the port counts it (`port->refused`) and enters
  recovery: every later push is refused and counted the same way, MAKEs
  recorded in `refused_make`, until a boundary has run. A refused RESET is
  remembered (`reset_pending`); refused motion is lost, as a lost DX on the
  wire is (R0471: no displacement is ever synthesised). A refused pointing
  DEV_STATUS is remembered per device, the last one kept (`dev_pending`). The
  decode keeps reading the UART throughout, so the bridge stays in step with the wire's
  SEQ and framing and the PL011 does not overrun.
- **The recovery runs at the boundary, after the queue drains.** At the end of
  `am_input_port_boundary`'s step 2, if recovery is pending, the port applies
  through the same model entry points, in this order: a BREAK for every key
  still in `down`, in ascending code order (and clears `down`); a button word
  of 0 and a switch word of 0 (`clear_pointing`'s pair); each remembered
  DEV_STATUS; then the RESET if `reset_pending`. Then it reopens the queue. A
  refusal raised meanwhile (a decode inside a wait hook during these calls)
  re-arms the recovery for the next boundary. The recovery's synthesized key
  events go to the observer too, so the disk-select gesture sees what the
  guest sees. These events release everything the port knows the models
  hold, refused BREAKs included. **One limit remains**: the keyboard model's
  own 10-deep type-ahead (ADR-0034, `am_kbd_model.c:384-394`) drops an event
  that arrives when it is full and queues $FA instead. Step 2 can fill it at
  the same boundary, so some of the recovery's BREAKs can be dropped there
  and their keys stay down in the guest until pressed again. That is the
  keyboard's own documented overflow, the same as today when the bridge's
  `release_all` posts up to 128 BREAKs at once, and it is registered
  (R-0068-TA). A key still physically held gets its MAKE
  again only if the RP2040 sends one; that is the wire's own behaviour after
  a gap. A refused RESET is not lost: it is applied at the recovering
  boundary and taken at the next field-closing boundary (D3).

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** The recovery's events are the later stages of `port_take`'s yield, in the order stated, through the one dispatch the queue's events use; "the end of step 2" is the call of `port_take` that finds the queue's `n` events yielded (A1.D2). "Then it reopens the queue", a clarification and not a change: the flag is cleared when `port_take` finds the queue exhausted, **before the first recovery event**, as `am_input_port.c` did and `am_input_port.h` says ("the flag cleared first"); the sentence after it ("A refusal raised meanwhile ... re-arms the recovery for the next boundary") already presupposes it.

- The board's status line prints `port->refused` beside the UART's overrun
  count. The queue is separate from the keyboard model's own 10-deep
  type-ahead, whose overflow the guest sees as $FA (ADR-0034), and leaves it
  unchanged.
- **The record of the publication** is the events in pop order, by kind and
  named field, the recovery's synthesized events included. Hashing it at the
  barrier is ADR-0063 D5's ("the host-facing halves' publications") and goes
  to R0521 with the models' state: R-SK10's row is amended to carry D5's
  publications as well as D2 (e)'s state.

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** The publication record's format is ADR-0069 D5's: each processed event by kind, named fields and the model's return value, an insert by `medium_id`, folded into `pub_digest`.

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** In the hash image, UART stalls and buffer waits lengthen the board's stops beyond the SD operations, so the queue's capacity premise (C-0068-Q) does not hold there; disclosed as R-0070-TX (ADR-0070 D4).

### D5 — The board: the boundary after every step that closes a line

`am_machine.h` gains a small watch, `am_line_watch_t` with
`am_line_watch_init(w, m)`, `am_line_watch_step(w, m)` (returns whether the
step just taken closed a line and whether `timing.frame` changed) and
`am_line_watch_rebase(w, m)`. It lives in the machine's header because it
encapsulates `bus.den_serial`, which the HAL must not read directly
(Manifest §14.2: "A layer must not bypass another layer to access hidden
implementation details"). It is host-testable and the guest loop uses it. After every
step:

- if it closed a line and the frame changed: `on_field(ctx)`, as today
  (`guest.c:850-854`). The frame advances only at the line wrap
  (`am_timing.c:179-181`), where the record closes at `hpos` 0
  (`am_bus.c:102-107`), so a frame change always closes a line;
- if it closed a line and the frame did not change: the new
  `on_boundary(ctx)` (the name `ks_line` is taken by a print helper,
  `main.c:1484`);
- then, after either callback, `am_line_watch_rebase`: a /KBRST reset inside
  `on_field` closes the open record as reset-only and changes the serial
  (`am_bus.c:1309-1327`), and without the rebase the next step would see a
  boundary that did not happen. The watch replaces the guest loop's
  `last_frame`: its frame baseline is the one R0475's guard rebased
  (`guest.c:886`). R0475's other two baselines, `mark_cck`/`mark_t` and
  `next_status`, and the governor's `gov_prime`, are unchanged.

The callbacks:

- `ks_boundary`: `am_input_port_boundary(port, m, 0, 0)`.
- `ks_field`: `gov_field_paced(ctx)` first and complete (ADR-0056 A3.5,
  unchanged), then `kbd_input_poll()` (decode only), then
  `am_input_port_boundary(port, m, 1, AM_KS_FIELD_US)`, which replaces today's
  tick, hook and /KBRST block; then the disk change and the write-through,
  unchanged and in today's order (R0479, R0480).

D5 applies to the Kickstart loop (`guest_run_kickstart`) only. The RAM-guest
runners (`guest.c:464-530, 584-640`) have no input and keep `last_frame`;
D1 gives them the merge anyway.

The board attaches **no line** in this release: D1's duties and the HAL-side
steps run at every boundary, with no barrier hash (D7). The drain cadence
(`DRAIN_EVERY`: the audio producer, `vs_poll`, the console's transmit ring),
the LED sampling after every step and the per-step `max_step_cck` are
unchanged. They touch no state the boundary owns, and their placement is for
*Independent Components*' audit (Roadmap v2.1 §9B).

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** The watch's FIELD flag keys on `am_bus_t.fields_closed`, not on `timing.frame`; its `frame` member becomes `fields` (ADR-0069 D6). In case (a) the board's whole per-field hook skips that field (C-0069-FLD).

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** In the hash image (`AMINDS_BOARD_HASH`), the disk-swap gesture is refused, `guest.c` attaches a line before the reset and calls `am_machine_line_barriers` after every callback, before the rebase (ADR-0070 D1, D2).

### D6 — The exporter: the barriers of each line deferred to the next loop top, its code otherwise unchanged

Under `RX_NEW_MACHINE` the exporter attaches its line **before** its reset:
the `am_line_attach` block (`refexport.c:274-281`) moves to between
`am_memory_load_rom` and `am_machine_reset` (`:266-267`). So the reset's
reset-only record is retained and hashed by the first barrier, as today
(ADR-0066 D1, D6). Attaching earlier adds nothing to the hashed write stream:
`am_memory_reset` writes no storage (`am_memory.c:910-918`), and no medium is
inserted until after the reset (`:268`), so the drive's reset has no track to
write. The early returns that now follow the attach (the reset failing,
`refexport.c:267`; the ADF read or insert failing, `:268`) detach the line
first, so a failed run does not hold the process-wide taps (R0518's
`test_line_loop_serial` T5 runs the exporter twice in one process). The loop
text stays exactly as today (`refexport.c:299-341`), with two changes:

1. `am_machine_line` at `refexport.c:313` becomes `am_machine_line_advance`;
2. `am_machine_line_barriers` runs at the top of the next iteration, after the
   events block (`refexport.c:301-306`) and before the next advance, guarded so
   it runs once per advance; and once more after the loop exits, for the last
   advance, unless the loop ended on an `ERROR` break or ran no advance
   (`fields == 0`). A failing barriers call takes the same `ERROR` path as a
   failing line call. It is reported after the F line of the field its
   advance closed, where today the failing line call is reported before it,
   so "every F line unchanged" is a statement about successful runs.

So each advance is followed by today's F block, field increment, tick and hook
(`refexport.c:317-339`), then by today's events block on the next pass, then by
that advance's barriers. The events block runs on the same state, at the same
step boundary, as today; the SKIPPED-late `continue` (`refexport.c:306`)
returns to the events block without a barriers call or an advance, as today;
the loop's exit condition is evaluated where it is today, so no event is
applied or skipped after the last field that is not applied or skipped today.
Every E line (field, vpos, cck, applied/REFUSED, disk paths) and every F line
is therefore unchanged, in today's order. Disk insert and eject stay script
events applied by `apply_event`, in script order among the keys. What changes
is that each barrier now hashes the image after the input steps (fact 4). The
exporter does not use `am_input_port`: its script is not a queue of live
events. The Reference build (`am_machine_step`) is unchanged.

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** The loop also takes /KBRST and sets the driver's hash terms, in the order events, SKIPPED-late, /KBRST, `model_hash`, barriers; "The Reference build (`am_machine_step`) is unchanged" no longer holds: the parser and the /KBRST step change both builds (ADR-0069 D9). The exporter still does not use `am_input_port`.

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

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** R-SK7's field-boundary clause is resolved by ADR-0069 D6; R-0068-BOARD moves to R0522.

### D8 — Structure checks, the sweep and the tests

- **A new check, `tests/check_input_boundary.sh`:** (1) in `src/hal`, the six
  model machine-entry functions and the /KBRST `am_machine_reset` (the call
  inside a block conditioned on `am_kbd_reset_asserted`) appear only in
  `am_input_port.c`, plus the named bring-up stage; (2) the bridge's sinks in
  `kbd_input.c` call only the port's push; (3) the guest loop calls `on_boundary`
  and `on_field` only after `am_line_watch_step` reports a closed line, and
  calls `am_line_watch_rebase` after them; (4) `am_input_port_boundary`'s
  order is tick, hook, events, recovery, reset; (5) the exporter's new-machine
  loop calls `am_machine_line_barriers` after its events block and before
  `am_machine_line_advance`, and once after the loop, and its `am_line_attach`
  precedes its `am_machine_reset`; (6) the port's `on_machine_reset`
  callback and the observer call no `am_machine_step`, `am_machine_line*` or
  model entry point. Mutation-tested.

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** Check (4) now reads: the boundary's order is tick, hook, the take loop (one `port_take` call, one dispatch), then /KBRST; `port_take`'s stage order is queue, the flag cleared, BREAKs ascending, BTN, SW, DEV_STATUS, RESET; `check_input_boundary.sh` (4) pins both (4a, 4b). D8's list gains a second structure check, `tests/check_component_observation.sh` (A1.D4).

- **The guards that pin today's order**, amended where their assertions live
  (ADR-0066 R-DN2's rule and CLAUDE.md; Manifest §36.2 for the frozen half):
  `check_input_integration.sh` (governor, poll, then the port's boundary),
  `check_pointing_integration.sh:95-117` (the hook after the tick, now inside
  the port; the sink pushes), `check_uart_overrun.sh` (the decode in
  `ks_drain`, `ks_field`, `hal_wait_cb`, unchanged), `check_kbd_reset.sh`
  (machine then model, now inside the port; its check of `gov_prime` after
  `am_machine_reset`, now the port's `on_machine_reset` callback; its check
  of `last_frame` in R0475's guard, now the watch's rebase), and
  `check_denise_process_structure.sh` check (14) (the merge's site: the step's
  boundary, and `am_machine_line_advance` on the deferred schedule), and
  `check_input_integration.sh` check (3) (the call site's text
  `ks_on_start, ks_field, ks_on_status`, which gains `ks_boundary`).

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** A1 uses this rule for `check_input_boundary.sh` (4) and `check_board_hash.sh` (5), the only two assertions that fail on the split port (Gate 0, S2.3: the other checks of both scripts, and `check_kbd_reset.sh`, `check_pointing_integration.sh`, `check_input_integration.sh` and `check_uart_overrun.sh`, pass unedited).

- **Other sweep items:** the contract comments in `am_machine.h` for the step,
  the line call and `am_line_t`; `kbd_input.c`'s citation of
  Exec-Architecture v1.4 §10, replaced where the code changes (that document
  is not a design input, Francesco 2026-09-29); the board's `sizeof
  (am_machine_t)` assertion and disk-block offsets, predicted then measured
  (ADR-0054 D5).
- **R0520's tests** (`releases/R0520_HAL_Models_Barrier/tests/host/`):
  **T1** sprites colliding on every line: a step-only driver and the line loop
  give the same `CLXDAT` after every boundary (R-DN9's regression);
  **T2** a step-only run over 20,000 lines returns `AM_OK` and the FIFO stays
  empty; with a line attached, a FIFO forced full fails the step with
  `AM_ERROR_CAPACITY` at the refused push's clock, and Denise and Paula have
  still processed the record; an unattached line is refused by all three line
  calls; **T3** the port's order: a
  key queued before a field-closing boundary reaches CIA-A after the tick and
  the hook, and a RESET queued there takes the machine reset at that boundary,
  machine before model; **T4** /KBRST on two machines driven identically
  through the port, one after the other, each with its line attached:
  identical barrier hashes; **T5** the queue's refusal: with a key held, its
  BREAK refused; with another key, its MAKE refused and its later BREAK; a
  RESET refused; then a boundary: the models receive a BREAK for the held key
  and none for the refused-MAKE key, the button and switch words 0, and the
  RESET; the queue reopens; with more than 10 key events at one boundary,
  the type-ahead's $FA behaviour is today's and the residual case is shown;
  a refused MAKE, a STATUS ATTACHED, then the same key's MAKE and BREAK
  accepted: the BREAK reaches the model; **T6** a second
  `am_line_attach` while a line holds the taps is refused;
  **T7** the line watch: boundaries detected exactly at serial changes, and a
  reset inside the field callback followed by `am_line_watch_rebase` gives no
  spurious boundary; **T8** the new-machine exporter against the Reference
  exporter on one script with an event at 0:0, an event at a field's line 0,
  a SKIPPED-late event, a disk insert, a type-ahead overflow, an event due at
  `(fields, 0)` and a late event still pending at the end: identical E and F
  lines and E-line counts; **T9** direct steps between line calls with a line attached:
  the mask OR-accumulates and a reset clears it; **T10** a reset before
  `am_line_attach` leaves no record for the first barrier, and a reset after
  it is hashed by the first barrier (D1, D6); a detach between the two
  phases followed by a re-attach: the FIFO is emptied and the new barriers
  hash only new records; **T11** the recovery's remaining cases: a push from
  a port callback during the recovery re-arms it; a refused DEV_STATUS is
  applied at the recovery; a refused RESET recovered at a field-closing
  boundary is taken at that boundary; **T12** a k-line step across the wrap
  gives exactly one `on_field` through the watch; **T13** the port's failure
  path: a failing machine reset skips `on_machine_reset`, still resets the
  model, and returns the status; D8 check (7): the Kickstart loop returns on
  `guest_request_halt()`.
- **Gate 4:** the three titles at ε = 0 against golden; the barriers identical
  across two runs; **each title's AMBAR1 stream byte-identical to R0519's**
  (the golden runs have no script events, so D1 and D2 must leave every
  barrier hash as it was: this is the test of D1's equivalence for the line
  loop). The keyboard tick and the pointing hook run every field in the golden
  runs too, and moving them before the barriers leaves the hashes unchanged
  only because `line_barrier` hashes no CIA, `JOYxDAT`, pin or model state
  (`am_machine.c:938-941`) and CIA-A's interrupt line reaches `INTREQ` only at
  the next chipset tick (`am_chipset.c:7953-7957`); when R0521 extends the
  hash, this identity is no longer expected; **an `r0520` bench image** is
  built at Gate 4, so that one sitting can read `ratio` against
  `r0519-bench` (R-DN6); R0518's and R0519's frozen suites unchanged; `verify`; the
  cost measured solo against R0519.
- **Gate 3 runs escalated** (`gate-new-mechanism-implementation`): D1 changes
  `am_machine_step`'s contract.

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** Check (6) also covers the record sink (ADR-0070 D3).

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
- **The bridge's own `release_all` as the recovery.** Rejected: the bridge
  clears a key's held bit before it emits the BREAK (fact 7), so a refused
  BREAK would never be re-emitted, and a refused MAKE would get a BREAK the
  guest never had a MAKE for (attempt 2, B1). The recovery is computed from
  what the port accepted.
- **Stopping the UART read during a refusal** (letting the PL011 overrun).
  Rejected: the bridge would lose its framing and SEQ, and the recovery would
  then depend on a wire gap that may not come.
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
- **Cost.** One serial comparison and two counter stores per step. Per closed line on the host
  schedule: the merge, which moved here from `am_machine_line` and now also
  runs on the board (with no line attached, no FIFO push or pop). On the board,
  one port call per line. Measured at Gate 4 on the host against R0519. The
  board's figure is Francesco's to take, and it matters while R-DN6 has fired
  without attribution.
- `am_machine_t` grows by the attach flag, the accumulated mask and the
  per-step close counters, and the board's size assertion is revised at
  Gate 3. The port's queue (4,096 events) is the driver's, in the board's
  `.bss`.
- **A refused event is lost, and recovered**: after a refusal, every key and
  button the port knows the Amiga holds is released at the next boundary,
  except BREAKs the keyboard's own full type-ahead drops (R-0068-TA), and keys
  held through it need a new press. It needs saturated input inside one
  stop (about 1.78 s of saturated packets, the packet-only figure).

## Amends

- **ADR-0066 D4** ("**A boundary that closes serials S..S+k−1 waits, before
  its first barrier** … **until Denise has ended the replay of every serial ≤
  S+k−2** … then its **first barrier merges exactly the unmerged lines with
  serial ≤ S+k−2**"): on the host schedule the wait, the merge and the row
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
  boundary by `am_input_port_boundary`, between steps (R-DN8). And ("Records
  are bus-owned from init, so an exporter's reset before the line loop
  attaches closes an empty reset-only record"): the record is closed, but
  retained only while a line is attached; the exporter attaches before its
  reset (D6).
- **ADR-0066 D6** (a reset-only record "is hashed at the first barrier whose
  serial is greater than its own"): when it was closed while a line was
  attached.
- **ADR-0044 D2's inline annotation by ADR-0066** ("at every barrier",
  `0044:100`): at every boundary.
- **R0518 `specs/denise_process.md` §4** ("the first barrier merges … its
  hash carries the post-filter mask it ORed"): on the host schedule the merge
  runs at the step, and the first barrier hashes the accumulated mask.
- **R0518 `specs/denise_process.md` §2** (the delivery, the wait and the merge
  inside `am_machine_line`) **and §8** ("§4's merge is a single path in
  `am_machine_line` … a full FIFO is `AM_ERROR_CAPACITY`"): on the host
  schedule, at the end of the step that closes the line; on the deferred
  schedule, in `am_machine_line_advance`; the FIFO is retained only with a line
  attached.
- **R0519 `specs/paula_output.md`** (the deferred schedule's processing at
  `am_machine_line`'s boundary): at `am_machine_line_advance`'s boundary.
- **ADR-0067 D4** (the reset-only digest list "persists across
  `am_machine_line` calls until the first barrier whose serial is greater"):
  it persists while the line stays attached; `am_line_attach` empties it, and
  without a line no digest is kept. **R0519 `specs/paula_output.md`**, its
  persistent-list clause (`:46-55`), likewise.
- **ADR-0067 D3**, clause on the deferred schedule ("Paula processes at
  `am_machine_line`'s boundary"): at `am_machine_line_advance`'s boundary.
  Unchanged in content.
- **ADR-0063 D1, opening paragraph** (a k-line step's barriers at one
  boundary, "the merges and hashes applied in line order"): the HAL-side steps
  of a k-line boundary run once, before its first barrier.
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
- **R0517 `specs/line_loop.md` §2**, its events clause (events applied by the
  exporter before `am_machine_line`): for the new machine they are applied
  between an advance and its barriers. (Its merge clause was already
  superseded by R0518's specification.) **§5** ("drives the machine by
  `am_machine_line`"): the exporter drives it by the two phases (D6).

## Decisions (ratified 2026-10-03)

1. **Ratify D1–D8 with the amendments above.** Three choices inside them
   are named here, each with its reason:
   - **(a) A host input event can be refused and recovered, not "never
     dropped"** (D4). Gate 0's question 7 asked for overflow as a status.
     But the link has no flow control: the Pi cannot pause the RP2040, so a
     full queue can only lose the event or stop the machine. The recovery
     releases every key and button the port knows the Amiga holds, as the
     wire's own rule does after a lost packet. It needs saturated input
     inside one SD stop: about 1.78 s of saturated packets (the packet-only
     figure; DETACH bursts shorten it).
   - **(b) The board halts when the /KBRST machine reset fails** (D3).
     Today the status is ignored and the run continues on a machine whose
     reset did not complete. A halt with its own line is the honest outcome.
     It has never been observed to fail.
   - **(c) The measurement images keep their one-time disk insert from the
     drain** (D7, C-0068-RPO), a departure from ADR-0063 D1 (5)'s
     disk change at the barrier. It is an instrument's setup, made once in
     the first 32 steps of a measurement run, not a live event.
2. **Confirm R0520's scope as amended at Gate 0**: the boundary in the step
   for every driver on the host schedule (D1), which corrects R0518's defect
   R-DN9 for the harnesses and tools as well as for the board. It changes
   `am_machine_step`'s contract, so it is in R0520's own scope (its release
   document's item 1), not a minor correction under §28.3.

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
- **R-0068-FIFO** the closed-record FIFO's 4,095 entries with a line attached,
  against a step's line ends, which no bound in the record caps. Owner: the
  Scanline Skeleton milestone. Trigger: a title or harness that reaches it
  (`AM_ERROR_CAPACITY`).
- **R-SK7**: this ADR's share is the field-closing test's difference between
  the drivers (D7), stated and passed to ADR-0069.
- **R-DN6**: R0520 adds work on the board (the merge per line, one port call
  per line); the board's cost is measured by Francesco's sitting, as before.
- **C-0068-RPO** the measurement images' one-time insert from the drain.
  Owner: *Independent Components*. Trigger: its Gate 0, or the next release
  that changes those images.
- **R-0068-TA** after a refusal, the recovery's BREAKs can be dropped by the
  keyboard model's full type-ahead, leaving keys down until pressed again
  (D4). Owner: the Scanline Skeleton milestone. Trigger: a sitting that
  reports a stuck key with a nonzero refusal count.
- **A-0068-AUDIT** the board's reads of live machine state outside the
  boundary (the LED after every step, the status line, the drain's audio and
  display work) and the disk-image I/O inline at the field boundary (D5, D7).
  Owner: *Independent Components*. Trigger: its Gate 0 (the A-0067-AUDIT
  precedent).
- **C-0068-Q** the queue's capacity (4,096) and the refusal-and-recovery
  rule.
  Owner: the Scanline Skeleton milestone. Trigger: a sitting that reports a
  nonzero refusal count.

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** In the hash image the premise of SD operations as the only long stops does not hold (ADR-0070 D4, R-0070-TX).

## Amendment A1 (R0524) — the input port's two halves and their one hand-off

**Status: RATIFIED by Francesco 2026-10-04 ("Ratifico Aq e Adr-0068"; "Aq" is A1; revision 2).** Drafted by R0524 (`releases/R0524_Input_Host_Halves/`); the Gate 0 record is `releases/R0524_Input_Host_Halves/docs/gate0_research.md` (cited **S1–S9**), its one disclosed scratch experiment is in `releases/R0524_Input_Host_Halves/docs/gate0_scratch/` (**X1–X4**), and the specification is `releases/R0524_Input_Host_Halves/specs/input_halves.md`. The Gate 2 history is in `releases/R0524_Input_Host_Halves/docs/adr_history.md`, not here. Manifest §6.3: it changes the wording of ratified D3, D4 and D8 and adds a check.

Implements Manifest v2.1 §17.3: the HAL-side models' host-facing halves "gather events for the next barrier" and publish "the events they gathered"; their machine-facing steps run at the barrier (§17.3, lines 1971 and 1976 of the Manifest). Roadmap v2.1 §9B asks of each *Independent Components* release that the component "observes nothing outside rule (a)-(d)" as "a structural check, not a test".

### A1 — Context

ADR-0068 D3 and D4 built the keyboard and pointing devices' publication: the bridge's three sinks push events to the port's queue, and `am_input_port_boundary` pops them and calls the models at the barrier. They left both halves in one object and the pop loop and the recovery inside the boundary's body.

1. **Five words have two writing groups.** `am_input_port_t` has 18 members (`include/aminds/am_input_port.h:86-100`). `count` is incremented by `port_enqueue` (`src/hal/am_input_port.c:52`) and decremented by the boundary (`:236`); `recovering` is set by `port_refuse` (`:45`) and cleared by the boundary (`:257`); `down` is set and cleared by the push (`:73`, `:88`) and cleared by the boundary (`:261`); `reset_pending` is set by the push (`:121`) and cleared by the boundary (`:277`); `dev_pending` is set by the push (`:142`) and cleared by the boundary (`:272`). The boundary reads seven host-owned members: `count` (`:232`), `q` (`:234`), `head` (`:235`), `recovering` (`:256`), `down` (`:259`), `dev_pending` (`:270`), `reset_pending` (`:276`). A prototype of the ownership rule over HEAD's file reports exactly these seven (function, member) pairs, all in `am_input_port_boundary`, and none over the file with the hand-off of D2 below (Gate 0, X3; re-run at Gate 1 on both files: FAIL with 7 pairs, PASS with 0).
2. **The host half reads no machine data and never did.** The functions of `am_input_port.c` other than the boundary name no `am_machine|chipset|bus|cia|drive|memory|cpu|denise|paula|timing` identifier and no `g_machine` (comment-stripped sweep: 0 hits; the file's only two are `am_machine_t` and `am_machine_reset` at `:210` and `:286`, both in the boundary). The three sinks and `kbd_input_poll` in `src/hal/rpi4/kbd_input.c` hold 0; `src/hal/am_input_bridge.c` holds 0 in the whole file. The input part of register row A-0068-AUDIT therefore passes (see §Register).
3. **What is shared is the refusal bookkeeping.** The recovery's events are a function of host-owned words only (`down`, `dev_pending`, `reset_pending`); today the machine half merely holds the loop that walks them (`am_input_port.c:256-280`).
4. **No structural check forbids a read of another process's data** (R0523 F16, register R-IC-OBS): the existing checks cover the assign side (`tests/check_denise_process_structure.sh` check (18), `:290-315`) and reach (`tests/check_bus_discipline.sh:106`, `:145`).

The question A1 settles is how to make the two halves separable data with one named hand-off, **without changing what any model receives, when, or in what order**.

### A1 — Decision

**A1.D1 — The owner partition of `am_input_port_t`.** Every member has exactly one owner, written as a tag in the header's member comment.

| owner | members | written by (after A1) |
|---|---|---|
| **host** (the half that gathers and publishes) | `q`, `tail`, `head`, `count`, `refused`, `recovering`, `down`, `refused_make`, `reset_pending`, `dev_pending` | the host group only (D3): the three `am_input_port_push_*` and their helpers, and `port_take`; plus `am_input_port_init`'s one `memset` at wiring (`am_input_port.c:29`) |
| **machine** (the half whose steps run at the barrier) | `kbd`, `ptr`, `observer`, `observer_ctx`, `on_machine_reset`, `reset_ctx`, `record`, `record_ctx` | **wiring only**, before the run: `am_input_port_init` (`:30-31`), `kbd_input_init` (`kbd_input.c:98-104`, writes `observer` at `:101`), `kbd_input_bind_pointing` (`:118-121`, writes `ptr`), `kbd_input_bind_record` (`:159-163`, writes `record`, `record_ctx`), and `main.c:1969-1970` (`on_machine_reset`, `reset_ctx`) |

Afterwards **no word has two writing groups**: the five multi-writer words of Context 1 are written only in host-group functions (`count` by push `++` and take `--`; `recovering`, `down`, `reset_pending`, `dev_pending` by push (set) and `port_take` (clear)), and the machine-owned members are written only at wiring. `head` moves from the boundary to `port_take`. Outside the translation unit, `src/` and `tools/` read exactly one host-owned member, `refused`, from the board's status line (`main.c:2091`: a diagnostic read of the host half's own counter, classified by R0528, not by this release); the test suites read `count`, `refused`, `recovering`, `reset_pending` and `dev_pending` of the port and are outside the check's rows. That no `src/hal` or `tools/` code outside `am_input_port.c` writes a host-owned member is **enforced** by the check's rule R8 (A1.D4): every use of `kbd_input_port()` there is one of four listed sites — the wiring `main.c:1969-1970` (two machine-owned members) and the two boundary calls `main.c:2528`, `:2575` — or the one named exception, the status line's read of `refused` (`main.c:2091`, rule R5, owner R0528). `g_port` is file-static to `kbd_input.c` (`:50`), where R4d covers it; the sweep behind the listed set (every use of `kbd_input_port()` in `src/`, `tools/` and `include/`, every use of `g_port` outside `kbd_input.c`: none) shows exactly those five uses and no other.

**A1.D2 — One hand-off, `port_take`, pulled by the boundary.** A `static` function of the host half, in the same translation unit:

`static bool port_take(am_input_port_t *port, port_cursor_t *cur, am_input_ev_t *out)`

It returns true with `*out` filled with the next event of the host half's publication, or false when the publication is exhausted. The cursor (`port_cursor_t`: the count fixed at the first pull, the stage, the BREAK scan's code and the device index) belongs to the machine half: it lives on the boundary's stack, zeroed at the boundary's entry; the host half keeps nothing between calls. The order of what is yielded is exactly D3's and D4's:

1. **The queue.** At the first call the number `n` of queued events (`count`) is fixed. Then, `n` times: the element at `head` is copied to `*out`, `head` is advanced and `count` decremented, and true is returned — each element is taken and the head advanced **before the call returns**, i.e. before the caller dispatches it (D3: "takes an element and advances the head before it calls out"). The first call is made after step 1 of D3 (the tick and the hook) and before any dispatch.
2. **The end of the queue.** On the call after the `n`-th event: if `recovering` is clear the publication is exhausted (false). Otherwise `recovering` is cleared **here, before the first recovery event is returned** (so a push from a callback during the recovery finds the queue reopened, and one during the queue's events finds it as closed as it was, as today: `am_input_port.c:256-257`).
3. **The recovery, in D4's order**, each remembered item cleared before its event is returned (`:253-255`, `:261`, `:272`, `:277`): a BREAK for every `down` bit in ascending code order 0..127 (the bit cleared first); a pointing BTN of 0; a pointing SW of 0; each remembered DEV_STATUS, device 0 then device 1 (`dev_pending[d]` cleared, its argument `dev_pending[d] - 1`); then RESET if `reset_pending` (cleared).
4. **Exhausted:** false, and every later call false, changing nothing.

The boundary becomes: step 1 (tick, hook), `while (port_take) dispatch`, step 4 (/KBRST), in that order, with the dispatch the **one** path the queue's events and the recovery's events both take: a KEY event through `port_key`, a RESET through `port_reset`, a POINTING event through `port_pointing` — the same three functions as today (`:240`, `:243`, `:246`; the recovery at `:264`, `:267-268`, `:273`, `:278`). So the observer (`port_key`, `:178-180`) and the record sink (`port_record`, `:155-166`) see one path, called in the same sequence.

**A1.D3 — The reach of each half.**

- The **host group** — `am_input_port_push_key`, `_push_reset`, `_push_pointing`, `port_closed`, `port_refuse`, `port_enqueue`, `bit_get`, `bit_set`, `bit_clr`, `port_take` — reads and writes only host-owned members of the port and its own arguments; names no machine identifier; names no machine-owned member; calls no model entry point, no callback and no function of the machine group. (The header already says the pushes never call a model: `am_input_port.h:107-108`.)
- The **machine group** — `am_input_port_boundary`, `port_key`, `port_reset`, `port_pointing`, `port_record` — names no host-owned member and calls no host-group function **except `port_take`**. It touches the machine at the barrier as D3 allows (the tick, the hook, the model entry points, /KBRST); its reach stays D3's Reach and `tests/check_input_boundary.sh` checks (1) and (6).
- **Wiring** — `am_input_port_init`, `kbd_input_init`, `kbd_input_bind_pointing`, `kbd_input_bind_record`, the accessors, `main.c:1969-1970` — is single-threaded set-up before the run, exempt by name.
- The same split holds in the driver file `kbd_input.c`: the host functions are the three sinks and `kbd_input_poll`; the machine functions are `observe_key` and `record_sink`; neither names a member of `g_port`; the sinks call only the port's push (`check_input_boundary.sh` check (2) already pins this).

**A1.D4 — The new check, `tests/check_component_observation.sh`** (register R-IC-OBS), added to D8's checks: one *row* per component, eight rules — **R1** reach (the group names no identifier of another process), **R2** receivers (every `X->`/`X.` receiver is the group's own struct pointer or a by-value local), **R3** file-scope state (the non-`const` file-scope objects of the row's translation unit are exactly the row's list), **R4** owner (every member of the port has exactly one tag; each function is in a group; no group names the other's members; the machine group's only call into the host group is `port_take`), **R5** named, self-expiring exceptions (a known open violation is listed with its register row and owner; the check fails if a listed exception no longer matches, so it cannot outlive its repair or hide a new one), **R6** bare globals (a row's translation unit names no non-`const` object declared `extern` in a header of the tree, nor a macro that expands to one, and declares none itself), **R7** function-local state (every `static` inside a function body is a `const` object that is not a pointer), **R8** port access (every use of `kbd_input_port()` in `src/hal` and `tools/` belongs to a listed set). Rows now: the board's keyboard and pointing host half and machine half (`am_input_port.c`, `am_input_bridge.c`, `kbd_input.c`), the board's access to the port (`main.c` and the rest of `src/hal` and `tools/`, R8), the exporter's host half (`rx_parse_event`), and — as prior art, run now so the instrument is exercised on three components — Denise (`am_denise.c`) and Paula's output (`am_paula.c`). **Three named exceptions**: Denise's F4, the lazy lookup table `g_clx_hits_lut`/`g_clx_hits_ready` (`am_denise.c:756-757`; owner R0526); Denise's profile instrument, the global counter `am_engine_prof_quiet_clocks` (`am_denise.c:2126`, declared `am_engine_profile.h:138`) and the eight uses of the macros `AM_ENGINE_PROF_BEGIN`/`AM_ENGINE_PROF_END` that expand to the profile accumulators (`am_engine_profile.h:154-167`; Manifest §16.3 lists "global mutable state" under No Hidden Coupling; owner R0526); and the board's status-line read of `refused` (`main.c:2091`; owner R0528). Each later release in the milestone adds or tightens its row. The check is **L1** in R0523's sense (a unit's functions read only their arguments, their own struct and `const` tables; no bare global, no function-local mutable state), **within the limits stated plainly as unenforced in spec §6 and registered as R-IC-OBS-X**: state reached through a call into another unit (R1 sees only identifiers of the listed prefixes, R6 only objects named in headers), the record's consumers writing (R0523 F3) and the bus reading consumers back (F5), and the other items of that list; L2 (what the driver's schedule hands a component) stays with each component's ADR. The rules, rows and mutation tests are fixed in `specs/input_halves.md`.

### A1 — What does not change

- **The events the models receive, their order and their boundaries.** The same events reach the same model entry points at the same boundaries, in D3's order (tick, hook, queue, recovery, /KBRST); `/KBRST` stays field-granular and its step is unchanged (`am_input_port.c:282-293`).
- **The observer and record-sink call sequence** — the observer after the model (R0479), the record sink after each of the three entry-point calls, with the same result codes — and their ADR-0070 D3 prohibitions (no `am_machine_step`, `am_machine_line*`, model entry point; the sink alone no push).
- **The refusal rule** (a push refused while `recovering` or full, counted in `refused`; MAKEs in `refused_make`; refused RESET and DEV_STATUS remembered), **the capacity** (4,096, `am_input_port.h:84`) and **the keyboard model's own 10-deep type-ahead** (R-0068-TA's limit).
- **The publication record** (ADR-0069 D5, ADR-0070 D3): the same events, kinds, fields and results.
- **The public interface**: the five public functions and the struct's member names, types and order; no new public symbol, no new translation unit, no CMake change to `am_input_port.c`'s targets (`src/hal/rpi4/CMakeLists.txt:511`; `CMakeLists.txt:2204`, `:2247`, `:2259`). Only the header's comments change.
- **The exporter** (`tools/refexport/`): it never used the port (ADR-0068 D6) and is not edited.

Evidence, not argument: Gate 0 ran HEAD's port against the same port with `port_take` (`docs/gate0_scratch/am_input_port_take.patch`, harness `diff_port.c`) on random pushes and boundaries with pushes re-entering from the callbacks, comparing the queue, every bookkeeping word, both models, the folded stream of record-sink, observer and /KBRST-callback calls and the returned status after every operation: **0 divergences in about 3 million boundaries** (S2.2); two seeded "snapshot at the barrier" variants diverged in 300 of 400 seeds, so the harness sees the one corner where pull semantics differ from a snapshot (a callback that pushes). The test the release carries is the differential `test_input_halves` T1 (spec §7), run at Gate 4 against a verbatim copy of HEAD's file; the unedited `test_input_port` already pins the callback-push case: T11 (a) (`releases/R0520_HAL_Models_Barrier/tests/host/test_input_port.c:280-291`) has the observer push 4,097 events during the recovery and requires the queue to take 4,096, refuse one and re-arm the recovery.

### A1 — Amends

Each sentence is quoted as it stands (line breaks of the source collapsed to spaces) and annotated inline, in the ratification commit, in the project's form, `> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** …`.

**ADR-0068 D3** (`docs/adr/0068-hal-models-at-the-barrier.md:222-226`):

1. *"“Every queued event” means the events in the queue when the boundary starts: the function takes the queue's tail at entry and pops up to it. The pop loop takes an element and advances the head before it calls out, so a push from a decode inside a wait hook during a callback cannot corrupt the queue; such a push waits for the next boundary."* — Annotation: the queue's length is fixed at the first call of `port_take` (made after step 1, before any dispatch); `port_take` takes an element and advances the head before it returns it, so the same holds; the boundary's loop dispatches what `port_take` yields.
2. *"**Reach.** On the board, the keyboard and pointing models' machine-entry functions (`am_kbd_post_event`, `am_kbd_post_reset`, `am_kbd_model_tick`, `am_kbd_model_reset`, `am_pointing_post`, `am_pointing_model_field`) and the /KBRST `am_machine_reset` (the call conditioned on `am_kbd_reset_asserted`) are called from `am_input_port.c` and nowhere else."* (`:228-232`) — Annotation: unchanged in content; within `am_input_port.c` they are called from the machine group only (A1.D3), and the host group calls none.
3. The inline annotation by ADR-0070 at D3 (`:262`): *"…called for each call of `am_kbd_post_event`, `am_kbd_post_reset` and `am_pointing_post` at the pop loop and in the recovery, with the result…"* — read: for each call the machine half makes to dispatch an event `port_take` yielded, the queue's events and the recovery's alike.

**ADR-0068 D4** (`:266-272`, `:326-331`):

4. *"Only `am_input_port_boundary` pops."* (`:269-270`; the same words are in `am_input_port.h:10-11`) — Annotation: the queue is popped only inside `port_take`, a function of the host half that the boundary pulls (A1.D2); no other function reads `head`, `q` or `count` to remove an event.
5. *"At the end of `am_input_port_boundary`'s step 2, if recovery is pending, the port applies through the same model entry points, in this order: a BREAK for every key still in `down`, in ascending code order (and clears `down`); a button word of 0 and a switch word of 0 (`clear_pointing`'s pair); each remembered DEV_STATUS; then the RESET if `reset_pending`."* — Annotation: the recovery's events are the later stages of `port_take`'s yield, in this order, through the one dispatch the queue's events use; "the end of step 2" is the call of `port_take` that finds the queue's `n` events yielded.
6. *"Then it reopens the queue."* (`:331`) — Annotation, a clarification, not a change: the flag is cleared when `port_take` finds the queue exhausted, **before the first recovery event**, as `am_input_port.c:256-257` does today and `am_input_port.h:22-23` says ("the flag cleared first"); the sentence after it ("A refusal raised meanwhile … re-arms the recovery for the next boundary") already presupposes it.

**ADR-0068 D8** (`:495-496`, `:502`):

7. *"(4) `am_input_port_boundary`'s order is tick, hook, events, recovery, reset;"* — Annotation: the boundary's order is tick, hook, the take loop, reset; `port_take`'s stage order is queue, the flag cleared, BREAKs ascending, BTN, SW, DEV_STATUS, RESET. `check_input_boundary.sh` (4) pins both.
8. *"**The guards that pin today's order**, amended where their assertions live"* (`:502`, the bullet's opening) — A1 uses this rule for `check_input_boundary.sh` (4) and for `check_board_hash.sh` (5), the only two assertions that fail on the split port (Gate 0, S2.3: the other checks of both scripts, and `check_kbd_reset.sh`, `check_pointing_integration.sh`, `check_input_integration.sh`, `check_uart_overrun.sh`, pass unedited).
9. D8's list gains the second structure check, `tests/check_component_observation.sh` (A1.D4).

**ADR-0070 D3 and D9** (consequential, annotated in ADR-0070): D3's *"— at the pop loop and in the recovery, in pop and recovery order —"* (`0070-board-hash-against-host-run.md:78-79`) and D9's *"the sink called at exactly the three entry points, at the pop loop and the recovery, and nowhere for the tick, the hook or the resets;"* (`:162-164`) are read as: from the one dispatch the boundary applies to the events `port_take` yields; `check_board_hash.sh` (5) is amended accordingly (spec §5).

**Header comment**, `include/aminds/am_input_port.h:10-11` and `:16-25`, and the member comments `:86-100`: changed to say the above (spec §4).

### A1 — Alternatives considered

- **T0 — annotate the members and whitelist the boundary's seven accesses in the check.** Rejected: a whitelist of the very accesses R0523's F13 names makes the check pass without separating anything.
- **T2 — several pull functions** (`pending`, `pop`, `recovery_begin`, `next_down`, …). Rejected: six hand-offs, not one, and more text for checks to pin.
- **A public hand-off.** Rejected: a public symbol and a header change for no consumer. (The Gate 0 experiment's public form was also divergence-free; the static form is the smaller change.)
- **A snapshot of the publication at the boundary** (the queue and the bookkeeping copied or cleared at its start). Rejected: it differs from D3/D4's pull semantics exactly when a callback pushes — the queue reopened at the start instead of when the queue is exhausted, or `down` cleared at the start instead of per BREAK. Gate 0 measured the difference (300 of 400 seeds), and T11 (a) is that case.
- **P — physical sub-structs** (`port->host.*`, `port->mach.*`) **and a translation-unit split.** Rejected for this release: every test site reading `count`, `refused`, `recovering`, … changes, and a second translation unit touches four CMake targets and adds a public symbol, for no behavioural gain; both belong to *Components on Cores*, where a core boundary needs them (register R-IC-PORTCORE).
- **A new ADR.** Not owed: no new observation, no new timing, no change to the refusal rule or the capacity. It would be owed if any of them moved, or if a physical split were chosen for an effect on timing.

### A1 — Consequences

- **Two guard assertions are amended where they live**: `tests/check_input_boundary.sh` (4) and `tests/check_board_hash.sh` (5) (spec §5). Nothing else in the tree pins the boundary's text (Gate 0, S2.3).
- **One new check**, `tests/check_component_observation.sh`, nine rows and eight rules, mutation-tested (59 mutants of the check and 17 of the two amended assertions), added to `verify`; its mutation runner lives in this release's `tests/host/`.
- **ADR-0068 is annotated inline** at the sentences of §Amends; ADR-0070 D3 and D9 likewise.
- **The board image changes** (`am_input_port.c` is in every board image, `src/hal/rpi4/CMakeLists.txt:511`): the boot check 40/0 on `r0524-bench` and `r0524-hash` is owed. The barrier hash, the `[BI]` stream and the `[BH]` folds are unchanged for any capture, because the models receive the same events at the same boundaries; the board comparison of ADR-0070 is carried to R0525's sitting, which owes one anyway, unless Francesco asks for it earlier (register R-0524-BOARD).
- **Cost** ≈ 0: Gate 0 measured one more call and an 8-byte cursor zeroing per boundary at +0.95 ns on the host (S7, X4), about 0.0015 % of the board's real time; re-measured at Gate 4.
- **The Oracle cannot see this release** (the acceptance set carries no input events and the exporter does not use the port); the evidence is the differential test and the five unedited suites, spec §7.

### A1 — Register

- **R-IC-OBS** — closes at R0524's freeze (its trigger, Gate 3: the check exists, mutation-tested, on the real tree). It closes F16 **for L1 within the stated limits only**; what stays uncovered is registered as R-IC-OBS-X below, not closed.
- **R-IC-OBS-X** (new) — what the check does not enforce: (a) state reached through a call into another unit (an accessor or function returning or reading global state: R1 matches identifiers by prefix, R6 objects by name); (b) the consumer writing into the record (R0523 F3, Denise); (c) the bus reading its consumers' state back (F5; A-0067-BACKEDGE); (d) L2; (e) R3 accepts a file-scope `static const T *p` as `const`; (f) R4d does not see a libc call on the whole port (`memset(port, …)`); (g) the exporter's script loader, inline in `rx_run`; (h) the board's reads at the LED, the drain and the status line other than `refused` (A-0068-AUDIT). Owner: *Independent Components*. Trigger: each later release's Gate 0 (R0525 to R0528) re-reads the list for its own component and either adds the rule or restates the item; the milestone's closure restates what remains. (b) is R0526's and (c) R0526's (Denise's) and R0527's (Paula's), by R0523's findings table (F3, F5).
- **R-0524-BOARD** (new) — the first board run of the split port, and ADR-0070's comparison for it (`tools/board_compare.sh`, expecting `PASS over n fields`), is deferred to R0525's sitting (R0524 freezes on host evidence and 40/0 on both images). Owner: R0525 (its Gate 4 sitting); Francesco may call a separate sitting earlier. Trigger: that sitting. If it is **not held** — R0525 is abandoned or freezes without it — the row stays OPEN and is carried in every summary until Francesco holds a sitting or releases the row; it is never closed by lapse. If it **shows a divergence**, the split is trace-identical on the host but not on the board: R0524 is reopened by a **corrective release under Manifest §28.3**, which repairs the cause or, if the divergence is a changed observation, goes through a new ADR.
- **A-0068-AUDIT** — its **input part passes** (Context 2); the row stays OPEN. Owner: *Independent Components*. Its trigger in the state file, "its Gate 0" (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:92`), is consumed (the milestone's Gate 0 was R0523's); restated: **R0525's Gate 0** (disk-image I/O inline at the field boundary) and **R0528's Gate 0** (the LED, the status line, the drain). The status line's read of `refused` is E-REFUSED in the check until R0528 classifies it.
- **R-IC-PORTCORE** (new) — the port is one object on one core. Across cores, `count`, `recovering` and the recovery's words (`down`, `reset_pending`, `dev_pending`) need single-writer counters or epochs, and the status line's read of `refused` (`main.c:2091`) an atomic one; A1's split makes that change local to the host-group functions. **A core boundary also changes the pull semantics exactly at the corner A1 preserves**: a push made while the recovery runs finds the queue reopened mid-barrier (T11 (a)) and a `down` bit set during the recovery's BREAK scan is yielded in the same recovery (spec §2, T3 (e)); the Gate 0 variants V1 and V2 of T4 are what a snapshot at the barrier would do. *Components on Cores* therefore needs a **new ADR that changes an observation** (which push is seen at which boundary), not only counters or epochs. Owner: *Components on Cores*. Trigger: that milestone's Gate 0.
- **C-0068-Q**, **R-0068-TA**, **R-0070-TX** — stay OPEN, owner *Independent Components*, triggers unchanged. Gate 0 checked them as the milestone ordered: not fired (S3: `in_refused` 0 in the R0520 and R0522 sittings, 17,702 fields and 1,613 events in the latter). The refusal rule is not changed by A1; the board has never exercised a refusal (a disclosed limit), it is exercised on the host only.
- **R-IC-ORACLE** — its trigger is reached at R0524's Gate 4: the Oracle's blindness to input is recorded there with the stand-ins; the row stays with the milestone.
