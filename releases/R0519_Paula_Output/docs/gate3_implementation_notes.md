# R0519 — Gate 3 implementation notes

Model in force: Claude Opus 5.5. The orchestrating session invoked the
`gate-new-mechanism-implementation` subagent, as the Gate Model Policy requires
for an escalated release. Manifest v2.1 governs. The design is ADR-0067
revision 12, ratified 2026-10-03. Its Decision (2), which includes R-DN7's
correction under §28.3, was approved by Francesco during this Gate 3 (commit
`3cc8655d`). So the persistent, bounded reset-only digest list below is
covered.

## What was implemented (ADR-0067 D1–D5, spec §1–§4)

| ADR-0067 | where |
|---|---|
| D1: the stage moves; the accessor and the filter are retired | `src/machine/am_paula.c`. ADR-0045 A1's comment block, coefficient table, `_Static_assert`, `aud_flt_bq_step`, and the bodies of `am_chipset_audio_filter` (now `pa_filter`) and `am_chipset_audio_output` (now `pa_stage_output`) moved from `am_chipset.c` lines 7500–7756. They keep the same expressions in the same order; only the state pointer (`p->aud_flt_*`) and the input source (the TAP entry) change. The Reference's mix loop moved from `enter_one_cck` into `am_paula_process`, verbatim. `aud_flt_*` left `am_chipset_t` and its reset. Both retired functions were removed from `src/machine` and `include/aminds/am_chipset.h`; `reference/` is untouched. |
| D2: Paula's entries in the line record | `include/aminds/am_paula.h` (`am_pa_entry_t`, cap 16). `include/aminds/am_denise.h` adds `pa_n`, `pa[16]` and `pa_digest`, which `am_den_record_open` clears. TAP append: `am_bus.c` `enter_one_cck`, through `am_chipset_audio_inputs` (new, `am_chipset.c`), with the overflow check after it. RESET appends: `am_bus_den_reset_instr` and `am_bus_den_machine_reset_begin`. `am_pa_record_append` refuses a full list with `AM_ERROR_CAPACITY`, and the bus raises `den_record_overflow`. |
| D3: production and delivery | `am_paula_process` (cursor, ring, sticky `ring_overflow`, refusal of a record ahead of the cursor). `am_bus.c`: `bus_pa_through` (per-record alternation), `am_bus_paula_sync`, `am_bus_deliver_samples` (hpos-0 hook, before `am_bus_deliver_rows`), the delivering flag, the attach/detach flush and refusal, `am_bus_den_wait`'s per-record processing and delivery (it stops freeing slots on `ring_overflow`), and `bus_den_open`'s guard on Paula's cursor. `am_bus_den_defer` refuses while Paula has a closed record unfinished; its signature is unchanged. `am_machine.c`: (ii) at the end of every successful step on the host, (iv) at the end of `am_machine_reset` on both schedules, the deferred schedule's unconditional processing at `am_machine_line`'s boundary, and `am_machine_reset`'s refusal from inside `on_sample`. |
| D4: the hash | `am_pa_record_close` computes `pa_digest` (FNV-1a 64, native order, over `pa_n`, then per entry `kind`, `hpos`, `outsample[0..3]` and `vol[0..3]`). The bus calls it at every close, the reset-closed one included (`bus_rec_close`). `am_den_closed_t.paula_digest` carries it. `line_barrier` hashes it after Denise's record digest and before the mask. The reset-only list (Denise's digest, then Paula's) is `am_machine_t.reset_digests[128]` with `n_reset_digests`. It persists across `am_machine_line` calls and empties when a barrier hashes it. Overflow is `AM_ERROR_CAPACITY`, and the record stays in the FIFO. This corrects both of R-DN7's defects. |
| D5: checks, test surface, determinism | `tests/check_bus_discipline.sh`: `am_paula.c` joins checks (2) and (3); checks (6) and (8) are rewritten (below). Test-only `am_paula_test_append` and `am_paula_test_shrink_ring` are declared under the header's test-only section and confined by check (8)(d). `am_paula_state_equal` is added to every determinism suite (below). |

## Renderings: choices the ADR left open, made and recorded

- **R1. The ring's indices.** Paula keeps the slot index `ring_w` and a
  monotonic `samples_produced`. The bus keeps a monotonic read count
  `paula_ring_r`. A sample's slot is `count % ring_cap`, and free slots are
  `ring_cap − (samples_produced − paula_ring_r)`. `ring_cap` is 8, or smaller
  only under the test-only shrink. The shrink is refused once a sample exists,
  so `ring_w == samples_produced % ring_cap` always holds.
- **R2. Wiring.** `am_bus_paula_start(bus, paula)` is new. It is called by
  `am_machine_init` after `am_bus_den_start`, which keeps its signature. It
  refuses a bus without Denise's process ("Paula's duties run only on a bus
  composed with Denise's process", D3).
- **R3. Point (ii) is a wrapper.** The old body of `am_machine_step` is now
  the static `machine_step`. `am_machine_step` calls it and, on `AM_OK`, runs
  the host-schedule processing and delivery. That covers all three tail returns
  without touching them. A fast path (`machine_paula_idle`: three compares on
  the cursor, the open record's `pa_n` and the ring counts) skips the call when
  nothing was appended or left undelivered. The wrapper also returns
  `den_record_overflow` as `AM_ERROR_CAPACITY`. That is how "after each reset
  append (the step … returns it)" is met for the RESET instruction, with no
  edit to the RESET clause.
- **R4. `am_den_closed_t` stays at 32 bytes.** `paula_digest` follows
  `digest`. `frame` and `vpos` now precede the two flags, so the 4,096-entry
  FIFO does not grow by 32 KiB. All fields are assigned by name.
- **R5. Placement in the record.** `pa_digest` sits after `digest` (8-aligned,
  no padding). `pa_n` and `pa[16]` sit at the end, so the record grows from
  6,440 to 6,680 bytes.
- **R6. A refused attach or detach changes nothing.** From inside `on_sample`
  it returns `AM_ERROR_INVALID_ARGUMENT` before any processing. With
  `ring_overflow` set, it returns `AM_ERROR_CAPACITY` after the flush and
  leaves the sink as it was.
- **R7. Delivery order under nesting.** The read count advances before
  `on_sample` is called, and the delivering flag is saved and restored. A
  callback that steps the machine (not forbidden by the ADR) therefore cannot
  deliver a sample twice, and order is preserved.
- **R8. The overflow flag is sticky but does not block.** After a
  `ring_overflow`, Paula still processes when slots are free again; only the
  bus's slot guard and the status returns stop the run. No entry is processed
  twice, and none is dropped (T6 (d)).
- **R9. Equality covers the filter only.** `am_paula_state_equal` compares
  `aud_flt_bq` and `aud_flt_op`. The ring and the cursor depend on the
  schedule, as D4 says of the hash.
- **R10. No argument checks in the moved functions.** `pa_filter` and
  `pa_stage_output` are static `void`. The Reference's argument checks have no
  counterpart because the only caller passes Paula's own state and a recorded
  entry. The Reference's tap gated on the filter's `AM_OK`, which cannot fail
  here.
- **R11. Where the clock reports a ring overflow.** The check sits at the hpos-0
  clock, after that clock's TAP, so the return never loses an entry.
- **R12. Check (6) reads "only from" literally.** D5 says
  `am_bus_deliver_samples` is called only from `am_bus.c` and `am_machine.c`.
  `am_machine.c` reaches it through `am_bus_paula_sync` (in `am_bus.c`), so
  the check requires `am_bus.c` and admits `am_machine.c` without requiring it.
- **R13. The record helpers live in `am_paula.c`.** `am_pa_record_append` and
  `am_pa_record_close` are the bus's duties, but they live with the list's
  format owner, as `am_den_record_*` live in `am_denise.c`.
  `am_paula_test_append` is `am_pa_record_append` reached from tests.

## Findings (recorded; none changes the ratified design)

- **F1. ADR-0067's 9-entry bound cannot be reached; 8 is the reachable
  maximum.** A machine reset is always the last entry of its record. The fourth
  RESET instruction's 66 clocks always carry its step past the line's end, so a
  machine reset can follow at most three of them in one line. T6 measures both
  8-entry lines: four RESET instructions with four TAPs, and three RESET
  instructions plus a machine reset with four TAPs. The bound of 9 is still
  correct as an upper bound, and the cap of 16 now has a margin of 8. No change.
- **F2. The R-PA2 list of determinism suites was incomplete.** It names ten
  suites; the sweep found 22 live suites that compare two machines' chipsets
  with `am_chipset_state_equal`. All 22 now compare `am_paula_state_equal` as
  well (test_audio_sink and test_audio_output by hand, the other 20 by one
  mechanical rewrite of the comparison expression). Only extending the ten
  would have dropped the filter's coverage from twelve suites without notice,
  which is the very loss R-PA2 exists to prevent.
- **F3 (observed, not changed). A machine reset nested in a clock of a step
  that is settling its bus-cycle debt runs that step on for 255 extra clocks.**
  `settle_debt` decrements `cycle_cck_debt` after each `enter_one_cck`. A
  nested `am_machine_reset` (from `on_frame`, during row delivery) zeroes the
  debt through `am_bus_reset` and settles its own. Back in the outer loop, the
  `uint8_t` decrement wraps 0 to 255. Measured: one step went from cck 70,822
  to 277 across the reset. The code is the Frozen Reference's and R0519 does
  not touch it. T4 compares the nested case against the Reference sample by
  sample, with step indices, and the two are identical. No product path is
  exposed: the board resets between steps (`ks_field`), and neither exporter
  resets from a callback. **Proposed register row** (the orchestrating session
  decides): owner the Scanline Skeleton milestone; trigger any driver that
  calls `am_machine_reset` from a sink callback, or *Components on Cores*' reset
  handling (C-0067-CORES).
- **F4. Decision (2) was approved during Gate 3.** Francesco approved it in
  commit `3cc8655d`, so R-DN7's correction belongs to this release under
  §28.3.

## The R-PA2 sweep: dispositions

| population | disposition |
|---|---|
| `tests/machine/test_audio_sink.c` | Amended where its assertions live. The mock read `timing->cck`, the retired accessor and a scratch chipset's filter at delivery, all of which were valid only while delivery happened at the tap clock. Now: the **cadence** comes from the delivered sample's ring stamps (serial, hpos); the **mix** comes from the stage's inputs, recorded at every cadence clock by a clock-by-clock driver, and is checked against ADR-0045 D2/D4 transcribed as the oracle; the **dynamic check** runs each tap through a scratch Paula. A count check was added (one sample per multiple of 64 in the field), and each drive ends with a flush (a re-attach) for the open line's taps. Its `machine_state_equal` compares `am_paula_state_equal` too. |
| `tests/machine/test_iack_esync.c` | Amended. The fault injection rode on `on_sample` at the tap clock. Inside `enter_one_cck`, delivery now happens only at a line close. The sink is therefore attached **disarmed** before the drive, so an attach's flush cannot take the pending taps away, and armed at the boundary. The boundaries were re-derived: 61 → 221 (the close at 227 lies inside the E wait 221..230, with line 0's taps pending) and 311 → 1126 (the close at 1135 = 5 × 227 is the E anchor). Every assertion is unchanged, and the premises were rewritten to match. 100/0. |
| `tests/machine/test_audio_output.c` | Amended. The accessor calls go through a local `audio_output()`: inputs from `am_chipset_audio_inputs`, product and side from ADR-0045 D2/D4 transcribed. The golden is unchanged and reproduces byte for byte, which proves the chipset half (byte selection, live volume read) did not move. The contract checks moved to `am_chipset_audio_inputs`. Group 6 adds `am_paula_state_equal`. The new group 8 proves the **moved** arithmetic end to end: Paula's settled output for held inputs equals the products summed by side, over nine cases (clamp $40/$7F/$FFC0, the volume curve, −128 × 64, each side, all four channels). 38/0. |
| The 22 determinism suites (F2) | `am_paula_state_equal` added beside `am_chipset_state_equal`: `test_agnus_skeleton`, `test_audio_dma`, `test_bitplane_dma`, `test_blitter`, `test_copper`, `test_denise_playfield`, `test_denise_sprites`, `test_disk_dma`, `test_disk_drive`, `test_disk_fifo`, `test_esync_access`, `test_machine_boundary_poll`, `test_machine_cia`, `test_machine_interrupts`, `test_machine_skeleton`, `test_machine_timed_bus`, `test_ports`, `test_serial_uart`, `test_sprite_dma`, `test_timing_master_clock`, plus `test_audio_sink` and `test_audio_output` above. |
| `tests/check_bus_discipline.sh` | Retargeted per D5. `am_paula.c` joins checks (2) and (3). Check (6): `am_bus_deliver_samples` is called only from `am_bus.c` (and `am_machine.c`, R12); `am_chipset_audio_inputs` is called only from `am_bus.c`'s `enter_one_cck` and defined once in `am_chipset.c`; the retired accessor and filter appear nowhere. Check (8): (a) `pa_stage_output` and `pa_filter` are each called exactly once, inside `am_paula_process`, counting calls, not lines; (b) `aud_flt_*` appears in code only in `am_paula.c` and `am_paula.h`; (c) inside `enter_one_cck` the order is tick → drive → deliver samples → deliver rows → cadence predicate → inputs → append; (d) `am_paula_test_*` is called nowhere in `src/`. **Mutation-tested on a scratch copy: 7 of 7 mutants killed** (filter called twice; `aud_flt_` in `am_chipset.c`; inputs read from `am_machine.c`; the test surface called from `src/`; delivery from a participant; the TAP moved before the delivery; the retired accessor redefined). |
| R0498 frozen `test_audio_output_filter.c` | Already linked to `aminds_reference` by R0518; unchanged. |
| R0518 frozen `test_denise_process.c` | Unchanged, compiles, **35/0**. Its deferred-schedule run now carries Paula's entries. |
| `tools/refexport/refexport.c` | Teardown fixed: the audio sink is detached before the audio file is closed (the detach now delivers pending samples to the sink), and `s->audio` is set to NULL after `fclose`. |
| `src/hal/rpi4/main.c`, bring-up tone stage | Refills only while **four or more pairs** are free; the samples now arrive up to four at a line close. The stage is off by default. A scratch build with `-DAMINDS_BRINGUP_STAGES=ON` compiles. |
| Frozen tools `R0495 run_audiotap.c`, `R0459 valk_host_check.c` | Unchanged (§36.2). Both are step-driven, both compile against the new tree, and their samples arrive by the end of each step. As ADR-0067 records, `run_audiotap.c` stamps its samples with the beam's `cck` at delivery, so its stamps move by up to one step. |
| `include/aminds/am_audio_sink.h`, `am_bus.h`, `am_chipset.h` | Doc comments updated: when `on_sample` is called, the re-entrancy refusal, the retired functions, the new input function. `am_chipset_audio_output_t` and `am_audio_side_t` stay, because Paula's stage fills them per TAP. |

## The machine's size (ADR-0054 D5: predicted, then the compiler)

| change | bytes |
|---|---|
| `am_chipset_t` loses `aud_flt_*` (640 → 560) | −80 |
| `am_bus_t` gains `paula`, `paula_ring_r`, `paula_delivering` (152 → 176) | +24 |
| two line records gain Paula's list and digest (6,440 → 6,680) | 2 × +240 = +480 |
| `am_den_closed_t` gains `paula_digest`, reordered (32 → 32) | 0 |
| `am_paula_t` | +312 |
| the reset-only list, 128 × 8 plus its count (with padding) | +1,032 |
| **`am_machine_t`: 1,484,184 → 1,485,952** | **+1,768** |

Predicted from the field lists first. Then confirmed by the host compiler, and
by the board compiler through `main.c`'s `_Static_assert`. The disk-block
offsets are **unchanged** (`dsk_pt` 276, `dsk_fifo` 296, `ser_per` 314),
because the filter state was the chipset's last member, and the board build
compiles their assertions. All three sites were updated: `src/hal/rpi4/main.c`,
`src/hal/rpi4/mmu.h` and `tests/machine/test_disk_drive.c`.

## Test-authoring bugs found by the runs, and fixed

1. **T5's sample-count premise was wrong.** It expected more than 30,000
   samples; 600 lines carry about 2,100 (three or four taps each). The
   threshold is now 2,000. This was arithmetic in the test, not a machine
   defect.
2. **T6 (e)'s first programme could not produce the case it tests.** With the
   volume loop, the step that hosts the nested reset runs on past the next
   line's end (F3). That closes another record in the same call, so the
   reset-only digests were hashed there, correctly, and were never trailing.
   The case now uses the idle loop and checks its own precondition (the call
   ended one line).
3. **`test_audio_output.c` failed `-Werror=maybe-uninitialized`.** The golden's
   record struct is filled through `audio_output()`, which is now local, so the
   compiler sees its error path. The struct is now initialized.
4. **The `verify` banner for R0519 was garbled** by an apostrophe in a CMake
   echo. Reworded, as R0518's banner is.

## Results

- `releases/R0519_Paula_Output/tests/host/test_paula_output.c`: **55 checks,
  0 failures**. It covers T1–T8 and the T5 sub-case. `paula_scenario.c` is
  built as `r0519_scenario_new` and `r0519_scenario_ref`, and its four
  scenarios are byte-identical between the new machine and the Reference:
  steps 4,714 lines, fields 77,574, reset 4,578, attach 1,576. The T2 fields
  scenario has 8 taps at the wrap clock and 70 of 70 wrap steps with taps in
  their tail.
- `test_denise_process` (R0518, frozen) 35/0; `test_audio_sink` 55/0;
  `test_audio_output` 38/0; `test_iack_esync` 100/0; `test_disk_drive` 229/0;
  `test_line_loop` 15/0.
- **ctest: 189 of 189 pass.** 187 ran with `-j8`, and `storage_rpi4` and
  `writeback_span` ran serially. Logs: `logs/r0519_ctest_parallel.log`,
  `logs/r0519_ctest_serial.log`.
- **`verify`: PASS.** 29,837 PASS lines, 0 FAIL (`logs/r0519_verify.log`).
  `check_bus_discipline.sh` 19 PASS / 0 FAIL.
- **Board image `r0519-bench`** (`build-r0519-rpi4`, disk "State of the Art
  (Spaceballs).adf"): `tools/check_rpi4_boot_image.sh` **40/0**, `kernel8.img`
  880,548 B (R0518 879,364), `.bss` 3,512,880 B. The image name is present in
  the image. Log: `logs/r0519_bootcheck.log`.
- **Acceptance** (R0517's `acceptance.sh`, `logs/r0519_acceptance.log`):
  **ε = 0 on all three titles.**
  - **F lines identical to golden** (frames, audio hash, sample counts and
    lines): State of the Art 12,800 of 12,800, Capricorn One 12,000 of 12,000,
    Workbench 1.3 6,000 of 6,000.
  - **Oracle `frames` and `progress --epsilon 0`: PASS** on all three,
    Workbench with quiescence OK.
  - **Barriers identical across two runs**: 3,993,600 / 3,744,735 /
    1,872,000. These are the same counts R0518 recorded; the hashes are new,
    because they now include Paula's digest.
  - Wall time 2 min 55 s, three runs at a time.
- **Cost, solo** (Capricorn One; `refexport`, then `refexport_new`, one at a
  time, `--profile`; figures in `logs/r0519_cost_capricorn_*_solo_{1,2}.txt`):
  - **Pair 1: 48.69 s against 57.44 s, +18.0 %** (20.3 % → 23.9 % of real
    time).
  - **Pair 2: 48.81 s against 57.40 s, +17.6 %**.
  - R0518 recorded 49.56 s against 57.99 s (+17.0 %) in an earlier session. The
    host ran about 1.6 % faster today (the Reference took 48.7–48.8 s against
    49.56 s), so absolute times are not comparable across sessions.
  - Relative to the Reference, R0519 adds about **+0.6 to +1.0 points** over
    R0518's ratio. That is the cost of the per-step check and the per-record
    processing on the bus process's thread. The figure is inside R-DN6's
    existing disclosure, and no same-session R0518 build was measured to
    narrow it.
  - The cost runs' own F lines are identical to golden.

Nothing here was run on the physical board. Bare-Metal Target Validation of
`r0519-bench` is Francesco's. It should cover the audio path through the
board's elastic controller, which ADR-0067 fact 4 says now sees the
Reference's queue at every field, and a Kickstart boot to confirm nothing
regressed. Gate 5 is not declared here.
