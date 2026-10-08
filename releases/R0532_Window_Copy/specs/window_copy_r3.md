# R0532 — specification, revision 3 (a separate file; `specs/window_copy.md` revision 2 stays as ratified): the row buffers' 16-byte alignment, the PMU on the bench status line, the tests, and the next board sitting (against ADR-0072 Amendment A2, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Gate 3 (return), 2026-10-08. Draft; nothing committed.

Authority: Manifest v2.1, ADR-0072, **A1 (ratified)**, **A2 (`docs/adr_0072_a2.md`, Proposed, Francesco's)**, the Release Document, this file; revision 2 (`specs/window_copy.md`) governs everything this file does not change. Marks as in A2: [measured] / [read] / [inferred] / [hypothesis] / [unverified]. Every number below is from `docs/adr_0072_a2.md` and its logs `logs/r0532a2_*`.

## 1. Changes (all behind A2)

### 1.1 D1 — alignment (headers only)

`include/aminds/am_denise.h`: `_Alignas(16)` on `colour`, `code`, `spr` of `am_den_row_t` (struct `:63-70`) and on `den_line`, `den_code`, `den_spr` of `am_denise_t` (`:91-93`). `include/aminds/am_present.h:59`: `_Alignas(16)` on `am_pres_row_t.colour`. Comment at each: "R0532 A2.D1: 16-byte aligned so that the board's `memcpy` takes its 16-byte `ldp`/`stp` path; a performance contract, not a semantic one." Resulting sizes [measured]: `am_den_row_t` 3,680 (`colour` 16, `code` 1,840, `spr` 2,752, `flags` 3,664); `am_denise_t` 15,744 (`den_line` 544, `den_code` 4,192, `den_spr` 6,016, `ring` 8,336); `am_machine_t` **1,486,032**; `am_pres_row_t` 1,856 (`colour` 32); `am_present_log_t` **966,704**.

Pins to amend in the same change (each carries "R0532 A2: was 1,486,008" as the earlier ones carried theirs): `src/hal/rpi4/main.c:218` `_Static_assert(sizeof(am_machine_t) == 1486032u ...)` and the history comment at `:210`; `tests/machine/test_disk_drive.c:1405` and `:1417`; `src/hal/rpi4/mmu.h:22` (the figure in its comment). New: `_Static_assert(offsetof(am_den_row_t, colour) % 16 == 0 && ... code ... spr ...)` and `offsetof(am_denise_t, den_line/den_code/den_spr) % 16 == 0` and `offsetof(am_pres_row_t, colour) % 16 == 0`, and `_Alignof(am_machine_t) % 16 == 0`, **in `am_denise.h`/`am_present.h` themselves** (R-ROW-ALIGN) — proposed for Gate 3; not prototyped, the prototype only declares.

### 1.2 D2 — the instrument (HAL only)

`src/hal/rpi4/am_pmu_rpi4.h/.c`: `int am_pmu_rpi4_snapshot(uint64_t *cycles, uint64_t event[AM_PMU_RPI4_COUNTERS]);` — polls, reads `PMCCNTR_EL0` and the six counters, re-reads `PMOVSCLR_EL0` and loops while any overflow flag is set (so a wrap between poll and read is counted before the value is trusted); returns 1 when `begin` succeeded and the cycle counter's `w31` count is 0, else 0. Totals are `counter + (wraps << 32)` (`am_pmu_total`). `src/hal/rpi4/guest.c`, `guest_run_kickstart`: `pmu_ok = am_pmu_rpi4_begin();` before the main `for (;;)`; `if ((steps & 0xFFF) == 0) am_pmu_rpi4_poll();` beside the drain; and in the status block, before `on_status`:

` pmu: inst=<d> cyc=<d> brmis=<d> brpred=<d> l1d=<d> ipc_x100=<n>` (deltas since the previous status line; ` pmu=void` when `begin` failed or `snapshot` returned 0). The status line stays one physical line (ADR-0059 D3). The prototype is `wt-iii`'s patch (`iii.patch`: 3 files, 60 lines; applies unchanged to `d5420e39`, the `r0528-bench` tree). **No model file changes.**

The poll cadence is fixed by the wrap arithmetic: `INST_RETIRED` reaches 2^32 in about 1.33 s at IPC 2.16 and 1.5 GHz (`am_pmu_rpi4.h:27-31`); a poll every 4,096 steps is about 5 ms [inferred: step rate not measured here]. A snapshot's own wrap loop covers the rest.

### 1.3 What is not changed

`freestanding.c` (A1.D4 as ratified), the window, the log, the drain, `fb_on_line`, the exporter, `reference/`, any frozen release's tests except the two size pins above.

## 2. Image checks (Gate 3 repeats on the committed tree)

1. `tools/check_rpi4_boot_image.sh` (toolchain's objdump/nm/readelf): 40 PASS 0 FAIL on `-bench` and `-hash` images of both control and candidate [measured on the prototypes: 40/0 on all seven].
2. `tests/host/image_sweep.sh` on both: no `memcpy` call before `mmu_enable`; clone has 0 `bl` inside [measured on the prototypes].
3. **Tier check, new** (`tests/host/tier_check.sh`, to be written at Gate 3 from the session's `a64.py`/`analyse.py`): for the candidate ELF, the four copies' real addresses (`nm` + `offsetof`) are all 16-aligned for Denise's three (dest and source mod 16 = 0 in every ring/cur combination) and the interpreted instruction count of `memcpy.isra.0` for each is **at most 500 / 260 / 260** (measured 486 / 258 / 258); the log's copy is at most 900 (measured 881). If an LTO change inlines the copies the check reports "inlined" and requires the region count instead. This is the check that keeps D1 from being silently undone (R-ROW-ALIGN).
4. Handler diff, recorded not gated: the number of `handle_*` functions that differ between control and candidate (101 on the prototypes).

## 3. Host tests of the candidate [measured on the scratch tree D1 + D2]

T-PICT-W (`tests/host/pict_window_run.sh`, base = HEAD tree, changed = D1+D2 tree): State of the Art 12,800 flips `4be2baf2c4716c47`, Capricorn One 11,265 `864df0cdceb7dd1d`, Workbench 1.3 6,000 `94c8e9d2640d11e7`; **0 differing flips, 0 differing rows**; markers = fields_closed (`logs/r0532a2_pict_window.log`). `verify`, T-WIN, T-MEMCPY and the rest: see A2 *Verification*. Gate 3 additionally runs T-DIFF (R0528's `diff_titles.sh`) and the Oracle (ε = 0) at Gate 4 as for A1.

## 4. Mutants (Gate 3 to build; each must be killed by the tier check or the asserts)

| mutant | killed by |
|---|---|
| A-1 remove `_Alignas(16)` from `den_line` | tier check (Denise `colour` copy leaves the 16-byte path: ≥ 1,000 instr) and the new `offsetof` assert |
| A-2 remove it from `am_pres_row_t.colour` | tier check (log copy ≥ 1,500) and the assert |
| A-3 `_Alignas(8)` instead of 16 on the five | tier check; asserts |
| A-4 stale size pin left at 1,486,008 | the existing `_Static_assert` and `test_disk_drive` |
| A-5 `snapshot` without the re-read loop | host unit on `am_pmu_total`'s consumer is not possible (registers); killed by review and by the sitting's `w31`/IPC validity clauses (spec §6 V3) — declared as not killable on the host |

## 5. Sitting kernels (built at Gate 3 from the committed tree; paths, bytes and sha256 recorded then, never from the prototypes)

| | kernel | what it is |
|---|---|---|
| **C** | `r0532-ctl` | HEAD + D2: A1's tiered `memcpy`, the window, the instrument. **The control.** |
| **K** | `r0532-bench` (A2) | HEAD + D1 + D2. **The candidate.** `git diff --stat C K -- src include` must show only the D1 headers, the pins and the new asserts. |
| **R** (optional) | `r0528-ins` | the `r0528-bench` tree (`d5420e39`) + D2: the original R-PRES-COPY control with the instrument. |

Prototype identities, **indicative only**: `ctl` = scratch `iii` `kernel8.img` 893,484 bytes sha256 `4003145334ae…`; `K` = scratch `cand` 891,420 bytes `7b85c39bfc0e…`; `R` = scratch `r28ins` 894,092 bytes `a0c90416611b…`. Handler diff [measured]: K against C **101**; R against C 104; R against `r0528-bench` 132.

## 6. The next board sitting (Francesco's; about 15 minutes; the run sheet in Italian is written at Gate 4 from this section)

**Standing preconditions, each with its gesture** (as `NEXT_BENCH_SITTING.md` states them, last 2026-10-08): Pico GP0 (pin 1) to Pi GPIO15 (pin 10); common grounds — Pico pin 3, Pi pin 6 and the adapter's ground (without them the keyboard link has no reference and the console shows garbage); the adapter's RX on the Pi's GPIO14 (pin 8); the Pi from its own supply, the Pico from the Pi; **keyboard plugged into the Pico before power**; each capture opened **before** power-on and kept open through power-off: `stty -F /dev/ttyUSB0 115200 raw -echo` then `cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0532_<name>.log` (a different name each time: the 2026-10-08 capture `r0532_A2.log` was overwritten by an empty session). **The card, once, before Part 1:** `/aminds/disks/` holds exactly `State of the Art (Spaceballs).adf` (the name the `-bench` kernels are built with) and, if he wishes, nothing else that is not a copy — every other `.adf` moved into a subfolder first (folders are ignored); no disk of his can be touched. **Between parts:** (1) power off; (2) card out; (3) on the PC copy the next `kernel8.img` over the boot partition's; (4) card back; (5) open the next capture, then power on. The banner is read first: a wrong banner stops the part.

- **Part 1 — C (`r0532-ctl`), `r0532_S1.log`:** *State of the Art* from power-on, **2 minutes**, hands off. He looks and listens (tearing, the horizontal lines he saw on 2026-10-08, audio gaps).
- **Part 2 — K (`r0532-bench`), `r0532_S2.log`:** the same.
- **Part 3 (optional, +3 minutes) — R (`r0528-ins`), `r0532_S3.log`:** the same.
- **Build provenance in the run sheet:** each image's commit and `git diff --stat C K -- src include` (K against C: D1 only), each sha256.

**What is read, by me, from the captures (same `t=`, status lines 5 s apart, `t` = 5 to 120):** `ratio`; `pmu:` `inst`, `cyc`, `brmis`, `brpred`, `ipc_x100`; `max_step_cck` and `late` (the model's work, equal in every window if the machines are equal); `throttled`; `pres_inline`.

**The pass rule, written before the sitting** (steady state: windows with `t` ≥ 65, as in A2's Part A; N = the number of such windows common to the parts):

- **V — validity first, else the part is void and repeated:** banners right; `max_step_cck` and `late` equal across parts at every `t` within the 1-point spread seen between `r0528_P2.log` and `r0532_A1.log` (it was 0 or 1); no `pmu=void`; `throttled=0x0`; IPC between 1.5 and 2.5 (R0460 §1 saw 1.91 to 2.04); temperature recorded (the 2026-10-08 A2 ran 6 degrees warmer: it is recorded, not corrected).
- **P1 — the copy is gone (instructions):** let `dI` = mean over steady-state windows of `inst`(C) − `inst`(K). The prediction is 1.70 × 10^9 per window (21,700 instructions × 78,250 lines a window [inferred]). **P1 holds if `dI` is within 1.0 and 2.4 × 10^9.** Outside: the model of the copy is wrong → back to Gate 3, regardless of `ratio`.
- **P2 — the time:** `ratio`(K) at or above `ratio`(C) by **more than 1 point** at steady state (the spread of the control against its own repeat is at most 1 point). If P1 holds and P2 holds → R-PRES-COPY's remedy works; Part 3, if run, is read for completeness (R's `ratio` is compared with K's by the same rule).
- **P3 — attribution if P1 holds and P2 fails:** compare the mispredict share `brmis/brpred` of C and K. If they differ by **0.2 percentage points or more** (R0460: 0.234 % against 0.744 % for a 6 % effect) **or** `ipc_x100` differs by 0.10 or more, the shortfall is **layout state** [R0460's mechanism, a supported hypothesis], R0532 is **not** returned to Gate 3 for it; the sitting records R-LAYOUT-LOTTERY with both numbers and K ships with the finding. If they differ by less, the shortfall is unexplained by either counter → Gate 3, with the counters in the record.
- **P4 — nothing new to see or hear:** against Part 1: no artefact he does not already report; `pres_inline = 0`; `aw:`, `fifo_empty_drains` no worse.
- **Not decided here:** a `ratio` above `r0528-bench` by the old criterion (R-PRES-COPY's closing text) is read from Part 3 if run, otherwise from the archive logs (`r0532_A1.log`), with the unlike-image caveat.

**Not covered:** the board has not run the instrument in this stage ([unverified]); the first window after `begin` includes the stage's warm-up. `r0532-hash` (`tools/board_compare.sh`) and `r0532-wb` (write and reboot) are not repeated: A2 touches no value, but because the row structs' layout moves, **Gate 4 reruns the host Oracle at ε = 0 and T-DIFF**, and the hash image is rebuilt and sat once if Francesco wants the barrier hash seen equal on the board (his call; recommendation: yes, five minutes, it is the only proof that the board's own struct layout produces the same state).
