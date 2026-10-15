# SPEC - R0546 *Flip Core* (Gate 3's specification; Gate 1 draft, revision 1)

**Status:** Gate 1, 2026-10-15, Sonnet 5.5 (`claude-sonnet-5-5`); Gates 2-3 on **Opus** (Francesco's Q10). **Non-normative where ADR-0084 disagrees: the ADR wins** (Manifest 11.1 order). Nothing here is implemented; nothing is applied to any other document until ADR-0084 is ratified. "A84 Dn" is a decision of `docs/adr_0084.md`; "PROTO" is `docs/prototype/`; "G0 n" is `docs/gate0_research.md`. **Nothing goes in `src/machine`, `include/` or `reference/`; if something must, Gate 3 stops and says so (SPEC 12.1).** This release's NEW tests go in this release's own `tests/` (CLAUDE.md, Francesco 2026-09-22); an older release's assertion is amended where it lives only because a ratified rule changed (SPEC 12.3).

## 1. Scope, order, and the evidence per part

### 1.1 What is built

**Part A** (the protocol, the worker, the instrument, the calibration image; ends at **sitting (a)**, a measurement, nothing judged): the cell/buffer header and its host tests; the options and refusals; the worker, its checker and the mailbox handover; the core-0 side (N buffers, publication, the status block, the health move) with the cut at the governor's old place; the calibration image and its reading script. **Part B** (after the numbers are fixed, D11; ends at **sitting (b)**, judged): the numbers applied; the cut at the marker; the deletion of R0510-B's dormant code; the amended frozen assertions; the product image and the rule script; the run sheet; the recipes for the acceptance boots. One release, one branch **`r0546-gate3`** based on `main`'s `62c53946`; the project directory stays on `main`.

### 1.2 What is not

Presentation's drain, draw and audio sink on a core (E-PRES-FULL unfired, A84 D14); Paula's output and the HAL halves; the GIC and any interrupt; any display-hardware register (BLOCKING, A84 Context 3); a fixed-lag queue (R-FLIP-JITTER); core 2 doing the clean; the event stream; the Roadmap and the Manifest; **any file under `src/machine`, `include/`, `reference/`**.

### 1.3 The commit order (every commit keeps `verify` green: a test whose text pins the old shape is amended in the commit that changes the shape — R0541's Gate 4 recorded four that were not)

| commit | content | the proof it brings |
|---|---|---|
| **A1** | `src/hal/rpi4/smp_flip_cells.h` (header-only protocol, no board code); `tests/host/` of this release: the explorer, the threads test, the steady model, the mutant runner (SPEC 3) | SPEC 3.5 results on the host; no image changes (nothing includes the header yet) |
| **A2** | the three options, macros `AM_CORES_FLIP*`, refusals, banner tokens, witnesses (SPEC 2); the **fourth declared-hunk layer** for `CMakeLists.txt`; `check_cores_options.sh`, `check_cores_default.sh` amended; `tests/r0542_frozen_view.py` pin | the 32-configuration matrix extended; every OFF image byte-identical to `62c53946` (SPEC 12.2) |
| **A3** | `smp_flip_worker.S`, `smp_flip_ctx.[ch]`, `smp_flip_worker_main.c`, the `smp_idle` branch; `tests/check_flip_worker.sh` + `tests/flip_worker_scan.py` with `--selftest` | SPEC 8 on a linked image; `check_den_worker.sh` unchanged and passing on it |
| **A4** | the core-0 side under `AM_CORES_FLIP`: `am_fb_rpi4.[ch]` (N buffers, draw index, closing list, publication), `main.c` (handover, guard, health move, status block, the cut at the governor), the stat cell; `tests/check_flip_log_grammar.sh`; `tests/check_flip_mbox.sh` | SPEC 4, 6, 7; OFF identity re-proved; the checks of SPEC 13.1 |
| **A5** | the calibration image (SPEC 9), `flip_cal_reading.py` + second reader; run sheet (a) (Italian) | the host build of the stage; the reading script's selftest on a synthetic capture; **STOP: hand off to Francesco for sitting (a)** |
| **B1** | ADR-0084 annotation A-1 (the numbers) and the constants it fixes | the annotation quotes the table and the rules of D11 |
| **B2** | the cut (`AM_CORES_FLIP_CUT`): `fb_on_frame`'s hook, `ks_cut`, `mix`, the governor's reduced work | SPEC 6 tests; R16-R18 pins amended in this commit (SPEC 12.3) |
| **B3** | the deletion of R0510-B's dormant code and options (A84 D8.6); the matrix rows | SPEC 12.5 |
| **B4** | `flip_sitting_rule.py` + Perl second reader + `--selftest` + mutants; `build_flip_images.sh`; the amended path check of the H recipe and of `speedup_reading.py` (SPEC 12.4); run sheet (b) (Italian) | SPEC 11; **STOP: hand off to Francesco for sitting (b)** |

### 1.4 Evidence the Gate 3 report brings

The commit list with each commit's `verify` result; the SPEC 3.5 explorer table; the linked-ELF scans (F1-F9 and W1-W9); the OFF-identity table; the empty diff of SPEC 12.1; the grammar checkers on every committed old capture (they must still pass) and on a synthetic ON capture; the reading script's selftest.

## 2. Files, options, refusals, banner

### 2.1 Files (new unless marked)

`src/hal/rpi4/`: `smp_flip_cells.h`, `smp_flip_worker.S`, `smp_flip_worker_main.c`, `smp_flip_ctx.h`, `smp_flip_ctx.c`, `flip_cal.c` (the calibration stage, core 0), `flip_cal.h` (A5); edited: `am_fb_rpi4.c`, `am_fb_rpi4.h`, `main.c`, `smp_entry.S` (one branch), `smp_layout.h` (the `FCTX_*` offset under `AM_CORES_FLIP`, as `CTX_*` is under `AM_CORES`), `CMakeLists.txt`. `tests/`: `check_flip_worker.sh`, `flip_worker_scan.py`, `check_flip_log_grammar.sh`, `check_flip_mbox.sh`; edited by annotation: `check_component_observation.sh`, `check_cores_default.sh`, `check_cores_options.sh`, `r0542_frozen_view.py`. This release's `tests/host/`: `flip_cells_explore.c` (+ `ctxsw.h`), `flip_cells_threads.c`, `flip_cells_steady.py`, `run_flip_cells_tests.sh`, `mutate_flip_cells.sh`, `flip_cal_reading.py`, `flip_cal_reading_2.sh` (Perl), `flip_sitting_rule.py`, `flip_sitting_rule_2.sh` (Perl), `mutate_flip_rules.sh`, `declared/src__hal__rpi4__CMakeLists.txt.patch`; `tests/target/`: `build_flip_images.sh`, `run_sheet_a.md`, `run_sheet_b.md`. Not touched: everything under `src/machine`, `include/`, `reference/`, `third_party/`, `tools/` **except** the amended assertion of SPEC 12.4 (which lives in R0544's two tools and its recipe, not in `tools/`).

### 2.2 Options and macros

| option | macro | meaning |
|---|---|---|
| `AMINDS_FLIP_CORE` | `AM_CORES_FLIP` | the worker, the cells, four buffers, the core-0 publication; default OFF through Gate 3 (A84 D8.4), computed at the freeze (D8.5) |
| `AMINDS_FLIP_CUT` | `AM_CORES_FLIP_CUT` | the buffer switch at the field marker (A84 D6) |
| `AMINDS_FLIP_CAL` | `AM_CORES_FLIP_CAL` | the calibration image (A84 D9); no machine |

`add_compile_definitions(AM_CORES_FLIP=1)` and the sources are added inside `if(AMINDS_FLIP_CORE)` in the `AMINDS_SMP_CORES` source block and, for `AMINDS_FLIP_CAL`, in a block of its own that adds `smp_flip_*`, `flip_cal.c` and the bring-up path without `board_cores.c` or `am_cores.c`. `smp_flip_worker_main.c` gets `COMPILE_OPTIONS "-fno-lto"` (PROTO P3). **The macro names begin `AM_CORES`** (A84 D8.1; `docs/prototype/p3_frozen_view_name.out`).

### 2.3 Refusals (numbered after ADR-0081 D6.2's thirteen; each `message(FATAL_ERROR "R0546: ... Type -D...")`, one line, the remedy last)

(14) `AMINDS_FLIP_CORE` needs `AMINDS_SMP`; (15) `AMINDS_FLIP_CORE` needs `AMINDS_SMP_CORES` or `AMINDS_FLIP_CAL`; (16) `AMINDS_FLIP_CORE` with any of `AMINDS_BOARD_HASH`, `AMINDS_CORES_K`, `AMINDS_CORES_FORCE_WAIT`, `AMINDS_SMP_BARRIER`, `AMINDS_SMP_FAULT_TEST`, `AMINDS_SUBSTRATE_PROBE`, `AMINDS_ENGINE_PROFILE`, `AMINDS_BRINGUP_STAGES`, `AMINDS_NO_MUSIC` (nine separate refusals, so each message names its option); (17) `AMINDS_FLIP_CUT` needs `AMINDS_FLIP_CORE`; (18) `AMINDS_FLIP_CUT` needs `AMINDS_KICKSTART_ROM`; (19) `AMINDS_FLIP_CUT` with `AMINDS_FLIP_CAL`; (20) `AMINDS_FLIP_CAL` with `AMINDS_KICKSTART_ROM`, `AMINDS_SMP_CORES` or `AMINDS_BOARD_HASH`. Refusal (13) disappears with its option (B3). `check_cores_options.sh` gains a row per refusal (rc 1 and the message) and the 32-configuration matrix of `check_cores_default.sh` is extended by the new options' rows (OFF in every row but the shipped one, which is OFF until the freeze).

### 2.4 Banner and witnesses

The banner gains ` flip-core=on`, ` flip-cut=on` and ` flip-cal=on` (after ` smp-cores=on`'s place, absent when off); the configure line `R0546 flip: <core>, cut: <cut>, cal: <cal>`; `build_flip_images.sh` checks both for every image that must have them and their absence for every image that must not, in a **fresh named directory** (ADR-0082 D2).

## 3. The cells and the buffer protocol

### 3.1 The header `smp_flip_cells.h`

Header-only; `<stdint.h>` and `<stdatomic.h>`; no board code. The prototype's `docs/prototype/fc_cells.h` and the block of `smp_flip_cells.h` are its shape; Gate 3 writes the real one. `FC_YIELD()` is `((void)0)` on the board; the host tests define it as a switch point. API (all `static inline`):

| function | caller | accesses (in order) |
|---|---|---|
| `fc0_cut(c, P, B)` | core 0, at the cut | acquire-load `B->back`; reads its own `P->slot_idx`; local only; returns 1 if a new D was taken and the finished one is now `closing`, 0 if none was free (`cdrop`) |
| `fc0_publish(c, P, stamp)` | core 0, after the drain and the clean | per closing buffer: plain stores of the slot, then release-store `P->head` |
| `fc2_take_read(s, P)` | core 2 | acquire-load `P->head`; plain load of the newest slot; local `tail`, `busy` |
| `fc2_commit(s, B)` | core 2 | release-store `B->back = (tail << 32) | busy` |
| `fc2_take(s, P, B)` | core 2 | `fc2_take_read` then `fc2_commit` |
| `fc2_release(s, B, idx)` | core 2 | clear the bit; `fc2_commit` |

### 3.2 The block (`fc_shared_t`), each cell a 128-byte-aligned pair of lines, one writer (ADR-0079 D2.3, ADR-0075 D5)

`pub` @0 (writer core 0; reader core 2): `_Atomic uint64_t head`; `uint32_t slot_idx[8]`; `uint64_t slot_t[8]`. `back` @128 (writer core 2; reader core 0): `_Atomic uint64_t back` = `(tail << 32) | busy_mask`. `ctl` @256 (writer core 0 before `start`, then `start`, `stop`; reader core 2): `_Atomic uint64_t start, stop`; `uint32_t nbuf, height, hold_us, phase_us, mode, health_ms, reanchor0, reanchor_every`; `uint64_t pitch_bytes`. `stat` @384 (writer core 2; reader core 0): a seqlock around the counters and window statistics of A84 D7.1, the health reading and `ack`; size 512 total, measured [PROTO]. `_Static_assert`s tie `offsetof` of `ctl`/`stat` to the macros `smp_flip_worker.S` uses (`FW_CTL_OFF` = 256).

### 3.3 Initial state and the draw index

At `am_fb_rpi4_init` buffer 0 is on the screen (y = 0, zeroed); `fc_start` publishes `back = pack(0, 0b0001)` **before** `ctl.start`; core 0's D = 1. `fb_on_line` draws at `base + draw_idx x height x pitch` (under `AM_CORES_FLIP`; the existing `back_parity` path is untouched by the other images). `gov_prime` and `ks_kbrst_prime` do not touch `draw_idx` (the invariant `back_parity == last_flip_parity ^ 1` is replaced by "D is none of busy, reserved, closing").

### 3.4 Memory

4 x 1,310,720 = 5,242,880 bytes in the firmware's allocation (not `.bss`); `am_fb_rpi4_init` zeroes and cleans all four (the existing byte loop and `fb_clean_lines`, over `4 x height`). The `.bss` of the cells and `fw_mbox`: under 1 KiB.

### 3.5 The host tests of the protocol (A1; `run_flip_cells_tests.sh`)

| test | what | pass |
|---|---|---|
| **T-EXPLORE** | the explorer of PROTO P1 over the real header: three fibers, `FC_YIELD` between every two shared accesses, DFS over choice vectors | exhaustive at 2 fields x 2 vsyncs for (N, hold, mode) = (4,1,latched), (4,1,at once), (3,0,at once), (3,1,latched): 0 violations each (PROTO's counts are the expected figures: 33,695,624 / 33,695,624 / 14,514,752 / 6,896,574); the unsafe configurations (4,0,latched), (3,0,latched) **must** report violations in 5,000,000 random schedules of 8 x 8 |
| **T-RANDOM** | the same, 5,000,000 random schedules of 8 fields x 8 vsyncs, fixed seed 7 | 0 violations for the four safe configurations |
| **T-THREADS** | three real threads, 20,000 fields, acquire/release only; once under `-fsanitize=thread` | 0 violations; 0 ThreadSanitizer reports |
| **T-STEADY** | the time-driven model of PROTO P1b | N=4: 0 drops at every (u, r) of the grid; N=3 drops when u < r (the model's own claim, kept as a regression so that "N=3 is enough" cannot be argued back in without evidence) |
| **T-MUT** (`mutate_flip_cells.sh`) | the mutants of the table below, each applied to a copy of the header | each "killed" mutant reports violations in T-EXPLORE/T-RANDOM; the stated equivalent mutant is run and **reported as surviving, not hidden** |

Mutants: `MUT_SPLIT_WORD` (`back` as two words, tail stored before busy) killed; `MUT_NO_UNCONSUMED` (the cut ignores slots in [tail, head)) killed; `MUT_REL_ALL` (every hold released at the next take) killed; `MUT_HOLD0_LATCHED` (hold 0 with the latched model) killed; `MUT_ACQ_RELAXED` (the `head` load relaxed) expected to be reported by T-THREADS under ThreadSanitizer (**not run at Gate 1**; Gate 3 runs it and reports the result, whatever it is); `MUT_BUSY_LATE` (request before the reservation) **equivalent: survives**, documented (A84 D4.8). Whether the exhaustive runs join `verify` (about a minute for the four safe configurations) is **unsettled** (SPEC 14): by default they are run by `run_flip_cells_tests.sh` and reported at Gate 4, and root `CMakeLists.txt` stays untouched.

## 4. The worker, the mailbox transport, the handover, the health query

### 4.1 `smp_flip_worker.S` (shape: `docs/prototype/smp_flip_worker.S`)

Entered from `smp_idle` on core 2 with x26 (late area) and x22 (stack index): paint the slice above the canary with `SMP_STK_PATTERN` (as `smp_den_worker.S` does), load `g_flip_ctx` word 0 into x19, `add x2, x19, #FW_CTL_OFF ; ldar x1, [x2] ; cbnz x1, fw_run ; yield ; b fw_wait`, then `mov x0, x19 ; bl smp_flip_worker_main`, then `fw_idle: yield ; b fw_idle`. No exclusive, no `wfe`, one `bl`.

### 4.2 `smp_flip_worker_main` (state machine; times in counter ticks, `freq` = `cntfrq_el0`)

1. **Configure** from `ctl` (acquire after `start`). **Anchor** (A84 D5.2): 12 tag calls (`fw_tag_vsync`, tag `0x0004800E`, value 0), return instants `r[1..12]`; refuse if any response word is not `0x80000000` or `P0 = (r[12]-r[2])/10` is outside `[19.5, 20.5]` ms in ticks; set `stat.state = ANCHORED`; `T = r[12] + P + phi`.
2. **Loop** until `ctl.stop`: spin on `fw_now()` to `T` (`isb; mrs cntpct_el0`); **release expired holds** (list of at most three); `fc2_take`; if a buffer: `t_issue = fw_now()`, record `fskew = t_issue - T`, `late`/`early`, post `fw_set_offset(idx x height)` (tag `0x00048009`; check the echoed y), record `frt`, `fage = t_issue - slot_t`, push the old S into `held` with expiry `t_issue + P + hold_us` (or release at once if `hold_us == 0`, after the reply), `fl++`; if none: `frep++`; `T += P`. In `mode=CAL` the "take" is replaced by the alternation of buffers 0 and 1 and the step program of SPEC 9.2.
3. **Re-anchor** (A84 D5.3) in a period with at least 4 ms to its next target: one blocking tag call at `T_k + 2 ms`; `fanc = predicted - observed`; `P = (r_n - r[12]) / n_periods`; `fsync++`; if `phi < 0` and the period's target is past, `fskip++`.
4. **Health** every `health_ms`, only when the next target is more than 8 ms away and the last reply is more than 4 ms old: `fw_health()` (tags `0x00030006`, `0x00030046` in one message), store `{temp, thr, t_read}` into the stat cell.
5. **Window statistics** every 5 s of the counter: p50/p99/max of `fskew` by a 4 us histogram over [-200, +1,000) us (a fixed array in the unit's `.bss`, written only by core 2), maxima of `frt`, `fage`, `fanc`, `fL`; published under the seqlock with a window number.
6. **Stop**: store `stat.ack` (release) and return.

Nothing in the loop prints, allocates, takes a lock or reads anything core 0 writes except `pub.head` and its slots, `ctl`.

### 4.3 The mailbox transport `fw_mbox_call` and the handover

`fw_mbox_call` is `noinline`, in the unit, with `static volatile uint32_t fw_mbox[36] __attribute__((aligned(16)))`: the sequence of `am_fb_rpi4.c`'s `mbox_call` without the wait hook (`docs/prototype/smp_flip_worker_main.c`). `fc_start()` (core 0, `main.c`): fill `ctl` and `back`, set `g_fb_mbox_closed = 1`, release-store `ctl.start`. Core 0's `mbox_call` begins `if (g_fb_mbox_closed) { uart0_puts("FATAL flip-mbox: core 0 call after the handover\n"); return 0; }`.

### 4.4 `tests/check_flip_mbox.sh` (the closed-world check; reads the sources, no toolchain)

M1 the set of functions of `am_fb_rpi4.c` that reach `mbox_call` equals the nine of PROTO P2; M2 outside it, the callers of those functions are exactly the functions of `p2_mbox_owner.out` (an added caller fails); M3 in `main.c`, `gov_present_gated`, `ks_on_status` and (until B3) the R0510-B trio are the only run-phase callers, and under `AM_CORES_FLIP` none of them calls the flip, the health query or the vsync tag (they are `#ifndef AM_CORES_FLIP` or replaced by cell reads); M4 `ks_on_start` calls `fc_start` after `ks_storage_load` and after every other call that reaches the mailbox; M5 `mbox_call` tests `g_fb_mbox_closed` first. Mutants (a new caller; M4 order swapped; the guard removed; `vs_poll` left under the flip) each fail their own row.

## 5. The schedule, as arithmetic

Ticks: `freq` = 54,000,000; `P` = 1,080,000 (20 ms); the blanking 800 us = 43,200 [computed]. Anchor error of `P0`: `(2 us + 2 us) / 10 = 0.4 us` per period, so 250 periods give 100 us in the worst case (the first re-anchor at 250 fields exists for this; it is exactly F3's 100 us bound, and D11 lets it come as early as 100 fields). A long baseline of `n` periods divides the same 4 us by `n`. `fanc` is the signed difference in microseconds. `T_m = r12 + m x P + phi` with `phi` in microseconds converted by `freq / 1,000,000` (54 ticks per us). A tag call that returns a period outside [19.5, 20.5] ms at a re-anchor is not used (`fsync` not incremented, `fanc` not updated, `WARNING flip-anchor` printed once); three in a row make the worker set the refusal word, after which core 2 stops flipping and core 0 prints `flip: refused`.

## 6. The cut, `mix`, and the governor (Part A: governor placement; Part B: the marker)

### 6.1 `am_fb_rpi4.[ch]` (all under `AM_CORES_FLIP`)

`am_fb_rpi4_t` gains `draw_idx`, `nbuf`, `closing[4]`, `nclosing`, `rows_after_marker[4]`, `cut_hook`, `cut_ctx`. `am_fb_rpi4_init` requests `nbuf x 512` rows and sets `nbuf` from the grant (`nbuf = granted_virt_h / height`, capped at 4; below 4: the refusal of A84 D4.1). `fb_on_line` draws at `draw_idx` and increments `rows_after_marker[draw_idx]` per window row drawn. `fb_on_frame` keeps its hash tap, zeroes `rows_after_marker[draw_idx]` and, under `AM_CORES_FLIP_CUT`, calls `fb->cut_hook(fb->cut_ctx)` if set. `am_fb_rpi4_set_cut_hook(fb, fn, ctx)` is the one new public function with the flip-core accessors (`am_fb_rpi4_fc_start`, `am_fb_rpi4_fc_publish_closing`).

### 6.2 `main.c`

`ks_cut(ctx)` (under `AM_CORES_FLIP_CUT`; **not** named `ks_on_frame`): `lace = g_pres_log.field_lace`, `lof = g_pres_log.field_lof`; `am_fb_rpi4_set_field(&g_fb, lace, lof)`; `if (!lace || lof) (void)fc0_cut(...)` with `cdrop`/`cuts` counters. Non-blocking, no print, no clean, no write to any machine object (A84 D6.2); it is installed by `am_fb_rpi4_set_cut_hook` where `g_fb_sink` is made (the assignment form `g_fb_sink = am_fb_rpi4_sink(&g_fb);` of R16 (g) (ii) is unchanged).
`gov_present_gated(lace_in, lof_in)` under `AM_CORES_FLIP`: **without the cut** it performs the cut itself (`rows_after_marker[draw_idx] > 0` -> `mix++`), cleans the closing buffers with the audio hook and publishes; **with the cut** it does not call `set_field`, does not toggle, only cleans and publishes the closing buffers (`mix` counted at publication from the closing buffer's own counter). The lace gating `!lace || lof` is kept exactly. `ks_on_status` prints the block of SPEC 7 and, in place of `am_fb_rpi4_query_health`, the stat cell's reading with its age.

### 6.3 Tests (host where possible)

T-CUT (a host build of `fb_on_line`/`fb_on_frame` and the cut over a host framebuffer, as ADR-0072's T-PICT does for the old form; only the code under `AM_CORES_FLIP*`): over the three titles' recorded fields (the exporter's stream, no machine change) the **sequence of published buffers' contents** with the cut on holds exactly one field per buffer (the per-flip hash chain of ADR-0072's `x11` shape, compared with the coherent form: the 1,029 differing frames of *State of the Art* become 0), and `mix` = 0; with the cut off the chain equals HEAD's (Form H) and `mix` equals the count of ADR-0072 Context 12 (1,029 frames). Mutants: the cut ignores `lace/lof`; the cut runs without the gating; `set_field` after the rows; the closing buffer drawn into. This is a host test of HAL code only (no `src/machine` change).

## 7. The instrument

### 7.1 The block (A84 D7.1), one physical line, in the place of ` vs: off`

`' flip: ' ( 'off' | 'refused' | 'torn' | 'on n=' D ' cut=' [01] ' phi=' S ' hold=' D ' fl=' D ' fp=' D ' cdrop=' D ' fdrop=' D ' frep=' D ' fskip=' D ' fage=' D '/' D ' fskew=' S '/' S '/' S ' frt=' D ' fL=' D ' fanc=' D ' fsync=' D ' fstall=' D ' late=' D ' early=' D ' mix=' D ' hage_ms=' D ' fstkhw=' D )`, `D` unsigned decimal, `S` signed decimal. In an image built without `AMINDS_FLIP_CORE` the token is ` flip: off` (the same position as ` vs: off`, so every reader that skips unknown `key=value` pairs passes; the grammar checkers of R0535, R0539, R0542 and R0543 are run on every old capture with ` vs: off` and on synthetic captures with the new block, **unedited**).

### 7.2 `tests/check_flip_log_grammar.sh` (a new checker; the old ones are not edited)

FG1 in an image whose banner has ` flip-core=on`, every status line holds exactly one `flip: on ...` block and no ` vs:`; FG2 in a boot without the token, exactly ` flip: off` (or ` vs: off` in a capture from before this release); FG3 the cumulative counters are non-decreasing across the boot's status lines; FG4 the checker asserts the field set, the order and the ranges only (`n=4`, `cut` agrees with the banner, `phi` and `hold` constant across the boot, `fanc` and `frt` non-negative where defined), and no relation between counters beyond FG3's monotonicity (a relation such as `fl <= fp` is true of the protocol but is the explorer's to prove, not the grammar's); FG5 `[R0546]` boot lines in order (grant, started, anchored); FG6 a `FATAL flip-mbox` line may end a boot and the verdict says so; FG7 `WARNING flip-stall` and `WARNING flip-anchor` lines are **printed once each and never repeated** (**proposed**; the alternative, latching them on every later status line as R0535's W1 does, is more output for no reading), and FG7 checks that; FG8 a capture that ends inside a status line passes with the verdict saying so. Mutants: a missing field, a reordered field, a decreasing counter, a second block, `cut` disagreeing with the banner, a `vs:` token beside the block.

## 8. The F-rule checker (`tests/check_flip_worker.sh`, `tests/flip_worker_scan.py`)

Usage `bash tests/check_flip_worker.sh [--selftest] <aminds_rpi4_boot.elf>`; front-end as `check_den_worker.sh` (objdump, nm, then the scanner under `python3 -I -B`); the scanner imports the loaders of `tests/den_worker_scan.py` **by path, without editing it**. It prints one line per rule F1-F9 (A84 D2), the reachable functions, the static stack chain (information; bound 2,048 bytes), and the exclusive/LSE census of the whole image (which must equal ADR-0081 D4 rule 7's list). `--selftest` plants and requires **its rule alone** to fail: a PMU `mrs`; an `msr`; a `wfe` in the worker; a `wfe` in the assembly's idle tail; a `blr`; a call to `uart0_puts`; a `movz`/`movk` of 0xFE201000; the mailbox write address built outside `fw_mbox_call`; a `dc zva`; a `tlbi`; a `ldaxr`; a second `bl` in the assembly (the prototype's twelve, `docs/prototype/p3_flip_scan.out`); and, for F9, `#include "uart0.h"`, `#include "aminds/am_machine.h"`, a helper without `always_inline`, `fw_mbox_call` without `noinline`, `msr` text, a call of `memset` (added by Gate 3). The identity case passes. **Run on every image that contains the worker** (the F image, the F-cut-off image, the calibration image) and by `build_flip_images.sh`. In addition `check_den_worker.sh` and its `--selftest` run unchanged on the F image (PROTO P3).

## 9. The calibration image (A84 D9)

### 9.1 Patterns (exact; drawn by core 0 into the four buffers before `start`)

640 x 512, XRGB8888 as the driver writes it (R in the low byte). Buffer 0: columns `c` with `(c / 32) % 2 == 0` white (0x00FFFFFF), the rest black; buffer 1: `((c + 32) / 32) % 2 == 0` white (the complement). Left margin, columns 0-47: the **ruler**, identical in both: a short white tick at every 32nd row and the row number in 8x8 digits (scaled x2) every 64 rows, drawn over a black block. Top-left, columns 48-239, rows 0-47: the **step label** ("STEP nn", 3x scale), drawn into buffers 0 and 1 at each step boundary (it may tear; it is a label). Buffers 2 and 3: a full-screen digit "2" and "3" (used by step 0 only).

### 9.2 Program

Start: framebuffer init (request 2,048 rows; print the grant); fill; `fc_start` with `mode=CAL`; print `[R0546 CAL] anchored`. **Step 0** (grant test): offsets 0, 512, 1,024, 1,536 shown 2 s each, repeated twice; print the echoed y of each. **Steps 1-21**: `phi = -10,000 + 1,000 (step-1)` us, **12 s each** (600 flips of alternating buffers 0 and 1), each begun by a re-anchor; at each step's end core 0 reads the stat cell and prints `[R0546 CAL] step N/21 phi=P fl=N fskew=a/b/c frt=N fL=N fanc=N fsync=N`; after step 21 the table is printed and the sweep restarts at step 1 (no end). The UART lines are the only core-0 output after `start`.

### 9.3 The reading (`flip_cal_reading.py`, with a Perl second reader `flip_cal_reading_2.sh`; both with `--selftest` on synthetic captures)

Inputs: the UART capture and a CSV `step,photo,seam_row[,note]` that **the session** writes after reading Francesco's photographs by the ruler (a photograph with no readable seam is `none`; one with a seam outside the ruler is `edge`). Outputs, **nothing judged**: per step the seam row's mean, range and number of photographs; `fskew`, `frt`, `fL`, `fanc` from the UART; then the **decision rules of A84 D11** applied literally — the least-squares fit of seam row against `phi` over every window of 8 consecutive steps (slope, residual), the 6-step band test, the interval *U* of `none`/`edge` steps, *J*, the stop conditions S1-S5 — and a **proposed annotation A-1** (hold, `phi`, thresholds inside their bounds) printed as text for the session to review; the script writes no number into any source.

### 9.4 Run sheet (a) (Italian, `tests/target/run_sheet_a.md`, at Gate 3; the content)

Prima di accendere: la scheda SD con l'immagine di calibrazione (nome e sha256 stampati dalla ricetta), `config.txt` invariato; il cavo seriale e `picocom` come nelle sedute precedenti; **telefono pronto per le foto, schermo ben visibile, otturatore veloce (luce normale, nessun flash, nessuna "modalità notte")**; acceso il Raspberry, si apre la cattura. Che cosa vedrà: il passo 0 (quattro schermate con le cifre 0, 1, 2, 3: dica se le vede in ordine); poi 21 passi di 12 secondi, ognuno con il numero in alto a sinistra e un righello a sinistra; sullo schermo strisce verticali che si invertono a ogni quadro. **Che cosa fare:** per ogni passo almeno **due foto**, con il numero del passo e il righello nell'inquadratura; se una foto non mostra uno scatto netto, ne faccia un'altra; il giro ricomincia da solo, può rifare un passo. Alla fine spegnere, mandare le foto e la cattura. **Nulla viene giudicato**; è una misura. Dire: il firmware è lo stesso? (la sua parola, come a ogni seduta). Che cosa dire se qualcosa va storto (nessuna immagine, schermo fisso, righe di errore sulla seriale): non ripetere, mandare la cattura.

## 10. The numbers, and the annotation procedure (A84 D11)

After sitting (a): the session reads the photographs into the CSV (SPEC 9.3), runs both readers (they must agree), applies D11's rules, writes **annotation A-1** into `docs/adr_0084.md` (the table, the rule applied to each number, the values, and the sentence "set by the session within the bounds of D11, Q7 (a)"), commits the constants (B1), and copies them into run sheet (b) in a box "Valori fissati dalla seduta (a) — può porre il veto prima di accendere". If any stop condition S1-S5 holds, **no number is set**: the session writes the finding, stops, and the release returns to Francesco (A84 D10). A number changed after a capture of sitting (b) exists is a finding, not an edit.

## 11. The product image, sitting (b), and the rule

### 11.1 Images (`tests/target/build_flip_images.sh <commit> [out-dir]`, from a clean clone outside every work tree, ROM and diskettes read in place, fresh named directories, names of equal length)

| arm | image name | options | diskette | build dir |
|---|---|---|---|---|
| **F** | `r0546-bench-f` | `-DAMINDS_KICKSTART_ROM=<rom> -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON` (and `-DAMINDS_SMP_CORES=ON`, the default) | per title | `build-r0546-f-<title>` |
| **S** | `r0546-bench-s` | built from `6c5b1c34` exactly as R0543's `build_bench_images.sh` does (a second clean clone), **never from this commit** | per title | `build-r0546-s-<title>` |
| **H** | `r0546-bench-h` | R0544's `build_hash_images.sh <commit>` with the amended check (SPEC 12.4): `-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON` | *Capricorn One*, *Workbench 1.3* | `build-r0546-h-*` |
| F-cutoff (optional) | `r0546-bench-g` | F with `-DAMINDS_FLIP_CUT=OFF` | *State of the Art* | `build-r0546-g-sota` |
| cal | `r0546-bench-c` | `-DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON` (no ROM) | none | `build-r0546-cal` |

The script prints each `kernel8.img` sha256 into `tests/target/bench_images_r0546.txt` (the table the reading script quotes with `--images`) and runs `check_flip_worker.sh` and `check_den_worker.sh` on every F, G and cal ELF.

### 11.2 The boots (Francesco's alone; the session writes the run sheet and stops)

| # | arm | title | stop | what he does |
|---|---|---|---|---|
| 1-3 | F | *State of the Art* 180 s; *Capricorn One* 205 s; *Workbench 1.3* 200 s | as listed | look at the **named scenes**; note tearing and anything wrong with picture or sound |
| 4-6 | S | the same three | as listed | no judgment; the control (A-Q2 (a)); with (b), only boot 5 |
| 7-8 | H | *Capricorn One*, *Workbench 1.3* | 3,100 `[BH]` lines or 205 s | none; cold boots, stop by power-off |
| 9 (optional) | G | *State of the Art* | 180 s | only if his statement on boot 1 is "less" or "as before" |

Order: F first (the picture while fresh), then S, then H. After boot 3 the run sheet asks him to **write his statement** (SPEC 11.5) before continuing.

### 11.3 The rule script (`flip_sitting_rule.py`; Perl second reader `flip_sitting_rule_2.sh`; both with `--selftest`; mutants in `mutate_flip_rules.sh`)

It imports by path, without editing them, R0543's `default_flip_rule.py` (the capture strip and the two grammar checkers), R0544's `speedup_reading.py` and `board_oracle_rule.py`, and runs the new `check_flip_log_grammar.sh`. **Validity V1-V8** (analogues of ADR-0082 D6's): complete to the stop; grammar; each F capture is the F image (banner tokens ` flip-core=on flip-cut=on`, a `[R0546] flip core: started` line, ` smp=3/3`, no `cores:` block, no research token); each S capture is R0543's S; `throttled=0x00000000` everywhere; the firmware is his word; equal `disk=` and equal-length names; state equality at every common `t` for the eight fields of ADR-0082 D8 (V7); output counters not worse. Then **F1-F6 per A84 D12.3** with the numbers of annotation A-1, each printed per window with the first violating window; F5 reuses R0543's tier-1 arithmetic (`default_flip_rule.py` imported) and the H boots' `board_oracle_rule.py`; the speedup reading is run by `speedup_reading.py --c-name r0546-bench-f --s-name r0546-bench-s --shipped-commit <commit> --images tests/target/bench_images_r0546.txt` with R0540's and R0543's committed captures for R and P (ADR-0083 D1.9); its AMBIGUOUS exit 4 is **reported to Francesco**, not run again (ADR-0083 A-Q1 (xv)). **F7 is read from `statement.txt`** (SPEC 11.5), never inferred. Exit codes: 0 PASS (pending his words if absent), 1 invalid capture, 3 STOP, 4 PARTIAL/AMBIGUOUS, 2 usage. A hang, a `FATAL`, a `WARNING`, a `[FAIL]`, a hash difference or a constant `wk` on an F or H boot is a **STOP with a finding, never a repeat**; capture damage, a wrong diskette and a non-zero `throttled` make an invalid boot, repeated. The cut-tail rule ("R0542 riga tagliata: a.") and the picocom rule ("D1 a") are carried over.

### 11.4 The pass (A84 D12.4) and the partial

PASS = F1-F6 on the three F captures, the Oracle boots PASS, **and** `statement.txt` says the tearing is gone on the named scenes and picture and sound are as usual. PARTIAL (his "less"): reported to Francesco, never accepted by the session; the default stays OFF. STOP: his "as before", "worse", or any difference in picture or sound. Silence is not consent: no `statement.txt`, no PASS.

### 11.5 `statement.txt` (fixed keys, so the script reads words, not prose)

`sota_tearing: gone|less|as-before|worse`, `capricorn_tearing: ...`, `wb13_tearing: ...`, `picture_sound_usual: yes|no`, `firmware_same: yes|no`, `note: <free text>`; for the optional boot `g_sota_tearing: ...`. The session copies his own words in `note` verbatim, in Italian, with his message.

### 11.6 Run sheet (b) (Italian, `tests/target/run_sheet_b.md`, at Gate 3; the content)

The same preamble as (a); the **box of values fixed by sitting (a)** (`phi`, `hold`, thresholds) and the sentence that he may veto before booting; the nine boots as a table with the image names and sha256, the disk, the stop, and for each F boot **the named scenes with the time to look**: *State of the Art* `t` = 155-190 (stop at 180: look from 155), the dancers' finale and the words at the start; *Capricorn One* and *Workbench 1.3* at the desktop and in motion; the capture commands; after boot 3 the form of `statement.txt` in plain Italian ("il tearing, sulla scena X, è: sparito / meno / come prima / peggio"); the S and H instructions as in R0543's and R0544's sheets; "non ripetere una seduta che si ferma: mandare la cattura". Stated at the top: this sitting is also the milestone's acceptance on the final image (ADR-0083 A4 b).

## 12. Builds, identity, the frozen assertions

### 12.1 The machine diff (D15.3)

`git diff 62c53946 <commit> -- src/machine include reference third_party tools` is **empty** (checked by `build_flip_images.sh` and at Gate 4); `git diff --stat 62c53946 <commit> -- src/hal/rpi4` is the declared change set only (SPEC 12.4's list). If a path under `src/machine`, `include` or `reference` must change, **Gate 3 stops and says so.**

### 12.2 Byte identity of every image that must not change (Part A, before B3)

R0541's method (`default_identity.sh`'s shape): for the matrix {plain, `ks` with the ROM, `ks` cores OFF, `ks` cores ON default, C typed, H, W, K, the three bench variants, `-DAMINDS_LAYOUT=pin`} built at `62c53946` and at A4 in fresh directories, `kernel8.img` and the ELF **equal** with `AMINDS_FLIP_CORE`, `_CUT`, `_CAL` all OFF (the default through Gate 3). The images with the options ON differ and carry the witnesses. Part B changes the shipped image on purpose; its proofs are SPEC 12.1, 13 and the frozen suite.

### 12.3 Frozen assertions amended where they live (each annotated "R0546 / ADR-0084", in the commit that changes the shape)

`check_component_observation.sh` R16 (g) (i)/(ii) and R17/R18 reader lists and row (7d)'s exact list; `r0542_frozen_view.py` (the fourth layer: R0546's declared patch of `CMakeLists.txt`, pinned by sha256, reverse-applied before R0543's; the existing chain unchanged); `check_cores_default.sh` (terms, matrix rows, CD7 lists), `check_cores_options.sh` (rows for refusals 14-20); the boot-image check's `.bss` rule only if its formula leaves the range. The declared hunk's pin and B12's pin of `check_component_observation.sh` move with their files; the previous pins are recorded in the annotation.

### 12.4 R0544's tools (A84 D12.7)

`build_hash_images.sh` and `speedup_reading.py` (`FLIP_BASE` and `git_same_machine`) replace `-- src include tools third_party reference` by two checks: `-- src/machine include tools third_party reference` empty, and `git diff --name-only f4a805f8 <commit> -- src/hal` a subset of `tests/target/declared_hal_files_r0546.txt` (this release's list: the files of SPEC 2.1). Each tool's `--selftest` gains the case "a changed `src/machine` file is refused" and "a `src/hal` file outside the list is refused"; the edits are annotated "R0546 / ADR-0084".

### 12.5 The deletion (B3)

`vs_calibrate`, `vs_poll`, `vs_flip_now`, `vs_status`, `g_vs`, the `VS_*` constants, the calls in `ks_drain`, `gov_field_at`, `ks_on_start`, the options `AMINDS_VSYNC_ALIGN` and `AMINDS_VSYNC_LEAD_US`, refusal (13), the D1.1 term and CD7 exemption, the matrix rows; `AMINDS_VSYNC_PROBE` stays. **Before B3 is committed** Gate 3 greps every committed checker and rule script for `vs:` (none pins it: PROTO checked `check_flip_grammar.sh`, `check_cores_log_grammar.sh`, the R0544 scripts) and runs each on its old captures after the change.

## 13. The acceptance list (what Gate 4 reads on the host before Francesco sits)

13.1 `verify` green at every commit; the checks of SPEC 12.3 green. 13.2 T-EXPLORE, T-RANDOM, T-THREADS (+TSAN), T-STEADY, T-MUT: SPEC 3.5's figures. 13.3 `check_flip_worker.sh [--selftest]` and `check_den_worker.sh [--selftest]` on the F, G and calibration ELFs. 13.4 `check_flip_log_grammar.sh` and its mutants; the four old grammar checkers on all old captures and on a synthetic ON capture. 13.5 `check_flip_mbox.sh` and its mutants. 13.6 T-CUT. 13.7 the OFF identity table (Part A) and the empty diff. 13.8 the host Oracle at epsilon = 0 with cores on (`oracle_cores.sh`, 233/233) and the 3,200-field host export of each title (the H prerequisite). 13.9 the reading scripts' `--selftest` and mutants, each with its second reader agreeing on synthetic captures. 13.10 the image build recipes run end to end in scratch directories (no sitting). 13.11 the stage of the calibration image builds, links and passes F1-F9 and W1-W9 (it cannot be run).

## 14. What Gate 2 should attack, and what is unsettled

**Attack:** (1) A84 D4.5's hold argument and the claim that `MUT_BUSY_LATE` is equivalent; (2) A84 D4.1's evidence for "N = 4, not 3" (a model, not a measurement) and the fallback when the grant is below four; (3) A84 D5.3's re-anchor schedule and the skip when `phi < 0`; (4) whether `ks_cut` inside the inline drain (E-PRES-FULL) is truly non-blocking and whether R16 (g)'s Form H pins survive its hook; (5) the closed-world check of the mailbox (M1-M5) against a caller reached through a function pointer or the stage tables; (6) D11's decision rules (are the slope, residual and band thresholds derived or fitted? **they are the author's, from the geometry, not from data**; Gate 2 should judge them before sitting (a) shows data, which is the only time they can be judged honestly); (7) the pass rule's F2 and F4 against what a beating field cadence really does (R-FLIP-JITTER); (8) the amended path check of D12.7; (9) the fourth declared-hunk layer; (10) D13's wording of the latency against ADR-0052.

**Unsettled, named, not decided:** (a) the application model of the offset, the tag's latency, the round trip, the grant of four buffers, the slope of rows per millisecond — all measured by sitting (a); (b) whether the photographs' exposure lets a seam be read (R-FLIP-CAMERA); (c) whether the explorer's exhaustive runs join `verify` (SPEC 3.5) — root `CMakeLists.txt` stays untouched by default; (d) the real-time behaviour of core 0 with a third core spinning (thermal, `throttled`) — only F5 reads it; (e) the CEA timing of mode 19 and the 800 us blanking are the project's figure, not from an authorised source; (f) the exact form of `statement.txt` is the session's, not his; (g) the distribution of the publication phase against the targets (F4's 2 % is a bound, not a prediction); (h) the `AM_CORES_FLIP_CUT` hook's behaviour when a step spans two wraps (C-PRES-2WRAP: none on the three titles; the closing list holds up to three buffers); (i) whether the dormant code's deletion should instead be a separate release after the sitting (it changes the shipped image's layout: R0460's 6.3 % layout lottery applies to the acceptance reading, as A84 D12.5 says).
