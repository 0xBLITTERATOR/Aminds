# SPEC - R0546 *Flip Core* (Gate 3's specification; Gate 1 draft, revision 2)

**Status:** Gate 1 revision 2, 2026-10-15, Sonnet 5.5 (`claude-sonnet-5-5`), after Gate 2 attempt 1 (FAIL, `docs/gate2_review_attempt1.md`); Gates 2-3 on **Opus** (Francesco's Q10). **Non-normative where ADR-0084 disagrees: the ADR wins** (Manifest 11.1 order). Nothing here is implemented; nothing is applied to any other document until ADR-0084 is ratified. "A84 Dn" is a decision of `docs/adr_0084.md`; "PROTO" is `docs/prototype/`; "G0 n" is `docs/gate0_research.md`; "G2 x" a finding of the Gate 2 review. **Nothing goes in `src/machine`, `include/` or `reference/`; if something must, Gate 3 stops and says so (SPEC 12.1).** This release's NEW tests go in this release's own `tests/` (CLAUDE.md, Francesco 2026-09-22); an older release's assertion is amended where it lives only because a ratified rule changed (SPEC 12.3).

## 1. Scope, order, and the evidence per part

### 1.1 What is built

**Part A** (the protocol, the worker, the instrument, the calibration image; ends at **sitting (a)**, a measurement, nothing judged): the cell/buffer header and its host tests; the options and refusals; the worker, its checker and the mailbox handover; the core-0 side (the buffers, publication, the status block, the health move) with the cut at the governor's old place; the calibration image and its reading scripts. **Part B** (after the numbers are fixed, D11; ends at **sitting (b)**, judged): the numbers applied; the cut at the marker; the amended frozen assertions; the product image and the rule script; the run sheet; the recipes for the acceptance boots. **R0510-B's dormant code is not touched** (A84 D8.6). One release, one branch **`r0546-gate3`** based on `main`'s `62c53946`; the project directory stays on `main`.

### 1.2 What is not

Presentation's drain, draw and audio sink on a core (E-PRES-FULL unfired, A84 D14); Paula's output and the HAL halves; the GIC and any interrupt; any display-hardware register (BLOCKING, A84 Context 3); a fixed-lag queue (R-FLIP-CADENCE, unless A-Q4 (c)); core 2 doing the clean; the event stream; the deletion of R0510-B's dormant code (A84 D8.6); the Roadmap and the Manifest; **any file under `src/machine`, `include/`, `reference/`**.

### 1.3 The commit order (every commit keeps `verify` green: a test whose text pins the old shape is amended in the commit that changes the shape - R0541's Gate 4 recorded four that were not)

| commit | content | the proof it brings |
|---|---|---|
| **A1** | `src/hal/rpi4/smp_flip_cells.h` (header-only protocol, no board code); `tests/host/` of this release: the stateful explorer, the threads test, the timed model, the mutant runner (SPEC 3) | SPEC 3.5 results on the host; no image changes (nothing includes the header yet) |
| **A2** | the three options, macros `AM_CORES_FLIP*`, refusals, banner tokens, witnesses (SPEC 2); the **fourth declared-hunk layer** for `CMakeLists.txt`; `check_cores_options.sh`, `check_cores_default.sh` amended; `tests/r0542_frozen_view.py` pin | the 32-configuration matrix extended; every OFF image byte-identical to `62c53946` (SPEC 12.2) |
| **A3** | `smp_flip_worker.S`, `smp_flip_ctx.[ch]`, `smp_flip_worker_main.c`, the `smp_idle` branch; `tests/check_flip_worker.sh` + `tests/flip_worker_scan.py` with `--selftest` | SPEC 8 on a linked image; `check_den_worker.sh` unchanged and passing on it |
| **A4** | the core-0 side under `AM_CORES_FLIP`: `am_fb_rpi4.[ch]` (N buffers, draw index, closing list, publication), `main.c` (the descriptor fill before the release, the handover, the guard, the health move, the status block, the cut at the governor, **the three dormant call sites under `#ifndef AM_CORES_FLIP`**), the stat cell; `tests/check_flip_log_grammar.sh`; `tests/check_flip_mbox.sh` | SPEC 4, 6, 7; OFF identity re-proved; the checks of SPEC 13.1 |
| **A5** | the calibration image (SPEC 9), `flip_cal_reading.py` + second reader; run sheet (a) (Italian) | the host build of the stage; the reading scripts' selftests on a synthetic capture; **STOP: hand off to Francesco for sitting (a)** |
| **A6** (conditional) | the refinement image of SPEC 9.5, only if A84 D10's refinement rule asks for it | as A5; **STOP: hand off for sitting (a2)** |
| **B1** | ADR-0084 annotation A-1 (the numbers) and the constants it fixes | the annotation quotes the table and the rules of D11 |
| **B2** | the cut (`AM_CORES_FLIP_CUT`): `fb_on_frame`'s hook, `ks_cut`, `mix`, the governor's reduced work | SPEC 6 tests; R16-R18 pins amended in this commit (SPEC 12.3) |
| **B3** | `flip_sitting_rule.py` + Perl second reader + `--selftest` + mutants; `build_flip_images.sh`; the declared list for the machine check (SPEC 12.4); run sheet (b) (Italian) | SPEC 11; **STOP: hand off to Francesco for sitting (b)** |

### 1.4 Evidence the Gate 3 report brings

The commit list with each commit's `verify` result; the SPEC 3.5 explorer table; the linked-ELF scans (F1-F10 and W1-W9); the OFF-identity table; the empty diff of SPEC 12.1; the grammar checkers on every committed old capture (they must still pass) and on a synthetic ON capture; the reading scripts' selftests.

## 2. Files, options, refusals, banner

### 2.1 Files (new unless marked)

`src/hal/rpi4/`: `smp_flip_cells.h`, `smp_flip_worker.S`, `smp_flip_worker_main.c`, `smp_flip_ctx.h`, `smp_flip_ctx.c`, `flip_cal.c` (the calibration stage, core 0), `flip_cal.h` (A5); edited: `am_fb_rpi4.c`, `am_fb_rpi4.h`, `main.c`, `smp_entry.S` (one branch), `smp_layout.h` (the `FCTX_*` offset under `AM_CORES_FLIP`, as `CTX_*` is under `AM_CORES`), `CMakeLists.txt`. `tests/`: `check_flip_worker.sh`, `flip_worker_scan.py`, `check_flip_log_grammar.sh`, `check_flip_mbox.sh`; edited by annotation: `check_component_observation.sh`, `check_cores_default.sh`, `check_cores_options.sh`, `r0542_frozen_view.py`. This release's `tests/host/`: `flip_cells_explore.c` (+ `ctxsw.h`), `flip_cells_threads.c`, `flip_cells_timed.py`, `run_flip_cells_tests.sh`, `mutate_flip_cells.sh`, `flip_cal_reading.py`, `flip_cal_reading_2.sh` (Perl), `flip_sitting_rule.py`, `flip_sitting_rule_2.sh` (Perl), `mutate_flip_rules.sh`, `declared/src__hal__rpi4__CMakeLists.txt.patch`; `tests/target/`: `build_flip_images.sh`, `declared_hal_files_r0546.txt`, `run_sheet_a.md`, `run_sheet_b.md`. Not touched: everything under `src/machine`, `include/`, `reference/`, `third_party/`, `tools/`, **R0544's two tools and its recipe unless A-Q5 (a)** (SPEC 12.4), and R0510-B's dormant functions (their call sites only, under `#ifndef AM_CORES_FLIP`).

### 2.2 Options and macros

| option | macro | meaning |
|---|---|---|
| `AMINDS_FLIP_CORE` | `AM_CORES_FLIP` | the worker, the cells, the N buffers, the core-0 publication; default OFF through Gate 3 (A84 D8.4), computed at the freeze (A84 D8.5) |
| `AMINDS_FLIP_CUT` | `AM_CORES_FLIP_CUT` | the buffer switch at the field marker (A84 D6) |
| `AMINDS_FLIP_CAL` | `AM_CORES_FLIP_CAL` | the calibration image (A84 D9); no machine; needs `AMINDS_FLIP_CORE` |

`add_compile_definitions(AM_CORES_FLIP=1)` and the sources are added inside `if(AMINDS_FLIP_CORE)` in the `AMINDS_SMP_CORES` source block and, for `AMINDS_FLIP_CAL`, in a block of its own that adds `smp_flip_*`, `flip_cal.c` and the bring-up path without `board_cores.c` or `am_cores.c`. `smp_flip_worker_main.c` gets `COMPILE_OPTIONS "-fno-lto"` (PROTO P3). **The macro names begin `AM_CORES`** (A84 D8.1; `docs/prototype/p3_frozen_view_name.out`). `AMINDS_FLIP_NBUF` (the compile constant of A84 D4.1, 4 or 5) is set by annotation A-1; Part A's Kickstart builds use 5.

### 2.3 Refusals (numbered after ADR-0081 D6.2's thirteen; each `message(FATAL_ERROR "R0546: ... Type -D...")`, one line, the remedy last)

(14) `AMINDS_FLIP_CORE` needs `AMINDS_SMP`; (15) `AMINDS_FLIP_CORE` needs `AMINDS_SMP_CORES` or `AMINDS_FLIP_CAL`; (16) `AMINDS_FLIP_CORE` with any of `AMINDS_BOARD_HASH`, `AMINDS_CORES_K`, `AMINDS_CORES_FORCE_WAIT`, `AMINDS_SMP_BARRIER`, `AMINDS_SMP_FAULT_TEST`, `AMINDS_SUBSTRATE_PROBE`, `AMINDS_ENGINE_PROFILE`, `AMINDS_BRINGUP_STAGES`, `AMINDS_NO_MUSIC`, `AMINDS_VSYNC_ALIGN` (ten separate refusals, so each message names its option); (17) `AMINDS_FLIP_CUT` needs `AMINDS_FLIP_CORE`; (18) `AMINDS_FLIP_CUT` needs `AMINDS_KICKSTART_ROM`; (19) `AMINDS_FLIP_CUT` with `AMINDS_FLIP_CAL`; (20) `AMINDS_FLIP_CAL` needs `AMINDS_FLIP_CORE` and refuses `AMINDS_KICKSTART_ROM`, `AMINDS_SMP_CORES` and `AMINDS_BOARD_HASH`. **Refusal (13) (`AMINDS_SMP_CORES` with `AMINDS_VSYNC_ALIGN`) stays.** `check_cores_options.sh` gains a row per refusal (rc 1 and the message) and the 32-configuration matrix of `check_cores_default.sh` is extended by the new options' rows (OFF in every row but the shipped one, which is OFF until the freeze). **The computed default (A84 D8.5)** is `AMINDS_FLIP_CORE` ON iff `AMINDS_SMP_CORES` is computed ON and none of the options in (16) and `AMINDS_FLIP_CAL` is ON; the matrix gains a row per refusal option showing the computed value OFF there (G2 C7).

### 2.4 Banner and witnesses

The banner gains ` flip-core=on`, ` flip-cut=on` and ` flip-cal=on` (after ` smp-cores=on`'s place, absent when off); the configure line `R0546 flip: <core>, cut: <cut>, cal: <cal>`; `build_flip_images.sh` checks both for every image that must have them and their absence for every image that must not, in a **fresh named directory** (ADR-0082 D2). The calibration recipe: `-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON` (G2 N2).

## 3. The cells and the buffer protocol

### 3.1 The header `smp_flip_cells.h`

Header-only; `<stdint.h>` and `<stdatomic.h>`; no board code. The prototype's `docs/prototype/fc_cells.h` (revision 2) and the block of `smp_flip_cells.h` are its shape; Gate 3 writes the real one. `FC_YIELD()` is `((void)0)` on the board; the host tests define it as a switch point. `FC_MAXBUF` is 5. API (all `static inline`):

| function | caller | accesses (in order) |
|---|---|---|
| `fc0_cut(c, P, B)` | core 0, at the cut | acquire-load `B->back`; reads its own `P->slot_idx`; the reserved range is `(uint32_t)c->head - tail` (modulo 2^32); local only; returns 1 if a new D was taken and the finished one is now `closing`, 0 if none was free (`cdrop`) |
| `fc0_publish(c, P, stamp)` | core 0, after the drain and the clean | per closing buffer: plain stores of the slot, then release-store `P->head` |
| `fc2_take_read(s, P)` | core 2 | acquire-load `P->head`; plain load of the newest slot; local `tail`, `busy` |
| `fc2_commit(s, B)` | core 2 | release-store `B->back = ((uint32_t)tail << 32) | busy` |
| `fc2_take(s, P, B)` | core 2 | `fc2_take_read` then `fc2_commit` |
| `fc2_release(s, B, idx)` | core 2 | clear the bit; `fc2_commit` (hold rule H0) |
| `fc2_hold(s, idx, until)` | core 2 | local: the buffer joins the hold list with its release time (hold rule H1: `t_reply + P + m`) |
| `fc2_release_due(s, B, now)` | core 2 | release every hold with `until <= now` in one `fc2_commit`; returns the number released |
| `fc2_next_due(s)` | core 2 | the earliest `until`, or `UINT64_MAX` |

### 3.2 The block (`fc_shared_t`), each cell a 128-byte-aligned multiple of 128 bytes, one writer (ADR-0079 D2.3, ADR-0075 D5 as A84 D4.2 extends it)

`pub` @0 (writer core 0; reader core 2): `_Atomic uint64_t head`; `uint32_t slot_idx[8]`; `uint64_t slot_t[8]` (the publication's counter stamp). `back` @128 (writer core 2; reader core 0): `_Atomic uint64_t back` = `(tail32 << 32) | busy_mask`. `ctl` @256 (writer core 0 before `start`, then `start`, `stop`; reader core 2): `_Atomic uint64_t start, stop`; `uint32_t nbuf, height, hold_mode, hold_margin_us, mode, health_ms, reanchor0, reanchor_every, h_guard_us, l_late_us`; `uint64_t pitch_bytes`. `stat` @384 (writer core 2; reader core 0): a seqlock around the counters and window statistics of A84 D7.1, the health reading and `ack`; **several lines long, a multiple of 128 bytes, no other object on them**; the writer's sequence word is incremented by a plain load and a plain store (ADR-0081 D4 rule 7: no `seq++` on an `_Atomic`, G2 N3). `_Static_assert`s tie `offsetof` of `ctl`/`stat` to the macros `smp_flip_worker.S` uses (`FW_CTL_OFF` = 256) and the size of `stat` to its spacing.

### 3.3 Initial state and the draw index

At `am_fb_rpi4_init` buffer 0 is on the screen (y = 0, zeroed); `fc_start` publishes `back = pack(0, 0b00001)` **before** `ctl.start`; core 0's D = 1. `fb_on_line` draws at `base + draw_idx x height x pitch` (under `AM_CORES_FLIP`; the existing `back_parity` path is untouched by the other images). `gov_prime` and `ks_kbrst_prime` do not touch `draw_idx` (the invariant `back_parity == last_flip_parity ^ 1` is replaced by "D is none of busy, reserved, closing").

### 3.4 Memory

N x 1,310,720 bytes (up to 5 x 1,310,720 = 6,553,600) in the firmware's allocation (not `.bss`); `am_fb_rpi4_init` zeroes and cleans all N (the existing byte loop and `fb_clean_lines`, over `N x height`). The `.bss` of the cells and `fw_mbox`: under 1 KiB.

### 3.5 The host tests of the protocol (A1; `run_flip_cells_tests.sh`)

| test | what | pass |
|---|---|---|
| **T-EXPLORE** | the stateful explorer of PROTO P1 (`p1_explore.c`) over the real header: four fibers (core 0 drawing across the cut; core 2 with its reply of any lateness and its holds released at expiry; the display's clock; the firmware's processing), `FC_YIELD` between every two shared accesses, the invariants M1-M5 after every step, a state hash over the world, the registers and the live stack, no state explored twice | **exhaustive over the reachable abstract states of the bound** (Q = 2 ticks a period): N = 4 at 5 fields x 4 targets and N = 5 at 6 fields x 5 targets; for (hold, model) in (H1, latched at either tick), (H1, at once), (H0, at once): **0 violating runs**, PROTO's counts being the expected figures (4,840,574 states for N = 5, H1, latched, tick 1; 339,677 for N = 4); **and `reuse_states` > 0 and `cdrop_states` > 0 in each run** (the run must have re-drawn into a published buffer: Gate 2 C1; a run with `reuse_states` = 0 FAILS the test whatever else it reports); N = 3 at 5 x 4 also clean |
| **T-SENSE** | the same explorer, same bounds, on the **unsafe configuration (H0 under a latched offset)** and on each killed mutant of T-MUT | **violating runs > 0, exhaustively**, for N = 4 and N = 5 (a test whose unsafe configuration reports 0 FAILS: the bound would be vacuous) |
| **T-RANDOM** | the same explorer, 5,000,000 random schedules of 8 fields x 8 targets, three ticks a period, fixed seed 7 | 0 violations for the safe configurations; > 0 for the unsafe ones and the killed mutants |
| **T-THREADS** | three real threads, 20,000 fields, acquire/release only, a slow reply in the mix; once under `-fsanitize=thread` | 0 violations on the safe configurations, > 0 on H0 under a latched offset; 0 ThreadSanitizer reports |
| **T-TIMED** | the time-driven model of PROTO P1b (`p1_timed.py`), with the hold as specified, issue jitter, publication jitter, a publication delay and bursts | structural: no unsafe event under H1 for any round trip; unsafe events > 0 under H0 with a latched offset and under the issue-anchored hold released at expiry for a round trip of 2 ms or more (rev 1's defect, kept as a regression so that it cannot be argued back in); `cdrop` of PROTO table E reproduced to the figure |
| **T-MUT** (`mutate_flip_cells.sh`) | the mutants of the table below, each applied to a copy of the header | each "killed" mutant is found by T-SENSE and T-RANDOM; the stated equivalent mutant is run and **reported as surviving, not hidden** |

Mutants: `MUT_SPLIT_WORD` (`back` as two words, tail stored before busy) killed; `MUT_NO_UNCONSUMED` (the cut ignores slots in [tail, head)) killed; `MUT_REL_ALL` (every hold released whenever core 2 looks) killed; `MUT_REL_EARLY` (a hold released one tick early) killed; `MUT_HOLD_ISSUE` (the hold anchored at the issue, not the reply: rev 1's defect) killed; the unsafe configuration `H0` with the latched model killed; `MUT_ACQ_RELAXED` (the `head` load relaxed) expected to be reported by T-THREADS under ThreadSanitizer (**not run at Gate 1**; Gate 3 runs it and reports the result, whatever it is); `MUT_BUSY_LATE` (request before the reservation) **equivalent: survives**, documented (A84 D4.8). **Run time:** the whole exhaustive matrix and the random runs took 2 minutes 7 seconds on four cores [measured, PROTO]; whether they join `verify` is **unsettled** (SPEC 14): by default they are run by `run_flip_cells_tests.sh` and reported at Gate 4, and root `CMakeLists.txt` stays untouched.

## 4. The worker, the mailbox transport, the handover, the health query

### 4.1 `smp_flip_worker.S` (shape: `docs/prototype/smp_flip_worker.S`)

Entered from `smp_idle` on core 2 with x26 (late area) and x22 (stack index): paint the slice above the canary with `SMP_STK_PATTERN` (as `smp_den_worker.S` does), `adrp x9, g_flip_ctx`, then the wait, **reloading the descriptor on every pass and never dereferencing zero (G2 C2)**: `fw_wait: ldr x19, [x9] ; cbz x19, pause ; add x2, x19, #FW_CTL_OFF ; ldar x1, [x2] ; cbnz x1, fw_run ; pause: yield ; b fw_wait`, then `mov x0, x19 ; bl smp_flip_worker_main`, then `fw_idle: yield ; b fw_idle`. No exclusive, no `wfe`, one `bl`. **`g_flip_ctx` is filled in `kernel_main` immediately before `smp_rpi4_release_all`, by `g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;` (address-of only), in the Kickstart image and in the calibration image** (ADR-0081 D2.4's rule); `fc_start` fills no descriptor. A check (`check_flip_mbox.sh` M6) requires the assignment to precede the release in both paths.

### 4.2 `smp_flip_worker_main` (state machine; times in counter ticks, `freq` = `cntfrq_el0`)

1. **Configure** from `ctl` (acquire after `start`); state initialised field by field (no struct initialiser: it builds a `memset`, which F4 refuses). **Anchor** (A84 D5.2): 12 tag calls (`fw_tag_vsync`, tag `0x0004800E`, value 0), return instants `r[1..12]`; refuse if any response word is not `0x80000000` or `P0 = (r[12]-r[2])/10` is outside `[19.5, 20.5]` ms in ticks; set `stat.state = ANCHORED`; `T = r[12] + P + phi`.
2. **Loop** until `ctl.stop`: spin on `fw_now()` to `T` (`isb; mrs cntpct_el0`); **on the way, whenever `fc2_next_due(&s2) <= now`, `fc2_release_due`** (holds are released at expiry, between targets); at `T`: `fc2_release_due`, `fc2_take`; if a buffer: `t_issue = fw_now()`, record `fskew = t_issue - T`, `late` (`fskew > L_late`) and `early`, post `fw_set_offset(idx x height)` (tag `0x00048009`; check the echoed y), **`t_reply = fw_now()`**, record `frt = t_reply - t_issue`, `fage = t_issue - slot_t`, `fph = (slot_t - T_prev) mod P`; **the old S: `hold_mode` 0 -> `fc2_release(old)` at once; 1 -> `fc2_hold(old, t_reply + P + m)`**; `fl++`; if none: `frep++`; `T += P`. In `mode=CAL` the "take" is replaced by the step program of SPEC 9.2.
3. **Re-anchor** (A84 D5.3) in a period with at least 4 ms to its next target: one blocking tag call at `T_k + 2 ms`; `fanc = predicted - observed`; `P = (r_n - r[12]) / n_periods`; `fsync++`; a period outside the gate is not used (`WARNING flip-anchor` once), three in a row set the refusal word; if `phi < 0` and the period's target is past, `fskip++`. Fields `n_1`, `4 n_1`, `12 n_1`, every `12 n_1`.
4. **Health** every `health_ms`, only when the next target is more than `h_guard_us` away: `fw_health()` (tags `0x00030006`, `0x00030046` in one message), the call timed (`hrt`), `{temp, thr, t_read}` into the stat cell.
5. **Window statistics** every 5 s of the counter (product) or per step (calibration): the exact minimum and maximum of `fskew` and `frt`, p50/p99 of each by a 4 us histogram over [-200, +1,000) us (a fixed array in the unit's `.bss`, written only by core 2; values outside the histogram counted in the end bins and the exact extremes kept apart), maxima of `fage`, `fanc`, `fL`, minimum and maximum of `hrt`, p5/p50/p95 of `fph` by a 100 us histogram over [0, 20,000); published under the seqlock with a window number.
6. **Stop**: store `stat.ack` (release) and return.

Nothing in the loop prints, allocates, takes a lock or reads anything core 0 writes except `pub.head` and its slots, `ctl`.

### 4.3 The mailbox transport `fw_mbox_call` and the handover

`fw_mbox_call` is `noinline`, in the unit, with `static volatile uint32_t fw_mbox[36] __attribute__((aligned(16)))`: the sequence of `am_fb_rpi4.c`'s `mbox_call` without the wait hook (`docs/prototype/smp_flip_worker_main.c`). `fc_start()` (core 0, `main.c`): fill `ctl` and `back`, set `g_fb_mbox_closed = 1`, release-store `ctl.start`. Core 0's `mbox_call` begins `if (g_fb_mbox_closed) { uart0_puts("WARNING flip-mbox: core 0 call after the handover\n"); return 0; }` (printed once).

### 4.4 `tests/check_flip_mbox.sh` (the closed-world check; reads the sources, no toolchain)

M1 the set of functions of `am_fb_rpi4.c` that reach `mbox_call` equals the nine of PROTO P2; M2 outside it, the callers of those functions are exactly the functions of `p2_mbox_owner.out` (an added caller fails); M3 in `main.c`, `gov_present_gated`, `ks_on_status` and the R0510-B trio are the only run-phase callers, and **under `AM_CORES_FLIP` none of them calls the flip, the health query or the vsync tag** (the flip and the health query are `#ifndef AM_CORES_FLIP` or replaced by cell reads; the trio's call sites - `vs_calibrate` in `ks_on_start`, `vs_poll` in `gov_field_at` and `ks_drain` - are under `#ifndef AM_CORES_FLIP`); M4 `ks_on_start` calls `fc_start` after `ks_storage_load` and after every other call that reaches the mailbox; M5 `mbox_call` tests `g_fb_mbox_closed` first; M6 the descriptor assignment precedes `smp_rpi4_release_all` in the Kickstart path and in the calibration path. Mutants (a new caller; M4 order swapped; the guard removed; `vs_poll` left under the flip; the descriptor filled after the release) each fail their own row.

## 5. The schedule, as arithmetic

Ticks: `freq` = 54,000,000; `P` = 1,080,000 (20 ms). Anchor error of `P0`: `(2 us + 2 us) / 10 = 0.4 us` per period [computed, assuming a 2 us return jitter], so the drift before the first re-anchor is `0.4 us x n_1` in the worst case; with `n_1 = floor(b / 1.6 us)` that is at most `b/4` (A84 D5.3); `b < 160 us` makes `n_1 < 100` and is S3. A long baseline of `n` periods divides the same 4 us by `n`. `fanc` is the signed difference in microseconds. `T_m = r12 + m x P + phi` with `phi` in microseconds converted by `freq / 1,000,000` (54 ticks per us). **No display-timing figure appears in this section**: the blank's width, if it matters, is *U*, measured (A84 D11).

## 6. The cut, `mix`, and the governor (Part A: governor placement; Part B: the marker)

### 6.1 `am_fb_rpi4.[ch]` (all under `AM_CORES_FLIP`)

`am_fb_rpi4_t` gains `draw_idx`, `nbuf`, `closing[5]`, `nclosing`, `rows_after_marker[5]`, `cut_hook`, `cut_ctx`. `am_fb_rpi4_init` requests `nbuf x 512` rows and sets `nbuf` from the grant (`nbuf = granted_virt_h / height`, capped at the compile constant; below 4: the refusal of A84 D4.1). `fb_on_line` draws at `draw_idx` and increments `rows_after_marker[draw_idx]` per window row drawn. `fb_on_frame` keeps its hash tap, zeroes `rows_after_marker[draw_idx]` and, under `AM_CORES_FLIP_CUT`, calls `fb->cut_hook(fb->cut_ctx)` if set. `am_fb_rpi4_set_cut_hook(fb, fn, ctx)` is the one new public function with the flip-core accessors (`am_fb_rpi4_fc_start`, `am_fb_rpi4_fc_publish_closing`).

### 6.2 `main.c`

`ks_cut(ctx)` (under `AM_CORES_FLIP_CUT`; **not** named `ks_on_frame`): `lace = g_pres_log.field_lace`, `lof = g_pres_log.field_lof`; `am_fb_rpi4_set_field(&g_fb, lace, lof)`; `if (!lace || lof) (void)fc0_cut(...)` with `cdrop`/`cuts` counters. Non-blocking, no print, no clean, no write to any machine object (A84 D6.2); it is installed by `am_fb_rpi4_set_cut_hook` where `g_fb_sink` is made (the assignment form `g_fb_sink = am_fb_rpi4_sink(&g_fb);` of R16 (g) (ii) is unchanged).
`gov_present_gated(lace_in, lof_in)` under `AM_CORES_FLIP`: **without the cut** it performs the cut itself (`rows_after_marker[draw_idx] > 0` -> `mix++`), cleans the closing buffers with the audio hook and publishes; **with the cut** it does not call `set_field`, does not toggle, only cleans and publishes the closing buffers (`mix` counted at publication from the closing buffer's own counter). The lace gating `!lace || lof` is kept exactly. `ks_on_status` prints the block of SPEC 7 and, in place of `am_fb_rpi4_query_health`, the stat cell's reading with its age.

### 6.3 Tests (host where possible) - T-CUT (G2 C10: the expected values are structural)

A host build of `fb_on_line`/`fb_on_frame` and the cut over a host framebuffer, as ADR-0072's T-PICT does for the old form; only the code under `AM_CORES_FLIP*`; the three titles' recorded fields (the exporter's stream, no machine change). **Oracles, independent of the code under test:** an independent counter over the exporter's stream computes, for each field, whether the step that delivered it also delivered window rows of the next field (the wrap-spanning steps).
- **Cut on:** every published buffer holds window rows of **exactly one field** (checked row by row against the exporter's field tags) - T2 absent, structurally; and `mix` = 0. *(`mix` = 0 here is a consequence of the code path, A84 D6.4: the test that T2 is absent is the row check.)*
- **Cut off:** `mix` equals the independent counter - **1,074 on *State of the Art*'s 12,800 fields** (ADR-0072 Context 12), not the 1,029 frames whose content differs from Form C (rows equal in consecutive fields hide the other 45) - and 0 on the other two titles.
- **The per-flip hash chain:** with the cut off **and `nbuf` = 2 (a test-build parameter)** the chain equals HEAD's Form H chain; with `nbuf` of 4 or 5 and the cut off the stale band of a frame comes from a buffer last drawn three or four flips earlier, not two, so the chain differs by construction and is not compared; with the cut on it is compared with the coherent Form C chain (the 1,029 differing frames of *State of the Art* become 0).
Mutants: the cut ignores `lace/lof`; the cut runs without the gating; `set_field` after the rows; the closing buffer drawn into. This is a host test of HAL code only (no `src/machine` change).

## 7. The instrument

### 7.1 The block (A84 D7.1), one physical line, in the place of ` vs: off` **in flip-core images only**

`' flip: ' ( 'refused' | 'torn' | 'on n=' D ' cut=' [01] ' mode=' ( 'O1' | 'O2' | 'unk' ) ' phi=' S ' hold=' ( 'H0' | 'H1' ) ' m=' D ' fl=' D ' fp=' D ' cdrop=' D ' fdrop=' D ' frep=' D ' fskip=' D ' fage=' D '/' D ' fph=' D '/' D '/' D ' fskew=' S '/' S '/' S '/' S ' frt=' D '/' D '/' D '/' D ' hrt=' D '/' D ' fL=' D ' fanc=' D ' fsync=' D ' fstall=' D ' late=' D ' early=' D ' mix=' D ' hage_ms=' D ' fstkhw=' D )`, `D` unsigned decimal, `S` signed decimal. **In an image built without `AMINDS_FLIP_CORE` the token is ` vs: off`, exactly as today** (G2 C6): every committed grammar checker and every old capture sees what it saw; the grammar checkers of R0535, R0539, R0542 and R0543 are run on every old capture and on synthetic captures with the new block, **unedited**.

### 7.2 `tests/check_flip_log_grammar.sh` (a new checker; the old ones are not edited)

FG1 in an image whose banner has ` flip-core=on`, every status line holds exactly one `flip: ...` block and no ` vs:`; FG2 in a boot without the token, exactly ` vs: off` and no ` flip:` (a capture from before this release); FG3 the cumulative counters are non-decreasing across the boot's status lines; FG4 the checker asserts the field set, the order and the ranges only (`n` in {4, 5}, `cut` agrees with the banner, `phi`, `hold` and `m` constant across the boot, `fanc` and `frt` non-negative where defined), and no relation between counters beyond FG3's monotonicity; FG5 `[R0546]` boot lines in order (grant, started, anchored); FG6 a `WARNING flip-mbox` line may end a boot and the verdict says so; FG7 `WARNING flip-stall`, `WARNING flip-anchor` and `WARNING flip-mbox` lines are **printed once each and never repeated** (**proposed**; the alternative, latching them on every later status line as R0535's W1 does, is more output for no reading), and FG7 checks that; FG8 a capture that ends inside a status line passes with the verdict saying so. Mutants: a missing field, a reordered field, a decreasing counter, a second block, `cut` disagreeing with the banner, a `vs:` token beside the block.

## 8. The F-rule checker (`tests/check_flip_worker.sh`, `tests/flip_worker_scan.py`)

Usage `bash tests/check_flip_worker.sh [--selftest] <aminds_rpi4_boot.elf>`; front-end as `check_den_worker.sh` (objdump, nm -S, then the scanner under `python3 -I -B`); the scanner imports the loaders of `tests/den_worker_scan.py` **by path, without editing it**. It prints one line per rule F1-F10 (A84 D2), the reachable functions, the static stack chain (information; bound 2,048 bytes), and the exclusive/LSE census of the whole image (which must equal ADR-0081 D4 rule 7's list). F10 tracks `adrp` pages through `add` and through the base register of loads and stores and requires each effective address to lie in `fw_mbox` (one past its end allowed). `--selftest` plants and requires **its rule alone** to fail: a PMU `mrs`; an `msr`; a `wfe` in the worker; a `wfe` in the assembly's idle tail; a `blr`; a call to `uart0_puts`; a `movz`/`movk` of 0xFE201000; the mailbox write address built outside `fw_mbox_call`; a `dc zva`; a `tlbi`; a `ldaxr`; a second `bl` in the assembly; **the descriptor loaded once before the wait (F8); an `adrp` + `ldr` of `g_machine` (F10); an `adrp` + `add` + `str` to `g_den_ctx` (F10)** (the prototype's fifteen, `docs/prototype/p3_flip_scan.out`); and, for F9, `#include "uart0.h"`, `#include "aminds/am_machine.h"`, a helper without `always_inline`, `fw_mbox_call` without `noinline`, `msr` text, a call of `memset` (added by Gate 3). The identity case passes. **Run on every image that contains the worker** (the F image, the F-cut-off image, the calibration image) and by `build_flip_images.sh`. In addition `check_den_worker.sh` and its `--selftest` run unchanged on the F image (PROTO P3).

## 9. The calibration image (A84 D9)

### 9.1 Patterns (exact; drawn by core 0 into the five buffers before `start`)

640 x 512, XRGB8888 as the driver writes it (R in the low byte). Buffer 0: columns `c` with `(c / 32) % 2 == 0` white (0x00FFFFFF), the rest black; buffer 1: `((c + 32) / 32) % 2 == 0` white (the complement). Left margin, columns 0-47: the **ruler**, identical in both: a short white tick at every 32nd row and the row number in 8x8 digits (scaled x2) every 64 rows, drawn over a black block. Top-left, columns 48-239, rows 0-47: the **step label** ("STEP nn", 3x scale), drawn into buffers 0 and 1 at each step boundary (it may tear; it is a label). **Middle, a black box of 160 x 128 at columns 240-399, rows 192-319, holding a white letter "A" (buffer 0) or "B" (buffer 1) at 8x scale.** Buffers 2, 3 and 4: a full-screen digit "2", "3", "4" (used by step 0 only).

### 9.2 Program

Start: framebuffer init (request 2,560 rows; print the grant); fill; the descriptor filled before the release of the secondaries; `fc_start` with `mode=CAL`; print `[R0546 CAL] anchored`. **Step 0** (grant test): offsets 0, 512, 1,024, 1,536, 2,048 shown 2 s each, repeated twice; print the echoed y of each (an echoed y different from the request, or a failed post, is printed as such: five buffers are not granted). **Phase I, steps 1-20:** `phi = -10,000 + 1,000 (step-1)` us, **12 s each** (600 flips of alternating buffers 0 and 1), each begun by a re-anchor. **Phase II, steps 21-40:** `phi_1 = -10,000 + 1,000 (step-21)` us, **6 s each**: two posts a period, buffer 0 at `phi_1`, buffer 1 at `phi_1 + 2,000` us; the UART line carries the median and maximum actual spacing of the two issues and flags the step if the spacing exceeded 2,300 us (the first post's reply delaying the second). The health query runs on the product schedule throughout. At each step's end core 0 reads the stat cell and prints `[R0546 CAL] step N/40 phi=P fl=N fskew=a/b/c/d frt=a/b/c/d hrt=a/b fL=N fanc=N fsync=N`; after step 40 the table is printed and the sweep restarts at step 1 (no end). The UART lines are the only core-0 output after `start`.

### 9.3 The reading (`flip_cal_reading.py`, with a Perl second reader `flip_cal_reading_2.sh`; both with `--selftest` on synthetic captures, **and they must agree to the digit on every committed synthetic case**)

Inputs: the UART capture and a CSV `step,photo,class[,row]` that **the session** writes after reading Francesco's photographs or video frames against the ruler (class `seam` with a row, `none`, `A`, `B`, `band` with a row and the letter above, `mixed`). **Per step, the reading rule of A84 D9.5:** the consensus seam row is the median of the rows of at least three photographs that agree within ρ; a step with no such three and no unanimous `none` is `unreadable`. Outputs, **nothing judged**: per step the consensus, the photographs' row spread and the number of photographs; `fskew`, `frt`, `hrt`, `fL`, `fanc` from the UART; then the **decision rules of A84 D11 applied literally**:
- *the O1 fit:* for each sign of *sigma* the exhaustive search of A84 D11's model over *sigma* in [5, 60] rows/ms (steps of 0.05) and *phi_w* in [0, 20,000) us (steps of 10 us): the seam row at *phi* is *sigma* x *u* (rows, *u* = ((*phi* - *phi_w*) mod 20,000 us) in ms) if that is below 512 (mirrored, 512 - |*sigma*| *u*, for the other sign), and no seam otherwise; the best fit minimises the largest residual over the seam steps, ties broken by least squares; accepted iff every seam step lies within ρ, every step the fit predicts without a seam reads `none`, at least 12 steps carry a seam, and Phase II's band height equals 2 ms x |*sigma*| within ρ; *e_fit* = twice the standard error of *phi_w* from the least-squares line through the seam steps, `(s_res / |sigma|) x sqrt(1/n + (mean(phi) - phi_w)^2 / Sxx)`;
- *O2:* every readable Phase I step `none`, Phase II whole `A` or `B` frames at every readable step (no `band`, no `mixed`); the latch is *located* iff the `A` steps form a run of two or three consecutive steps (the run's last step gives *phi_L*, A84 D11), else *phi* is 0 and *b* is 1.5 ms;
- *O3:* not O1, not O2, and at least 10 of the 20 Phase I steps agree on one row (within ρ) with ρ < row < 512 - ρ;
- *O4:* otherwise;
- *J* (`J_instr` and `J_photo`), *U* (O1: 20,000 us - 512 / |*sigma*|), *b*, the AR check (A84 D9.5), the validity rules VA1-VA3 and the stop conditions S1-S5 of A84 D10, the refinement condition;
- and a **proposed annotation A-1** (hold mode, `phi`, `N` from the committed timed model run with the measured parameters, `m`, `H_guard`, `L_late`, the F3 bound, `n_1`, each inside its bound) printed as text for the session to review; the script writes no number into any source.

### 9.4 Run sheet (a) (Italian, `tests/target/run_sheet_a.md`, at Gate 3; the content)

Prima di accendere: la scheda SD con l'immagine di calibrazione (nome e sha256 stampati dalla ricetta), `config.txt` invariato; il cavo seriale e `picocom` come nelle sedute precedenti; **telefono pronto, schermo ben visibile, otturatore veloce (luce normale, nessun flash, nessuna "modalità notte")**; acceso il Raspberry, si apre la cattura. Che cosa vedrà: il passo 0 (cinque schermate con le cifre o le lettere: dica se le vede tutte e cinque); poi 40 passi, i primi 20 di 12 secondi (strisce verticali che si invertono a ogni quadro), gli altri 20 di 6 secondi (una grande lettera A o B nel riquadro al centro); ogni passo ha il numero in alto a sinistra e un righello a sinistra. **Che cosa fare:** nei primi 20 passi almeno **tre foto** per passo, negli altri 20 almeno **due**, con il numero del passo e il righello nell'inquadratura; **oppure un breve video di ogni fase, come preferisce, anche passo per passo**; se una foto non mostra uno scatto netto, ne faccia un'altra; il giro ricomincia da solo, può rifare un passo. Alla fine spegnere, mandare le foto e la cattura. **Nulla viene giudicato**; è una misura. Dire: il firmware è lo stesso? (la sua parola, come a ogni seduta). Che cosa dire se qualcosa va storto (nessuna immagine, schermo fisso, righe di errore sulla seriale): non ripetere, mandare la cattura.

### 9.5 The refinement image (A6, conditional)

Built only if A84 D10's refinement rule asks for it: the same image with Phase I replaced by a fine sweep of 13 steps of 8 s, *phi* from *phi_w* - 1,500 us to *phi_w* + 1,500 us in 250 us steps (*phi_w* from the fit, compiled in as `AMINDS_FLIP_CAL_CENTER_US`), Phase II dropped. Its reading is SPEC 9.3's fit on the fine steps. A single further refinement is the most the ADR allows; if *b* is still below 160 us, S3.

## 10. The numbers, and the annotation procedure (A84 D11)

After sitting (a) (and (a2) if made): the session reads the photographs into the CSV (SPEC 9.3), runs both readers (they must agree), applies D11's rules, writes **annotation A-1** into `docs/adr_0084.md` (the table, the rule applied to each number, the values, and the sentence "set by the session within the bounds of D11, Q7 (a)"), commits the constants (B1), and copies them into run sheet (b) in a box "Valori fissati dalla seduta (a) - può porre il veto prima di accendere". If any stop condition S1-S5 holds, **no number is set**: the session writes the finding, stops, and the release returns to Francesco (A84 D10). A number changed after a capture of sitting (b) exists is a finding, not an edit.

## 11. The product image, sitting (b), and the rule

### 11.1 Images (`tests/target/build_flip_images.sh <commit> [out-dir]`, from a clean clone outside every work tree, ROM and diskettes read in place, fresh named directories, names of equal length)

| arm | image name | options | diskette | build dir |
|---|---|---|---|---|
| **F** | `r0546-bench-f` | `-DAMINDS_KICKSTART_ROM=<rom> -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON` (and `-DAMINDS_SMP_CORES=ON`, the default) | per title | `build-r0546-f-<title>` |
| **S** | `r0546-bench-s` | built from `6c5b1c34` exactly as R0543's `build_bench_images.sh` does (a second clean clone), **never from this commit** | per title | `build-r0546-s-<title>` |
| **H** | `r0546-bench-h` | A-Q5 (a): R0544's `build_hash_images.sh <commit>` with its amended check; A-Q5 (b): the unchanged recipe at `62c53946` **plus** this script's H build at `<commit>` (`-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON`, flip core off by refusal) compared with `cmp` after normalising the 40-hex build id | *Capricorn One*, *Workbench 1.3* | `build-r0546-h-*` |
| F-cutoff (optional) | `r0546-bench-g` | F with `-DAMINDS_FLIP_CUT=OFF` | *State of the Art* | `build-r0546-g-sota` |
| cal | `r0546-bench-c` | `-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON` (no ROM) | none | `build-r0546-cal` |

The script prints each `kernel8.img` sha256 into `tests/target/bench_images_r0546.txt` (the table the reading script quotes with `--images`) and runs `check_flip_worker.sh` and `check_den_worker.sh` on every F, G and cal ELF.

### 11.2 The boots (Francesco's alone; the session writes the run sheet and stops)

| # | arm | title | stop | what he does |
|---|---|---|---|---|
| 1-3 | F | ***State of the Art* >= 260 s**; *Capricorn One* 205 s; *Workbench 1.3* 200 s | as listed | look at the **named scenes** (SOTA: t = 155-190, the dancers' finale at about 220-255 s, the words at the start); note tearing and anything wrong with picture or sound |
| 4-6 | S | the same three, SOTA to 180 s | as listed | no judgment; the control (three boots, A84 D12.2) |
| 7-8 | H | *Capricorn One*, *Workbench 1.3* | 3,100 `[BH]` lines or 205 s | none; cold boots, stop by power-off |
| 9 (optional) | G | *State of the Art* | 180 s | only if his statement on boot 1 is "less" or "as before" |

Order: F first (the picture while fresh), then S, then H. After boot 3 the run sheet asks him to **write his statement** (SPEC 11.5) before continuing. The tier rule's and the speedup reading's windows for the F *State of the Art* capture are cut at *t* = 180 s (the S control ends there); the remainder of the capture is for the picture and for `fdrop`/`frep`/`cdrop`.

### 11.3 The rule script (`flip_sitting_rule.py`; Perl second reader `flip_sitting_rule_2.sh`; both with `--selftest`; mutants in `mutate_flip_rules.sh`)

It imports by path, without editing them, R0543's `default_flip_rule.py` (the capture strip and the two grammar checkers), R0544's `speedup_reading.py` and `board_oracle_rule.py`, and runs the new `check_flip_log_grammar.sh`. **Validity V1-V8** (analogues of ADR-0082 D6's): complete to the stop; grammar; each F capture is the F image (banner tokens ` flip-core=on flip-cut=on`, a `[R0546] flip core: started` line, ` smp=3/3`, no `cores:` block, no research token); each S capture is R0543's S; `throttled=0x00000000` everywhere; the firmware is his word; equal `disk=` and equal-length names; state equality at every common `t` for the eight fields of ADR-0082 D8 (V7); output counters not worse (V8). Then **F1-F6 per A84 D12.3** with the numbers of annotation A-1, each printed per window with the first violating window (F4 only recorded: per-window counters and a per-title summary, no verdict); F5 reuses R0543's tier-1 arithmetic (`default_flip_rule.py` imported) with no clause added, and the H boots' `board_oracle_rule.py`; the speedup reading is run by `speedup_reading.py --c-name r0546-bench-f --s-name r0546-bench-s --images tests/target/bench_images_r0546.txt` with R0540's and R0543's committed captures for R and P (ADR-0083 D1.9) **and without `--shipped-commit`** (the option is optional, `speedup_reading.py` is not edited); **the rule script does the machine check itself** (SPEC 12.4) and prints it beside the reading; the reading's AMBIGUOUS exit 4 is **reported to Francesco**, not run again (ADR-0083 A-Q1 (xv)). **F7 is read from `statement.txt`** (SPEC 11.5), never inferred, and the **outcome table of A84 D12.4** is a table in the script, each row with a selftest case. Exit codes: 0 PASS (pending his words if absent), 1 invalid capture, 3 STOP, 4 PARTIAL/AMBIGUOUS, 2 usage. A hang, a `FATAL`, a `WARNING`, a `[FAIL]`, a hash difference or a constant `wk` on an F or H boot is a **STOP with a finding, never a repeat**; capture damage, a wrong diskette and a non-zero `throttled` make an invalid boot, repeated. The cut-tail rule ("R0542 riga tagliata: a.") and the picocom rule ("D1 a") are carried over.

### 11.4 The pass (A84 D12.4) and the partial

The table of A84 D12.4 is the rule. PASS = F1-F3, F5, F6 on the three F captures, the Oracle boots PASS, **and** `statement.txt` says the tearing is gone on the named scenes and picture and sound are as usual apart from the tearing. PARTIAL (his "less", or tier 2, or an instrument failure beside his "gone"): reported to Francesco, never accepted by the session; the default stays OFF. STOP: his "as before", "worse", or any difference in picture or sound. Silence is not consent: no `statement.txt`, no PASS.

### 11.5 `statement.txt` (fixed keys, so the script reads words, not prose)

`sota_tearing: gone|less|as-before|worse`, `capricorn_tearing: ...`, `wb13_tearing: ...`, `picture_sound_usual_apart_from_tearing: yes|no`, `firmware_same: yes|no`, `note: <free text>`; for the optional boot `g_sota_tearing: ...`. The session copies his own words in `note` verbatim, in Italian, with his message. **The question on picture and sound is asked "apart from the tearing, the one-field-per-frame picture and the ten milliseconds of delay, which are intended"**; **if his words fit no key, the session asks him which key he means; it never maps them** (G2 C8).

### 11.6 Run sheet (b) (Italian, `tests/target/run_sheet_b.md`, at Gate 3; the content)

The same preamble as (a); the **box of values fixed by sitting (a)** (`phi`, the hold, the count, the thresholds) and the sentence that he may veto before booting; the nine boots as a table with the image names and sha256, the disk, the stop, and for each F boot **the named scenes with the time to look**: *State of the Art* `t` = 155-190 (look from 155) and **the dancers' finale at about 220-255 s (the boot runs to 260 s)**, and the words at the start; *Capricorn One* and *Workbench 1.3* at the desktop and in motion; the capture commands; after boot 3 the form of `statement.txt` in plain Italian ("il tearing, sulla scena X, è: sparito / meno / come prima / peggio"; "immagine e suono, a parte il tearing, come al solito: sì / no"); the S and H instructions as in R0543's and R0544's sheets; "non ripetere una seduta che si ferma: mandare la cattura". Stated at the top: this sitting is also the milestone's acceptance on the final image (ADR-0083 A4 b).

## 12. Builds, identity, the frozen assertions

### 12.1 The machine diff (D15.3)

`git diff 62c53946 <commit> -- src/machine include reference third_party tools` is **empty** (checked by `build_flip_images.sh` and at Gate 4); `git diff --stat 62c53946 <commit> -- src/hal/rpi4` is the declared change set only (SPEC 12.4's list). If a path under `src/machine`, `include` or `reference` must change, **Gate 3 stops and says so.**

### 12.2 Byte identity of every image that must not change (through the whole of Gate 3: nothing is deleted)

R0541's method (`default_identity.sh`'s shape): for the matrix {plain, `ks` with the ROM, `ks` cores OFF, `ks` cores ON default, C typed, H, W, K, the three bench variants, `-DAMINDS_LAYOUT=pin`} built at `62c53946` and at each of A2, A3, A4 and at the final commit in fresh directories, `kernel8.img` and the ELF **equal** with `AMINDS_FLIP_CORE`, `_CUT`, `_CAL` all OFF (the default through Gate 3) - **including the shipped Kickstart image, which stays R0543's**. **H embeds the 40-hex build id** (`AM_BUILD_ID`, `main.c`; `tools/build_identity.cmake`): its `kernel8.img` and ELF are compared **after replacing the 40-hex id by a fixed string on both sides** (G2 N1); every other image is compared as built. The images with the options ON differ and carry the witnesses.

### 12.3 Frozen assertions amended where they live (each annotated "R0546 / ADR-0084", in the commit that changes the shape)

`check_component_observation.sh` R16 (g) (i)/(ii) and R17/R18 reader lists and row (7d)'s exact list (views 0, 1, C: `AM_CORES_FLIP*` undefined; new view F: C plus `AM_CORES_FLIP` and `AM_CORES_FLIP_CUT`, its finding list derived by running); `r0542_frozen_view.py` (the fourth layer: R0546's declared patch of `CMakeLists.txt`, pinned by sha256, reverse-applied before R0543's; the existing chain unchanged; **re-cut in the freeze commit**); `check_cores_default.sh` (terms, matrix rows, CD7 lists), `check_cores_options.sh` (rows for refusals 14-20); the boot-image check's `.bss` rule only if its formula leaves the range. The declared hunk's pin and B12's pin of `check_component_observation.sh` move with their files; the previous pins are recorded in the annotation. **At the freeze (A84 D8.5):** the default Kickstart image equals the sat F image byte for byte; H, W, K and bench images equal their pre-flip builds (H after normalising the id).

### 12.4 R0544's tools and the machine check (A84 D12.5, A-Q5)

`speedup_reading.py` and `build_hash_images.sh` are **not edited** in the recommended branches. The rule script's machine check: `git diff f4a805f8 <commit> -- src/machine include tools third_party reference` empty, and `git diff --name-only f4a805f8 <commit> -- src/hal` a subset of `tests/target/declared_hal_files_r0546.txt` (this release's list: the files of SPEC 2.1); its selftest gains the cases "a changed `src/machine` file is refused" and "a `src/hal` file outside the list is refused". **For the H boots:** A-Q5 (b): `build_flip_images.sh` builds H at `<commit>` and at `62c53946` in fresh directories and `cmp`s them after normalising the id; the boots use the base's H images from R0544's unchanged recipe. A-Q5 (a): R0544's recipe is amended by annotation, its `git diff` replaced by the two checks above and the `cmp`, with the "R0546 / ADR-0084" annotation; `speedup_reading.py` is still not edited.

### 12.5 R0510-B's dormant code

Untouched. Under `AM_CORES_FLIP` its three call sites are under `#ifndef AM_CORES_FLIP` (SPEC 4.4 M3); `vs_status` stays; ` vs: off` is printed by every image without the flip block. `grep` for `vs:` over every committed checker and rule script is run at Gate 3 and expected to find only the grammar checkers' existing pins (PROTO checked `check_flip_grammar.sh`, `check_cores_log_grammar.sh`, the R0544 scripts).

## 13. The acceptance list (what Gate 4 reads on the host before Francesco sits)

13.1 `verify` green at every commit; the checks of SPEC 12.3 green. 13.2 T-EXPLORE, T-SENSE, T-RANDOM, T-THREADS (+TSAN), T-TIMED, T-MUT: SPEC 3.5's figures (T-EXPLORE with `reuse_states` > 0). 13.3 `check_flip_worker.sh [--selftest]` and `check_den_worker.sh [--selftest]` on the F, G and calibration ELFs. 13.4 `check_flip_log_grammar.sh` and its mutants; the four old grammar checkers on all old captures and on a synthetic ON capture. 13.5 `check_flip_mbox.sh` and its mutants. 13.6 T-CUT. 13.7 the OFF identity table (through the whole of Gate 3) and the empty diff. 13.8 the host Oracle at epsilon = 0 with cores on (`oracle_cores.sh`, 233/233) and the 3,200-field host export of each title (the H prerequisite). 13.9 the reading scripts' `--selftest` and mutants, each with its second reader agreeing on synthetic captures. 13.10 the image build recipes run end to end in scratch directories (no sitting). 13.11 the stage of the calibration image builds, links and passes F1-F10 and W1-W9 (it cannot be run).

## 14. What Gate 2 should attack, and what is unsettled

**Attack:** (1) A84 D4.5's reply-anchored hold and assumption AR, the claim that `MUT_BUSY_LATE` is equivalent, and whether the explorer's latch model (atomic with the tick) is a fair model of "the display switched at the first latch after the processing"; (2) the buffer count rule of D11 and its model parameters (publication delay 0.5-2.5 ms, bursts of 8.4 %: assumptions the sitting cannot measure); (3) D11's O1 fit, the *e_fit* formula and the refinement rule; the claim that O2 needs the locator and that Phase II's A-run of two or three steps is decidable; (4) the stop rule S1-S5 and the validity rules, each against the physics of A84 D11's table; (5) whether `ks_cut` inside the inline drain (E-PRES-FULL) is truly non-blocking and whether R16 (g)'s Form H pins survive its hook; (6) the closed-world check of the mailbox (M1-M6) against a caller reached through a function pointer or the stage tables; (7) the basis table of D11 - every threshold derived, session-fixed within bounds, or declared a margin; (8) the outcome table of D12.4 for a combination not covered; (9) A-Q4's branch (b) as the written one, and what (a) and (c) change; (10) A-Q5; (11) the fourth declared-hunk layer and row (7d)'s fourth view; (12) D13's wording of the latency against ADR-0052 in each branch.

**Unsettled, named, not decided:** (a) the outcome O1-O4, the tag's latency, the round trips, the grant of five buffers, the slope of rows per millisecond - all measured by sitting (a); (b) whether the photographs' exposure lets a seam be read (R-FLIP-CAMERA) - the video option; (c) whether the explorer's exhaustive runs join `verify` (SPEC 3.5: about two minutes on four cores) - root `CMakeLists.txt` stays untouched by default; (d) the real-time behaviour of core 0 with a third core spinning (thermal, `throttled`) - only F5 reads it; (e) **assumption AR and the margin *m* are unverified** (R-FLIP-HOLD); (f) the exact form of `statement.txt` is the session's, not his; (g) the distribution of the publication phase against the targets - the instrument now prints it (`fph`) and nothing judges it (A-Q4 (b)); (h) the `AM_CORES_FLIP_CUT` hook's behaviour when a step spans two wraps (C-PRES-2WRAP: none on the three titles; the closing list holds up to three buffers, five buffers hold it); (i) the datasheet's page count (Gate 0's A-iv): its 166 text-layer pages were reproduced identically by Gate 2; the count of pages stays **[unverified]**, as Gate 0 carries it.
