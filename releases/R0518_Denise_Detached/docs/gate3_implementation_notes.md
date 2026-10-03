# R0518 — Gate 3 implementation notes

Model in force: Claude Fable 5.1 for the session's first part, Claude Opus 5.5
from Francesco's `/model default` switch on 2026-10-03 onward (the session's
own model selection; no subagent was used at Gate 3).

## What was implemented (ADR-0066, ratified 2026-10-03)

| ADR-0066 | where |
|---|---|
| D1 the record, the serial, the phase, the reset kinds, capacity | `include/aminds/am_denise.h` (`am_den_record_t`, `am_den_entry_t`), `src/machine/am_denise.c` (`am_den_record_open/append/close`), `src/machine/am_chipset.c` (`den_record`, `den_record_landing`, the tick's `den_hpos`/`den_tick_phase` stamps), `src/machine/am_bus.c` (`bus_den_open/close`, the reset appends) |
| D2 the replay from the record alone | `am_denise.c`: `den_replay_range`, `den_apply_entry`, the mechanically ported `den_*` composition |
| D3 the row ring, delivered by the bus | `am_denise.c` (`am_denise_replay` → ring), `am_bus.c` (`am_bus_deliver_rows` at the hpos-0 hook and at the barrier) |
| D4 the collision delta, two accumulators, the wait, the filter | `am_denise.c` (`den_collide` → `clx_work`, `den_fold`, `am_denise_take_merge`), `am_machine.c` (`am_machine_line`: the wait to S+k−2, the merge, the post-filter mask) |
| D5 the bus-side state outside the resets | `am_bus_t`'s `den_*` fields; `am_chipset_reset` and `am_bus_reset` do not touch them |
| D6 the hash | `am_machine.c` `line_barrier`: serial, reset-only digests, record digest, post-filter mask, then R0517's scalars and `clxdat` |
| D7 the structure checks and the sweep | `tests/check_denise_process_structure.sh` (new), `tests/check_denise_structure.sh` (over `reference/`), `tests/check_bus_discipline.sh` check (5) |

## Renderings — choices the ADR left open, made and recorded

- **R1 — the test-only continuation** (D7, R-DN2) is `am_machine_denise_continue`
  (`am_machine.h`): it replays the open record up to the last clock the bus
  ticked (`chipset.den_hpos`). A write made from a harness outside a step lands
  at a clock the continuation may already have replayed. Such an entry is
  applied at the next continuation, and no clock is ticked twice. The
  line-close replay applies the same rule. The replay itself applies, in record
  order, any entry stamped before its starting clock. In the machine's own runs
  that set holds exactly the CPU entries stamped 0 in a first-clock-1 record,
  which ADR-0066 D1 names. The acceptance run confirms that the machine's
  behaviour did not change.
- **R2 — the test-only row reader** is `am_machine_last_row` (the ring's newest
  slot, not popped). The bus-discipline check (5) confines it to
  `am_machine.c`.
- **R3 — the deferred schedule** (spec §6 T5) is `am_bus_den_defer` (a
  caller-owned pool of records used round-robin, test-only) with
  `am_bus_den_wait`, which `am_machine_line` calls before the merge on both
  schedules. On the host schedule it is a no-op. Under the deferred schedule
  the wait replays every pending record up to S+k−2 and delivers each row at
  once; the spec's "deeper ring" is rendered as delivery at the wait, which
  the bus is licensed to do at every barrier (D3). A pool slot still pending
  when needed fails the step with `AM_ERROR_CAPACITY`. T5 shows identical
  hashes and identical rows. The rows match after the end-of-run wait, because
  the last line is legitimately still pending at the end.
- **R4 — the closed-record FIFO** holds 4,096 entries in `am_machine_t`
  (131,072 bytes). A full FIFO fails `am_machine_line` with
  `AM_ERROR_CAPACITY`, and no record is dropped. R-DN4 already bounds a step's
  line ends far below this figure.
- **R5 — chipset comparison** — `am_chipset_t` now carries one wiring pointer,
  the open record (`den_rec`). The determinism suites' whole-chipset `memcmp`
  idiom becomes `am_chipset_state_equal`, which compares every byte except
  that pointer. Twenty-two live suites are amended. The frozen R0498 test that
  uses the idiom links the Frozen Reference instead.

## Corrections made during Gate 3 (found by Gate 3's own runs)

- The tick's tail: deleting Denise's slot removed `blt_tick` and `derive_ipl`
  with it. This showed up as an audio-hash shift at field 106 of a title, and
  the tail was restored before any acceptance run.
- The tick stamped `den_hpos` before its argument checks, so a NULL timing
  segfaulted. The stamps now follow the checks.
- The RESET-instruction and machine-reset appends ignored a full record, which
  would have dropped a reset entry silently. Both now raise the overflow flag,
  so the step fails (R-DN1).
- `am_machine_line`'s boundary had two merge paths and a dead block. It now
  has one path: count the boundary's k over the FIFO, wait, merge once, then
  run one barrier per non-reset-only record. The three-title acceptance passed
  on this form.
- The vertical window had two spellings (the bus side's `bpl_vertical_open`
  and `am_den_vertical_open`). The bus side now calls the shared function,
  as D2 and check (6) require.

## The R-DN2 sweep — dispositions

| population | disposition |
|---|---|
| `tests/machine/test_{bitplane_dma,sprite_dma,display_sink,interlace_timing,timing_master_clock,denise_playfield,denise_sprites}.c` | amended where their assertions live: moved fields read from `denise.*` through the continuation, `am_chipset_display_line` replaced by the ring reader, the pre-R0427 prefix `memcmp` anchored on `clxdat` |
| `tests/machine/test_denise_quiescence.c`, `test_denise_trace.c`, `test_denise_collisions.c` | **linked against the Frozen Reference, unchanged — a deviation from R-DN2's letter, recorded.** Their goldens and assertions are the Reference's per-clock CLXDAT (convention C-CX3) and the deferred Denise's internal state, and the trace suite forbids regenerating its goldens from the engine under test. Amending them would mean rewriting their oracles, not their call sites. The new machine's coverage of the same ground is R0518's own suite (T1–T3, T6) and the re-homed structure check. |
| the frozen R0443, R0445 and R0484 single-unit tests | retargeted in CMake to `reference/src/machine` and `reference/include`; files unchanged (§36.2) |
| R0517's frozen `test_line_loop.c` | **replaced** by `tests/host/test_line_loop_serial.c`, an amended copy (T1 and T2 expect the serial, ADR-0066 D6). The `test_line_loop` target builds the copy, and R0517's file is unchanged. |
| the frozen R0505 `test_copper_skip_instant.c` and R0498 `test_audio_output_filter.c` | linked against `aminds_reference`; files unchanged |
| the release host tools `ks_hand5_write_stream.c`, `ks_disk_run.c` and the research tools `run_guest_host.c`, `run_guest_hash.c` | not in CMake; all four verified to build against `reference/` with their own documented flags. They are instruments of frozen releases and of a closed track, and they reproduce on the tree they were written for. |
| `src/hal/rpi4/guest.c` | the diagnostic `color00` print reads `denise.colour[0]` |
| `src/hal/rpi4/main.c`, `mmu.h` | the machine-size assertion and the disk-block offset assertions re-measured (below) |

## NTSC — R-DN5

ADR-0066 D1 says the new machine "refuses the NTSC profile at init". Five live
suites composed NTSC machines: `test_timing_master_clock`, `test_ports`,
`test_disk_drive`, `test_disk_fifo`, `test_interlace_timing`, and
`test_denise_playfield`'s NTSC block. Each NTSC body now sits behind
`AM_R0518_NTSC_ADMITTED` (0), and a check that the refusal happens stands in
its place. The bodies stay in the files, so a Roadmap revision admitting NTSC
restores them by flipping one switch. Residual **R-DN5** is recorded in the
state file with an owner and a trigger.

## The machine's size, re-measured (ADR-0054 D5: predicted, then the compiler)

| change | bytes |
|---|---|
| `am_chipset_t` loses Denise's block (9,320 → 640) | −8,680 |
| `am_bus_t` gains the record state (64 → 152) | +88 |
| `am_denise_t` | +15,696 |
| two line records, 2 × 6,440 | +12,880 |
| the closed-record FIFO, 4,096 × 32 | +131,072 |
| **`am_machine_t`: 1,333,128 → 1,484,184** | **+151,056** |

The disk block in `am_chipset_t` moved down by 88 bytes, because the Denise
registers declared ahead of it left the struct (364 → 276). Its internal layout
is unchanged. All three places that state these figures are updated:
`tests/machine/test_disk_drive.c`, `src/hal/rpi4/main.c` and `mmu.h`.

## Other changes this release needed

- `tests/check_bus_discipline.sh`: `am_denise.c` joined the participant lists
  of checks (2) and (3) (no `am_cpu` reference, no timed accessor). This is
  D5's "the replay reaches only `am_denise_t` and the record", made greppable.
- `verify`'s dependency list now names `test_line_loop`, which R0517 had
  registered in the command list but not among the dependencies, and
  `test_denise_process`.
- `src/hal/rpi4/CMakeLists.txt`: `am_denise.c` added to the image's sources.

## Observed, not changed

- `storage_rpi4` and `writeback_span` fail under a parallel `ctest -j`, because
  they share files with each other. Both pass run serially, which is how
  `verify` runs them. Both predate R0518 and touch no Denise code.
