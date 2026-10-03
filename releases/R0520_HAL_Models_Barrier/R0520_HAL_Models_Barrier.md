# R0520 — Scanline Skeleton, step 4: the board on the barrier, the HAL-side models' machine-facing steps at it

**Gate 0 opened 2026-10-03**, after R0519's freeze. Manifest v2.1 §17.2, §17.3
(the HAL-side models' host-facing halves are line-granular processes; their
machine-facing steps run at the barrier); ADR-0063 D1 (5), D2 (b)/(c), D5
(ratified); ADR-0034 D2 (the CIA model "is mutated solely at the event
boundary, with scanline-boundary visibility", `0034:130-133`); Roadmap v2.1
§9B *Scanline Skeleton* ("the **barrier** and its merge"). Decision 6 of R0516's
seven: **ADR-0068, the HAL-side models' two halves**, drafted by this release
and taken through a blind Gate 2 before Gate 3.

## What this release does

1. **The board gets the boundary.** The board image drives `am_machine_step`
   only (`src/hal/rpi4/guest.c:178, 400, 515, 633, 828`), so the boundary, and
   with it Denise's collision merge, has never run on the board (finding B1).
   R0520 moves the boundary's machine-side duties into the step that closes a
   line on the host schedule, for every driver, and gives the board a boundary
   after every such step (ADR-0068 D1, D5; amended after blind Gate 2 attempt
   1, which found that this item said "puts the board on `am_machine_line`",
   an alternative ADR-0068 rejects).
2. **The HAL-side models' machine-facing steps move to the barrier's step
   boundary**, in ADR-0063 D1 (5)'s order: on a field-closing boundary, the
   keyboard tick, then the pointing field hook, then the live events in the
   script events' place, then /KBRST's machine reset, then the disk change.
3. **The host-facing halves hand their events to the barrier through a queue**
   instead of calling the models mid-line. ADR-0063 D1 (5) names this HAL
   boundary change and assigns it to ADR-0068.
4. **Nothing else moves.** The bus process, Denise and Paula's output are
   unchanged. The hash's completion is R0521's (ADR-0069, R-SK10).

### Scope against the Roadmap (decided at Gate 0, no Roadmap change)

Roadmap v2.1 lists the HAL-side models under *Independent Components*: "their
host-facing halves detached; their machine-facing steps stay at the barrier"
(`Aminds_Strategic_Roadmap_v2.1.md:296`). The Skeleton's entry (`:290`) does
not name them. R0517's "What follows" (`R0517_Line_Loop.md:77`) and ADR-0063
D1 (5) nonetheless place ADR-0068 in the Skeleton. The two readings are
reconciled without a Roadmap edit:

- **In the Skeleton (R0520):** "the barrier and its merge", which the board has
  never run. Running it on the board means placing the machine-facing steps at
  the barrier's boundary and giving their inputs a queue to arrive through.
  Without that, there is no boundary for them.
- **In *Independent Components*:** detaching the host-facing halves *as
  processes* independent of the bus process between barriers, and the
  structural audit that they observe nothing outside Manifest §17.3 (a)–(d).
  R0520 does neither. Its queue is the boundary those releases will audit.

## Gate 0 findings (2026-10-03)

Research read-only from the code at `30758ba2`. **B1** was verified by
running it on the host.

### B1 — the board never merges collisions into CLXDAT, and the closed-record FIFO overflows silently (R0518 defect on the board; register R-DN9)

- The only writer of Denise's collision bits into the live register is
  `am_machine_line` (`am_machine.c`, the merge ending `chipset.clxdat |= mask`).
  The other writers of `chipset.clxdat` are the reset and the read-to-clear.
- The closed-record FIFO is emptied only by `am_machine_line`. A full FIFO sets
  `den_closed_overflow` and drops the record (`am_bus.c:1161`). Only
  `am_machine_line` checks that flag (`am_machine.c:978`); `am_machine_step`
  does not (`am_machine.c:296`).
- **Run, 2026-10-03** (`tests/host/gate0_clxdat_step_only.c`, against the
  R0519 library): sprites 0 and 2 overlap on every line. After about 25 lines
  driven by `am_machine_step` alone, `CLXDAT = 0000`. After 20 lines driven by
  `am_machine_line`, `CLXDAT = 0267` (bit 9, sprite 0 against sprite 2, set).
  After about 5,000 more lines of steps, the status is `AM_OK` with
  `den_closed_overflow = 1` and the FIFO at 4,095 entries.
- **Consequence:** on every board image since R0518 (`r0518-bench`,
  `r0519-bench`, `r0472-joystick`), the guest reads `CLXDAT` as zero, and the
  FIFO is full and dropping records from about the thirteenth field on. Neither
  was disclosed by R0518, ADR-0066 or the register. R0518's board check was a
  boot check, and the acceptance set reads `CLXDAT` zero times
  (`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`), so the
  Oracle could not see it.
- **Disposition:** the correction is this release's item 1, which ADR-0063
  D1 (5) already assigns to ADR-0068 ("This changes today's board image"). The
  defect is registered as **R-DN9**, owner R0520, rather than opened as a
  separate corrective release. The only interim correction would be a
  step-level merge, which the board's move to the barrier would immediately
  replace. Building it would mean constructing a configuration that will not
  ship.

### B2 — R-DN8 confirmed: /KBRST runs in `ks_field`, between steps

/KBRST is taken only in `ks_field` (`main.c:2424-2459`): if
`am_kbd_reset_asserted`, then `am_machine_reset`, `gov_prime` and
`am_kbd_model_reset`. That happens once per field, between steps, after the
step in which `timing.frame` changed (`guest.c:850-854`). `on_frame` plays no
part. ADR-0066 D1's "inside `on_frame`, mid-step" and R-DN4's sentence on a
rewound `cck` are moot: `am_machine_line` loops on the serial, the board does
not call it, and the reset is not mid-step.

### B3 — where the models are entered today

- **Keyboard** (`am_kbd_model.c`): `am_kbd_post_event` pushes to the FIFO and
  `try_present` clocks bits into CIA-A (`am_cia_serial_input`, raising ICR SP
  on the eighth bit). `am_kbd_model_tick` writes CIA-A, reads its phase and
  takes the handshake latch. **`am_kbd_post_reset` touches model state only**
  (sets `reset_asserted`, clears the queue and the in-flight byte, enters
  SYNC). ADR-0063 D1 (5) groups it with the machine-facing entry points; its
  machine effect is indirect, through the next tick and `ks_field`'s read of
  the flag.
- **The board's three `kbd_input_poll` call sites:** `ks_drain` every 32
  steps (`main.c:2151-2161`, `guest.c:345`, `:911-913`), the mid-line path
  into CIA-A; `hal_wait_cb` (`main.c:336-340`) on the framebuffer, UART and
  SD wait hooks, so input is also posted from inside print spins and
  write-back stops; and `ks_field` (`:2395`), **before** the tick (`:2396`),
  the reverse of ADR-0063's order.
- **Pointing** (`am_pointing_model.c`): `am_pointing_post` accumulates model
  state only (`pend[]`, `btn`, `sw`, the present flags). `am_pointing_model_field`
  is machine-facing (reads `JOYxDAT`, writes joy, pot and fire pins) and also
  decrements `pend[]`, leaving a carry. `pend` is read-modify-written by both
  halves.
- **Disk:** `ks_disk_swap` (`main.c:2316-2390`, from `ks_field` after the
  reset) interleaves the machine-facing eject and insert with host I/O
  (`ks_write_through`, `am_storage_load`, `gov_prime`). `ks_write_through` and
  `ks_quiet` read live machine state. The measurement images'
  `rpo_disk_drain_cb` inserts mid-line from the drain.
- **Serial far end:** none on the board or in the exporter.

### B4 — the exporter

At a field-closing boundary the exporter runs tick, then pointing hook, then
the script events due (`refexport.c:301-305, 337-338`). ADR-0063 D1 (5)
copies this order. The barrier hash is taken inside `am_machine_line`, before
the tick, the hook and the events, so their effects land in the next
barrier's hash. ADR-0063 D4 (d)/D5 hash "the image of this barrier", after
the merge. This mismatch is inferred and goes to ADR-0068 together with
R0521 (R-SK10). The script grammar has no keyboard RESET or STATUS events,
so /KBRST is covered by no determinism check (it is board-only today).

### B5 — R0517's release document disagrees with its own spec and code (frozen; register R-SK13)

Its scope item 2 says input events moved "from `refexport.c`'s loop into the
machine's barrier"; its spec §2 and the code keep them in the exporter
before `am_machine_line` (`refexport.c:300-313`). Its scope item 3 says the
hash includes "the keyboard and pointing models' state"; the spec calls the
hash a subset that leaves them out, and `line_barrier` hashes neither. The
spec and the code govern (§11.1); the document is frozen and is not edited.

### B6 — verify guards that hard-code today's order

`check_input_integration.sh:90-98` (governor, poll, tick),
`check_uart_overrun.sh:89-112, 132-140` (the poll in `ks_drain`, `ks_field`
and `hal_wait_cb`) and `check_kbd_reset.sh:65-85` (tick, ask, machine reset,
model reset). They are amended where their assertions live, as ADR-0068's
ratified rule requires (§36.2).

### B7 — sourcing

ADR-0034 D2 (ratified) already says the CIA model is mutated solely at the
event boundary with scanline-boundary visibility. The board's mid-line drain
departs from it. `kbd_input.c:17-23` cites Exec-Architecture v1.4 §10, which
is not a design input (Francesco, 2026-09-29). ADR-0068 does not cite it,
and the comment is corrected where the code moves. No new hardware claim
arises: the handshake, the 143 ms timeout and the 10-entry buffer carry their
AHRM citations in the code already, so no corpus sweep is owed under
`GATE0_RESEARCH_PROTOCOL.md`.

## Questions ADR-0068 settles

1. Where the steps run: in `am_machine_line` through a context the caller
   supplies, or caller-side at the boundary. If the models move into
   `am_machine_t`, the board's size assertion changes.
2. The hash's position relative to the steps and events (D4 (d)), and the
   division of that work with R0521.
3. The field-boundary test (`on_frame` or the `timing.frame` wrap), with
   ADR-0069 (R-SK7).
4. A step spanning k line ends: whether due events and the field tick apply
   at their own line's barrier or once at the boundary.
5. /KBRST and the disk change: at any barrier, or only at the field-closing
   one.
6. `am_kbd_post_reset`'s classification (B3), as a wording correction to
   ADR-0063 D1 (5).
7. The input queue: element kinds, capacity, overflow as a status, never a
   drop, and kept distinct from the model's own 10-deep type-ahead whose
   overflow $FA the guest sees; and its hashing as a publication (D5).
8. Pointing: the snapshot's content, and the owner of `pend`'s carry and of
   `dropped`.
9. Disk: the split of `ks_disk_swap` around eject and insert, and what
   `ks_write_through` and `ks_quiet` may read.
10. The three `kbd_input_poll` call sites and B6's guards; whether decode
    still runs inside wait hooks (host-facing, admissible) with posting
    deferred to the barrier.
11. Script grammar events for keyboard RESET and STATUS, so /KBRST gets a
    determinism check.
12. The serial far end, recorded as absent with a defined seam.
13. The board's barrier cost (R-DN6 has fired) and what the board hashes
    (ADR-0063 D5: "the board hashes the same state against the host run of
    the same build").

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-03** — the findings above; B1 run on the host |
| 1 | **DONE 2026-10-03** — ADR-0068 drafted (`docs/adr/0068-hal-models-at-the-barrier.md`, revision 1): D1 the boundary's machine-side duties in the step that closes a line, for every driver (R-DN9); D2 the line loop's `on_boundary` hook before the barriers; D3 `am_input_port`, one implementation of the machine-facing steps in §17.3's order; D4 the queue as the host-facing halves' publication; D5 the board's boundary; D6 the exporter's input in the hook; D7 what stays, recorded; D8 checks, sweep, tests; **spec** `specs/hal_boundary.md` (against revision 5, ratified): the new state and its owners, the step's boundary, the two phases, attach/detach, the watch, the port's push and boundary, the board, the exporter, checks, tests T1–T13, acceptance; the Gate 4 reference (R0519's AMBAR1 sha256, three titles) in `docs/gate4_r0519_ambar_sha256.txt` |
| 2 | blind Gate 2 of ADR-0068 (escalated: `gate-architecture-review`): attempt 1 **FAIL** (3 blocking — the deferred schedule's frozen R0519 checks, four citations, the exporter's event boundary under a callback; 9 conditions, 9 notes — `docs/gate2_blind_review_1.md`), applied as **revision 2** (host-schedule step boundary, the two-phase line call, the refusal as a link gap); attempt 2 **FAIL** (3 blocking — a refused BREAK still stuck, the smoke stage's guard, the capacity's "longest stop"; 8 conditions, 11 notes — `docs/gate2_blind_review_2.md`), applied as **revision 3** (the port's recovery from what it accepted, capacity 4,096, the exporter's barriers at the next loop top, no FIFO without a line); attempt 3 **FAIL** (2 blocking — the exporter's pre-attach reset record, two citations; 8 conditions, 9 notes — `docs/gate2_blind_review_3.md`), applied as **revision 4** (the exporter attaches before its reset, the recovery's limits stated, three decisions named); attempt 4 **PASS WITH CONDITIONS** (7 conditions, 8 notes, no blocking — `docs/gate2_blind_review_4.md`; it also found attempt 3's record empty, restored), applied as **revision 5**; **RATIFIED by Francesco 2026-10-03** ("Ratifico ADR-0068"), amendments annotated inline in ADR-0063/0066/0067/0044, history in `docs/adr_history.md`. **Frozen specifications superseded by declaration, never edited (Manifest §36.2):** R0517 `specs/line_loop.md` §2 (events clause) and §5; R0518 `specs/denise_process.md` §2, §4, §8; R0519 `specs/paula_output.md` (the deferred boundary and the persistent list), each as ADR-0068 §Amends states |
| 3 | **DONE 2026-10-03** — escalated (`gate-new-mechanism-implementation`, Opus); `docs/gate3_implementation_notes.md`: the step's boundary (host schedule), the two phases, per-machine attach with the taps' owner, `clx_merged`, the line watch, `am_input_port` (queue 4,096, refusal and recovery), the board's boundary and halt request, the exporter's attach-before-reset and deferred barriers; `test_hal_boundary` 49/0, `test_input_port` 41/0, R0518's and R0519's frozen suites unchanged (35/0, 15/0, 55/0), ctest 191/191, `verify` 29,961 PASS / 0 FAIL, `check_input_boundary.sh` 8/0 with 22/22 mutants caught, five amended checks pass (12/12 spot mutants); `am_machine_t` 1,485,960 B (+8, predicted then measured; disk-block offsets unchanged); board image `r0520-bench` 885,692 B, image check 40/0. The orchestrator disabled the step merge and saw six checks fail. Choices recorded: the watch's frame at `timing.frame`'s width (`uint32_t`); after a failed /KBRST reset `ks_field` still runs the disk change and the write-through before the halt takes effect, so the field's committed guest writes reach the card (persistence). Found and registered: R-0068-EJECT (R0521), E-0068-1 (ADR text, at Gate 5) |
| 4 | **DONE 2026-10-03** — `logs/r0520_acceptance.log`: **ε = 0 on all three titles** (F lines identical to golden: 12,800 / 12,000 / 6,000, audio included); Oracle `frames` and `progress --epsilon 0` PASS; two runs identical at every barrier (3,993,600 / 3,744,735 / 1,872,000); **each title's AMBAR1 stream byte-identical to R0519's** (`docs/gate4_r0519_ambar_sha256.txt`: `e9f4a064…`, `0a62a82d…`, `082db6ec…`) — D1's equivalence for the line loop, as ADR-0068 D8 requires; `verify` 29,970 PASS / 0 FAIL (`logs/r0520_r0472_verify.log`, with R0472's `test_pad_quirk`); R0518's and R0519's frozen suites unchanged (Gate 3). **Cost, solo** (Capricorn One, two alternating pairs, `logs/r0520_cost_solo.log`): R0519 57.71 s / 57.86 s, R0520 57.74 s / 57.61 s — **no measurable difference** on the host. Board image `r0520-bench` built (40/0); its sitting is Francesco's |
| 5 | **FROZEN 2026-10-03** — residuals in the register: R-0068-BOARD, R-0068-GRAMMAR, R-0068-EJECT (R0521); R-0068-FIFO, R-0068-TA, C-0068-Q (the milestone); A-0068-AUDIT, C-0068-RPO (*Independent Components*); E-0068-1 (three editorial inconsistencies in ADR-0068's text, put to Francesco as an erratum note); R-DN9 closed on the host — its board confirmation is the next sitting's |
