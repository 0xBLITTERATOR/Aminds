# R0520 — Gate 3 implementation notes

Model in force: Claude Opus 5.5. The orchestrating session invoked the
`gate-new-mechanism-implementation` subagent, as ADR-0068 D8 and the Gate Model
Policy require for this escalated release. No fallback was observed. Manifest
v2.1 governs. The design is ADR-0068 revision 5, ratified by Francesco on
2026-10-03, and the names, places and tests are those of
`specs/hal_boundary.md`. Nothing here was run on the physical board.
Bare-Metal Target Validation of `r0520-bench` is Francesco's. Gate 5 is not
declared here.

## What was implemented (ADR-0068 D1–D8, spec §1–§6)

| ADR-0068 | where |
|---|---|
| D1: the boundary's machine-side duties at the end of the step, on the host schedule | `src/machine/am_machine.c`. `am_machine_step` zeroes the three close counters, runs `machine_step` and Paula's sync, then the overflow checks (all unchanged). On the host schedule it then calls `machine_merge(S, k)` when `step_close_k > 0` and `am_bus_deliver_rows` when `step_close_any` is set. `machine_merge` is the single static merge: the wait to S+k−2, `am_denise_take_merge`, the filter against `den_last_reset_key`, and the OR into `clxdat` and `clx_merged`. |
| D1: the counters and the push decision | `src/machine/am_bus.c` `bus_den_hand_over`. It counts S and k over non-reset-only records, sets `step_close_any` for every record, and pushes to the FIFO only when `den_retain` is set. In `bus_den_closed_push`, a refused push into a full FIFO raises `den_record_overflow` (the step returns `AM_ERROR_CAPACITY` at that clock) and still sets `den_closed_overflow`. The fields live in `include/aminds/am_bus.h` (`den_retain`, `step_close_any`, `step_close_k`, `step_close_first`); `am_bus_reset` touches none of them. |
| D1: the accumulated mask | `include/aminds/am_chipset.h` `clx_merged`, the struct's last member, after the disk block. `am_chipset_reset` zeroes it beside `clxdat`. |
| D1: attachment | `am_machine_t.line_attached`. `am_line_attach` refuses while `g_line_attached` is non-NULL. Otherwise it sets `line_attached` and `den_retain`, empties the FIFO (`head = tail`) and zeroes `n_reset_digests` and `clx_merged`. `am_line_detach` matches the owner pointer only and clears both flags. All three line phases require `line_attached && g_line_attached == line`. |
| D2: the two phases | `am_machine_line_advance` steps until the serial changes and sets `steps`. On the deferred schedule it then does today's post-loop work unchanged: the `den_closed_overflow` check, Paula's sync, the ring check, S and k over the FIFO, `machine_merge`, and the rows. `am_machine_line_barriers` is today's barrier loop. Its first barrier hashes `clx_merged` at `mask`'s old position and then clears it. `am_machine_line` is the two phases in sequence. |
| D3, D4: the port | `include/aminds/am_input_port.h`, `src/hal/am_input_port.c`, with the spec §2 types, names and order. Every push does its bookkeeping (`down`, `refused_make`, `reset_pending`, `dev_pending`) whether the event is accepted or refused. The boundary runs: tick, then hook; then pops the events present at entry (take the element, advance the head, then call); then recovery (the flag is cleared first, and each remembered item is cleared before its call); then /KBRST. `on_machine_reset` is called only on `AM_OK`; `am_kbd_model_reset` is always called; the reset's status is returned. The port is compiled into `test_input_port` (host) and into the image (`src/hal/rpi4/CMakeLists.txt`). |
| D5: the board | `kbd_input.c`: the static `g_port`. The three sinks push to it, the disk-select gesture is its observer, and `kbd_input_port()` exposes it. The Exec-Architecture v1.4 §10 citation is replaced. `guest.c` (in `guest_run_kickstart` only): `am_line_watch_t` replaces `last_frame`. After every step that closes a line, the loop calls `on_field` or `on_boundary`, then rebases, then checks `guest_request_halt()`. The R0475 guard rebases the watch where it reset `last_frame`. `guest.h` gains `on_boundary` and `guest_request_halt()`. `main.c`: `ks_boundary`; `ks_field` = governor, poll, port boundary (1, `AM_KS_FIELD_US`), a `[R0520 KS] [FAIL] /KBRST am_machine_reset -> status N` line plus `guest_request_halt()` on failure, then the disk change and the write-through. `ks_kbrst_prime` (which calls `gov_prime`) is installed as `on_machine_reset` in `ks_on_start`. The status line gains `in_refused=`. |
| D5: the watch | `am_machine.h` / `am_machine.c`: `am_line_watch_t`, `AM_LINE_WATCH_LINE` / `_FIELD`, `am_line_watch_init` / `_step` / `_rebase`. |
| D6: the exporter | `tools/refexport/refexport.c` (under `RX_NEW_MACHINE`). The line block (memset, `on_barrier`, the AMBAR1 header, `am_line_attach`) now sits between `am_memory_load_rom` and `am_machine_reset`. The three early returns after it call `RX_DETACH()` first. In the loop, after the events block and the SKIPPED-late `continue`: `if (rx_pending)` barriers (ERROR path), then the advance, then `rx_pending = 1`. After the loop: `if (rx_pending && !rx_error)` barriers. The Reference build's flow is unchanged; its `barriers_path` refusal stays where it was. |
| D8: checks and tests | `tests/check_input_boundary.sh` (new, checks (1)–(7)). Amended: `check_input_integration.sh` (2), (3); `check_pointing_integration.sh` (3) and the sink clause; `check_kbd_reset.sh` (1), (2), (3), (4); `check_denise_process_structure.sh` (13), (14). `check_uart_overrun.sh` was reviewed: its assertions hold unchanged, and only a header note was added. Tests are in `releases/R0520_HAL_Models_Barrier/tests/host/` (`test_hal_boundary.c`, `test_input_port.c`), registered in CMake (`hal_boundary`, `input_port`) and in `verify`, as is the new check. |

## Renderings: choices the ADR and spec left open, made and recorded

- **R1. `am_line_watch_t.frame` is `uint32_t`.** The spec's sketch types it
  `uint64_t`, but it also says "stored at `timing.frame`'s own width". That
  width is `uint32_t` (`am_timing.h:156`).
- **R2. The attached-line test is `line_attached && g_line_attached == line`.**
  No owner-machine pointer is kept: the spec has the detach match the line only,
  and nothing records which machine attached. A detach passed the wrong machine
  pointer would clear the wrong machine's flags. No caller does that.
- **R3. The host-schedule overflow checks after the advance's loop are not
  repeated.** As the spec states, the old `den_closed_overflow` and ring checks
  run only on the deferred schedule. On the host, every setter of
  `den_closed_overflow` also sets `den_record_overflow`, and `ring_overflow` is
  checked by the step, so the step has already failed in both cases.
- **R4. The port's push masks the raw code to 7 bits** before the `down` and
  `refused_make` bookkeeping. The bridge already masks it
  (`am_input_bridge.c`), and the sets have 128 bits.
- **R5. NULL models.** The port queues events whose model is NULL and drops
  them at the boundary. The observer is still called for key events, as the
  old sink called the gesture with a NULL model. A keyboard STATUS other than
  ATTACHED updates no bookkeeping. A key event of any other kind is queued or
  refused with no bookkeeping.
- **R6. The re-anchor is a wrapper**, `ks_kbrst_prime(void *ctx)` →
  `gov_prime()`. `gov_prime` is `void (void)` and the callback is
  `void (void *)`. R0475's Gate 4 comment on why the re-anchor is needed moved
  with it.
- **R7. The failure path in `ks_field` continues.** After the FAIL line and
  `guest_request_halt()`, the disk change and the write-through run as on every
  field. This follows spec §3 literally ("…and `guest_request_halt()`; then the
  disk change and the write-through as today"). The ADR is silent. A
  consequence worth having: the field's committed guest writes reach the card
  before the halt.
- **R8. The exporter's ERROR line for a failing barriers call** reuses today's
  text, `ERROR machine line failed at field %u`, with the current `s->field`.
  When the advance closed a field, that number is one past the field whose F
  line it follows. ADR D6 already states that "every F line unchanged" is a
  statement about successful runs.
- **R9. The Reference build's `barriers_path` refusal** stays at its original
  place, after the rows file is opened, behind `#ifndef RX_NEW_MACHINE`. So
  even its double-error diagnostics are unchanged, and `RX_DETACH()` is a no-op
  in that build.
- **R10. The guest's halt line** is `[R0520 KS] [FAIL] halt requested at the
  boundary, frame=… cck=… - halting`, followed by `uart0_tx_flush()` and
  `return 2`, the shape of the failing-step path.

## Where the spec and the ADR read differently (the ADR governs; recorded)

- **ADR §Amends, ADR-0066 D4: "With no line attached the step pops the closed
  records."** D1 says the bus does not push at all ("retains no closed
  record"), and the spec follows D1. D1's reading was implemented, and the
  §Amends sentence is a leftover of revision 2. No behaviour depends on the
  difference: either way the FIFO stays empty.
- **ADR D1 lists `clx_merged`'s writers as "the merge, the first barrier's
  clear and `am_chipset_reset`".** The same paragraph requires
  `am_line_attach` to "discard any mask", and spec §1.4 writes
  `clx_merged = 0` there. Check (14) licenses all four writers.
- **ADR Scope names "the RP2040 bridge's recovery entry
  (`src/hal/am_input_bridge.c`)".** D4 says "The bridge itself is unchanged"
  (the revision-1 resync was withdrawn). The bridge was not touched.

## Corrections found by Gate 3's own runs (test-authoring bugs, fixed)

1. **`test_input_port.c` read the keyboard model's ring backwards.** My
   helpers assumed writes at `tail` and reads at `head`. The model writes at
   `head` and reads at `tail` (`fifo_count = (head - tail) & MASK`,
   `am_kbd_model.c:35-49`). Two T5 checks failed. The helpers were corrected
   and the expectations were not touched.
2. **T8's expected E-line count was 24; the script produces 23.** That was my
   arithmetic (2 + 3 + 1 + 1 + 14 + 2). Corrected.
3. **T8's first script was rejected by the exporter** (`script: malformed:
   6:100 disk eject`). See the first "observed, not changed" item. The test
   uses the frame-only form `6 disk eject`.

No implementation defect was found by the runs. The frozen suites passed
unchanged on the first run after the machine change.

## The sweep: dispositions

| population | disposition |
|---|---|
| `include/aminds/am_machine.h` | The step contract gains R0520's paragraph. The attach, detach and two-phase contract, and the watch, are new. The `am_line_t` comments (`lines_ended`, `steps`) and R0517's "this release changes no machine structure" are annotated. So is the reset-only-list comment (it persists while attached; capacity now comes from the barriers phase). |
| `include/aminds/am_bus.h`, `am_denise.h`, `am_machine.c` comments | Each mention of "`am_machine_line`'s boundary" on the deferred schedule now reads "`am_machine_line_advance`". The FIFO is pushed only while attached. `am_denise_take_merge` is called at the boundary, not at the barrier. |
| `kbd_input.c` Exec-Architecture v1.4 §10 citation | Replaced by ADR-0034 D2 / ADR-0068 D3, D4, where the code changed. That document is not a design input (Francesco, 2026-09-29). |
| `main.c` comments | The R0470/R0471 hook rationale ("after the poll that may have delivered its packets in this very field", "adding a parameter… would be a §6.3 surface change") is annotated as superseded by the ratified ADR. `hal_wait_cb`'s invariant note now says the path ends at the port's push. `ks_field`'s R0475 commentary is condensed onto the port call, and the governor's half moved to `ks_kbrst_prime`. |
| The board's size and offset assertions | Re-measured (below). `main.c`, `mmu.h` and `tests/machine/test_disk_drive.c` were updated. The disk-block offsets did not move. |
| The R0422 bring-up smoke stage | Unchanged. It is the named exception (check (1)): it is compiled into every image, and its model is unbound. |
| The RAM-guest runners (`guest.c:464-530, 584-640`) | Unchanged. They keep `last_frame`, and D1 gives them the merge. |
| `tests/check_uart_overrun.sh` | Assertions unchanged (the decode stays in `ks_drain`, `ks_field`, `hal_wait_cb`). A header note records the review. |
| Frozen tests (R0517, R0518, R0519) | Not edited. All pass unchanged (results below). |
| `tests/host/gate0_clxdat_step_only.c` | Evidence, not registered, not edited. Re-run against the new library (`logs/r0520_gate0_experiment_rerun.log`): step-only `CLXDAT=0267` with bit 9 set (Gate 0: `0000`); after about 5,000 more lines, status 0, `den_closed_overflow=0`, FIFO 0 (Gate 0: overflow, FIFO full). |

## The machine's size (ADR-0054 D5: predicted, then the compiler)

| change | predicted | measured |
|---|---|---|
| `am_bus_t`: `den_retain` (u8 at 169), `step_close_any` (u8 at 170), `step_close_k` (u32 at 172), `step_close_first` (u64 at 176) | 176 → 184, +8 | 184 |
| `am_chipset_t`: `clx_merged` (u16 after `ser_quiet` at 555) | 556, inside the tail padding; 560 → 560 | 556; 560 |
| `am_machine_t`: `line_attached` (u8 after `n_reset_digests`) | in the padding before `profile`, +0 | 1,485,940; +0 |
| disk block (`dsk_pt`, `dsk_fifo`, `ser_per`) | unchanged: 276, 296, 314 | 276, 296, 314 |
| **`am_machine_t`** | **1,485,952 → 1,485,960 (+8)** | **1,485,960** |

The host compiler (a probe program) confirmed the figures, and so did the
board compiler, through `main.c`'s `_Static_assert` (the image builds). The
port is 49,256 bytes in the board's `.bss`.

## Mutation tests

**`tests/check_input_boundary.sh`: 22 of 22 mutants killed**, each by the
check it targets. Each ran on a scratch copy of `src/hal`,
`tools/refexport/refexport.c` and the script; the unmutated copy passes.
Record: `logs/r0520_check_input_boundary_mutations.log`.

| check | mutants |
|---|---|
| (1) | a model tick in `ks_boundary`; a second `am_machine_reset` in the port outside the conditioned block; an `am_kbd_post_reset` caller added to `kbd_input.c` |
| (2) | `sink_event` also calls the gesture |
| (3) | the rebase after the callbacks deleted; `last_frame` reintroduced; an `on_field` call outside the watch's block |
| (4) | the hook before the tick; the head advanced after the call; the recovery's flag cleared late; the callback made unconditional |
| (5) | an extra barriers call after the advance; an early return without `RX_DETACH()`; a reset before the attach; the trailing barriers removed; `am_machine_line` restored in place of the advance |
| (6) | `am_machine_step` in `ks_kbrst_prime`; `am_machine_line_advance` inside `gov_prime` (one call deep); `am_machine_line` in the observer |
| (7) | `return 2` removed from the halt block; `guest_request_halt()` removed from `ks_field`; the request no longer sets the flag |

**The amended checks: 12 of 12 spot mutants killed**, and the unmutated copy
passes all five. Record: `logs/r0520_amended_checks_mutations.log`.

- `check_denise_process_structure.sh` (13): `clx_merged`'s reset line removed.
- `check_denise_process_structure.sh` (14): a `clx_merged` write in `am_machine_init`; `machine_merge` called from the barriers phase; the step's merge call removed.
- `check_kbd_reset.sh`: the callback after the model reset; the install removed; the guard's rebase removed; the reset call removed.
- `check_pointing_integration.sh`: hook before tick; the sink stops pushing.
- `check_input_integration.sh`: the poll removed; `ks_boundary` dropped from the call site.

## Results

- **`test_hal_boundary` (R0520): 49 checks, 0 failures.** It covers T1, T2, T6,
  T7, T8, T9, T10 and T12.
  - T1: 40 boundaries, CLXDAT equal at every one, bit 9 set from the third on.
  - T2: 20,000 lines step-only, FIFO empty throughout. With a line attached,
    the 4,096th close is refused at hpos 0, Denise's cursor is at the refused
    record and Paula's is past it.
  - T8: identical E lines (23), F lines (8) and END line against the Reference
    exporter, 2,496 barriers.
  - T12: the blit-held step closed 73 lines across the wrap, and the watch
    reported one FIELD.
- **`test_input_port` (R0520): 41 checks, 0 failures.** It covers T3, T4, T5,
  T11 and T13.
- **Frozen suites, unchanged:**
  - R0518 `test_denise_process` **35/0**;
  - R0518 `test_line_loop_serial` (`test_line_loop`) **15/0**;
  - R0519 `test_paula_output` **55/0**.
- `test_disk_drive` passes all checks, with the size figures amended.
- **ctest: 191 of 191 pass.** 189 ran with `-j4`; `storage_rpi4` and
  `writeback_span` ran serially, as R0519 did. Logs:
  `logs/r0520_ctest_parallel.log`, `logs/r0520_ctest_serial.log`.
- **`verify`: PASS, 29,961 PASS lines, 0 FAIL** (`logs/r0520_verify.log`;
  build dir `build-r0520`, Release).
  - R0519 recorded 29,837. The +124 are R0520's three entries (49 + 41 + 8)
    and +26 in the RP2040 firmware suite.
  - The +26 come from R0472's commit `ae17b038`, not this release (section
    count diff).
- **Structure checks**, final run:

  | check | PASS | FAIL |
  |---|---|---|
  | `check_input_boundary` | 8 | 0 |
  | `check_input_integration` | 10 | 0 |
  | `check_pointing_integration` | 6 | 0 |
  | `check_uart_overrun` | 12 | 0 |
  | `check_kbd_reset` | 8 | 0 |
  | `check_denise_process_structure` | 17 | 0 |

- **Board image `r0520-bench`.**
  - Build dir: `build-r0520-rpi4`, from `src/hal/rpi4`, with the toolchain
    file. Kickstart 1.3 rev 34.005 from its path in place; disk "State of the
    Art (Spaceballs).adf"; `AMINDS_VSYNC_PROBE=OFF`, `AMINDS_VSYNC_ALIGN=OFF`.
  - The build had the same six LTO warnings as R0519's build (`freestanding.c`,
    `am_sha256.c`) and none new.
  - `tools/check_rpi4_boot_image.sh`: **40 PASS / 0 FAIL**
    (`logs/r0520_bootcheck.log`).
  - Size against `r0519-bench`:

    | | R0520 | R0519 |
    |---|---|---|
    | `kernel8.img` | 885,692 B | 880,548 B |
    | `.bss` | 3,562,008 B | 3,512,788 B |

  - The image name is present in the image.
- **An early signal, not Gate 4.** I ran 400-field prefixes of State of the Art
  and Workbench 1.3, with ROM and ADF, through R0519's exporter binary
  (`build-r0517/refexport_new`, the build the Gate 4 reference was made with)
  and through R0520's. The two AMBAR1 streams were **byte-identical** and the
  F lines were identical (`logs/r0520_prefix_ambar_vs_r0519.log`). The
  full-title identity against `docs/gate4_r0519_ambar_sha256.txt` is Gate 4's.

## Observed, not changed

- **The exporter's script grammar rejects `F:L disk eject`.**
  - `rx_parse_event` tries `"%u:%u %15s %15s %299s"`, then the fallback
    `"%u %15s %15s %299s"`. On `6:100 disk eject` the fallback succeeds with
    `":100"`, `"disk"`, `"eject"` as tokens, so the line is reported malformed
    before the two-token eject form is tried. Only the frame-only form
    (`6 disk eject`) parses.
  - The defect is pre-existing (R0508's grammar) and both builds share it.
  - **Proposed register row** (the orchestrating session decides): owner
    R0521 (R-0068-GRAMMAR already gives it the script grammar); trigger R0521's
    Gate 0.
- **A refused pointing DEV_STATUS is stored as `arg + 1`** (spec §2). For an
  argument of `0xFF` this wraps to 0, and the event is lost rather than
  remembered. DEV_STATUS arguments are two-bit values (`am_pointing_model.h`),
  and the bridge passes the packet byte. No well-formed packet reaches the
  case. Left as specified.
- **A concurrent session committed four R0472 commits** (`f7781bd0` …
  `840d34d3`) during this Gate 3. They touch only `firmware/`, R0472's docs,
  `NEXT_BENCH_SITTING.md` and the state file, none of the files changed here.
  The R0520 work is uncommitted in the tree, as instructed.
