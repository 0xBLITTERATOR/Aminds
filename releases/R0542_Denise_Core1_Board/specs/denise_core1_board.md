# SPEC - R0542 Denise's replay on core 1, the board half (Gate 3's specification)

**Status:** PROPOSED with ADR-0081 (**revision 2.1**, R0542 Gate 1 revision after Gate 2 attempt 2, 2026-10-12, Sonnet 5.5; revision 2 was the revision after attempt 1, revision 1 was Gate 1's). *[rev 2.1: marks `[rev 2.1: ...]` show every change of this revision (CA-CE and the eleven notes); the revision log is ADR-0081's.]* *[rev 2: marks `[rev 2: ...]` show every change; the revision log is ADR-0081's. B1 (the observation wiring) is section 5.5 and ADR-0081 D17; C1-C8 and the 14 notes are marked where they apply.]* Normative for Gate 3 **once Francesco ratifies A-Q1**; until then it is a draft, and where it and ADR-0081 disagree ADR-0081 wins (and this file is fixed). It carries **no decision that is not a numbered item of ADR-0081's A-Q1** (items (lxv), (lxvi) and (lxxix) wait for A-Q2 and A-Q3): it implements D1-D16 and says how. Authority order while the release is open: Manifest -> Release Document -> ADR-0079, ADR-0080, ADR-0081 -> this specification -> the acceptance tests -> the code.

**Base:** `main` at `9e91961e` (R0541 frozen at `341e985e`). **Branch:** `r0542-gate3`, pushed, based on `main` (ADR-0081 D15). **Nothing here is run on the board by the session**: the session builds, scans and tests on the host, writes the run sheets, and stops at each sitting (CLAUDE.md).

**Citations.** ADR-0081 = "A81 Dn"; ADR-0080 = "A80 Dn"; ADR-0079 = "A79 Dn"; Gate 0 = "G0 n / F-x"; the prototype = "PROTO P1-P3" (`docs/prototype/`).

**Two ordered parts of one Gate 3** (A81 D15): **Part A** = sections 2-5 (the host function and tests, the worker and its checks, the board options, the hash and forced-wait images, `[BF]`, `board_compare.sh`, the grammar for H and W, run sheet (b)); **Part B** = section 6 (the PMU pair, the K cell, the K image, its instrument, the rule script, run sheet (c)). Section 7 is the declarations; section 8 the acceptance list; section 9 what Gate 2 should attack.

---

## 1. Scope, order, and the evidence per part

### 1.1 What is built

`src/machine/am_cores.c` and `include/aminds/am_cores.h` (one function); `src/hal/rpi4`: `smp_entry.S` (one branch, under the option), new `smp_den_worker.S`, `smp_den_ctx.[ch]`, three wrapper units, `smp_den_k.h` *[rev 2, C6]*, `board_cores.[ch]` (the printers and the K accumulators; *[rev 2, B1]* **it takes no machine pointer**), `am_pmu_rpi4.[ch]` (the pair, under the K option), `am_fb_rpi4.c` *[rev 2, B1: the frame-hash tap, under `AM_CORES_FRAME_HASH`]*, `board_hash.[ch]` (`[BF]`, the frame-hash routine), `guest.c`, `main.c`, `CMakeLists.txt`, comments of `mmu.h` and `link.ld`; `tools/board_compare.sh`; `tests/` (new checks, amended checks: A81 D16); `releases/R0542_Denise_Core1_Board/tests/` (the release's own new tests: `host/`, `target/`; CLAUDE.md: a release's NEW tests go in its own `tests/`).

### 1.2 What is not

The default's flip; any other component on a core; the GIC; `reference/`; the Manifest; the Roadmap; a sitting of image C; the milestone's closing speedup sitting; *Workbench 1.3* for the tripwire; `src/machine` beyond `am_cores_worker_step`.

### 1.3 The commit order of Gate 3 (every commit keeps `verify` green: a test whose text pins the old shape is amended in the commit that changes the shape - R0541's Gate 4 recorded four commits that did not)

**Part A**
1. **A1** `am_cores_worker_step` and `am_cores_worker_run` as its loop; CS3 and mutant 12's anchors amended where they live; R0541's host tests rerun (2).
2. **A2** the board options, the thirteen refusals *[rev 2, N2]*, `-fno-lto` for `am_cores.c`, `-mno-outline-atomics` image-wide, the size assertion and the comments (4.1-4.2); `check_smp_flip.sh` F1 amended; the identity script (`cmp` of the eight default images) run.
3. **A3** the descriptor unit, `smp_den_worker.S`, the entry branch, the neutral wrapper, the stack paint, `main.c`'s fill; `check_smp_release.sh` R4/R13-R15 and `check_smp_barrier.sh` B7 amended; the host test of the real assembly worker (2.3).
4. **A4** `tests/check_den_worker.sh`, its scanner, `--selftest`, the mutants (3.4).
5. **A5** the hash image: no window, the frame-hash tap in `am_fb_rpi4.c`, the `[BF]` routine and its host test, **the host end-to-end test of `[BF]` (4.3, C8: it passes before run sheet (b) is written)**, the `cores:` block, the `FATAL` printer, the deadline hook, the stage wiring (5.5); `check_board_hash.sh`; *[rev 2, B1]* **`check_component_observation.sh` is run unedited (OFF view: no finding) and, if A-Q2 is answered (a), row (7c) is extended to read all of row (17)'s rules (R16, R17, R18, R17 (e), R19) in the ON view and to require exactly ADR-0081 D17.4's list (5.5.3) *[rev 2.1, CA]*; no text of R16, R17 or R18 is edited, and the text of row (7c) is.**
6. **A6** the forced-wait wrapper and option (4.1, 4.3).
7. **A7** `board_compare.sh` step 6, `--selftest`, the planted wrong colour word, the golden capture (4.4).
8. **A8** `check_cores_log_grammar.sh` (H and W parts), `cores_sitting_rule.py b` with `--selftest` and mutants, `build_bench_images.sh`, the run sheet (b) (4.5-4.7). **Stop: Part A is ready; Francesco may sit (b).**

**Part B**
9. **B1** the PMU pair and its probe; the K wrapper; the K cell (6.1-6.3).
10. **B2** the K instrument: the class switch, the field-end reads, the accumulators, the status block and the `[CK]` lines; `tests/check_cores_board_structure.sh` with its mutant (6.4-6.5, 6.8).
11. **B3** the grammar's K parts; `cores_sitting_rule.py c` with `--selftest`, mutants and a second reader (6.7).
12. **B4** the run sheet (c) (6.9). **Stop: ready for sitting (c).**

### 1.4 Evidence the Gate 3 report brings

Part A: `verify` green on every commit; R0541's host tests unchanged and passing with `am_cores_worker_step` (2.2) and with the real assembly (2.3); `check_den_worker.sh` and its mutants on the linked ELF of images C, H, W; the `cmp` of the eight default images; `check_cores_log_grammar.sh` on a synthetic capture; `board_compare.sh --selftest`; the images' sizes and sha256. Part B: the same for K, `cores_sitting_rule.py c --selftest`, the structural check and its mutant, a synthetic K capture through the grammar checker and the rule script.

---

## 2. Host: `am_cores_worker_step` and R0541's tests (Part A, commit A1)

### 2.1 The function (A81 D1; PROTO P1 recorded its first form, `docs/prototype/am_cores_step.patch`)

```c
/* include/aminds/am_cores.h, under AM_CORES */
unsigned am_cores_worker_step(am_cores_t *c);   /* replay serial replayed_serial + 1; 1 replayed, 0 none pending; never waits */
unsigned am_cores_worker_run(am_cores_t *c);    /* unchanged: n = 0; while (am_cores_worker_step(c)) n++; return n; */
```
`am_cores_worker_step` is the body of one iteration of the loop of `am_cores_worker_run` as R0541 froze it: `r = load_acquire(replayed_serial); p = load_acquire(pub); if (r >= p) return 0; rec = &pool[r % pool_n]; [AM_CORES_CHECK: assert rec->serial == r + 1 && rec->closed]; den->lock_me = 2; reset_only ? am_denise_process_reset_only : am_denise_replay; return 1;`. The comment above `am_cores_worker_run` states the loop; the header comment of `am_cores.h` ("am_cores_worker_run never waits") is extended to the step. `include/aminds/am_cores.h` and `src/machine/am_cores.c` are the only files of `src/` and `include/` that change. With `AM_CORES` undefined both preprocess to the base's text (CS7 unchanged).

### 2.2 The tests that must pass unchanged (PROTO P1: `docs/prototype/p_g1_host_ctest.out`)

R0541's `cores_*` tests: `cores_fa`, `cores_layout`, `cores_queue`, `cores_queue_check`, `cores_merge`, `cores_reset`, `cores_stall`, `cores_teardown`, `cores_teardown_tsan`, `cores_mark`, `cores_sinks`, `cores_switch`, `cores_live` (full), `cores_live_outline`, `cores_live_plain`, `cores_live_tsan`, `cores_wake_lat`, `cores_off_preprocessed_identity`, `cores_structure_check`, `cores_structure_selftest` and `cores_mutants` (28 mutants). The host harness (`tools/refexport/rx_cores.c`) still calls `am_cores_worker_run`. **Two frozen texts pin the old shape and are amended in A1** (A81 D16): `tests/check_cores_structure.sh` CS3 (`am_cores_worker_run` calls only `am_cores_worker_step`; `am_cores_worker_step` calls only `am_denise_*` and `am_cores_check_fail`) and `releases/R0541_Denise_Core1/tests/host/mutate_cores.sh` mutant 12's anchors (a `static` cursor read in `am_cores_worker_step` and incremented before `return 1u`). The message of `tests/check_denise_process_structure.sh` "R0541 ON (18)" is annotated (the `lock_me` assignment moves to `am_cores_worker_step`); the check passes unchanged. *[rev 2, N12: **`cores_mutants` is run in full - all 28 mutants - at Gate 3 and each result reported**; only mutant 12 was rerun at Gate 1.]*

### 2.3 R0541's tests with the real assembly worker (A81 D2, ADR-0080 D15.7; R0536's precedent: the worker assembled for the host)

A new test, `tests/host/test_den_worker_asm.c` of this release, links `smp_den_worker.S` itself (not a copy) with: a host `smp_den_worker_main` (C, the neutral wrapper's body plus a stop check), a host `g_den_ctx` filled with the addresses of a `cores` machine (as `main.c` fills it), a scratch word as the late area (`x26`), and runs R0541's T-LIVE-quick and T-FA scenarios (the harness `cores_harness.h` with the worker thread's entry changed to the assembly). It runs **only on an aarch64 host** (the instructions are aarch64); on another host it prints `SKIPPED: not an aarch64 host` and the verdict of R-HOST-ASM stays open for the board. The assembly has no exit, so the harness stops it *[rev 2, N13: **the primary form is R0536's litmus form - a fixed number of rounds, then the process exits**; `pthread_cancel` of a thread asleep in the assembly's `wfe` is not cancellation-safe by design and is the fallback only]* after the machine is quiesced (`am_machine_cores_stop` has returned: `replayed_serial >= pub`); this is the harness's, never the assembly's, so the assembly stays exactly the board's. *[rev 2, N9: the test also runs the **K body** (with the PMU pair stubbed by host functions of the same names) and the **forced-wait body** in place of the neutral one, so that they meet T-FA and T-LIVE-quick before the board.]* The test also asserts the form the board check pins (3.4 rule 8) on the assembled object and the form of the monitored address (`&cores->P.pub`), and runs a mutant (`b.ne`) whose S-field behaviour is shown by the wake counter. **Unsettled for Gate 3 (named in section 9):** whether the fixed-rounds stop is enough on the CI host *[rev 2: it is the primary form; N13]*.

---

## 3. Part A - the worker and its checks (commits A3, A4)

### 3.1 Files and symbols (A81 A-Q1 (xliii))

| file | content |
|---|---|
| `src/hal/rpi4/smp_den_worker.S` | `smp_den_worker` (the loop of A81 D2.2), `dw_loop`, `dw_run`; assembly only; the only `wfe` of the cores worker |
| `src/hal/rpi4/smp_den_ctx.h`, `smp_den_ctx.c` | `smp_den_ctx_t { uint64_t pub, repl, cores; }`, `g_den_ctx` (128-aligned); `_Static_assert(offsetof(...) == 0 / 8 / 16)` against `CTX_PUB`, `CTX_REPL`, `CTX_CORES` of `smp_layout.h` |
| `src/hal/rpi4/smp_den_worker_main.c` | the neutral wrapper (images C and H) |
| `src/hal/rpi4/smp_den_worker_main_k.c` | the K wrapper (image K) |
| `src/hal/rpi4/smp_den_worker_main_fw.c` | the forced-wait wrapper (image W) |
| `src/hal/rpi4/smp_den_k.h` *[rev 2, C6]* | K only: the K cell's type `k_cell_t`, `g_k_cell`, `g_k_ee`, `g_k_priv`, and the writer helpers `k_accumulate`, `k_publish`, `k_ee_inc` as `static inline __attribute__((always_inline))`; declares no UART, PMU, MMU, framebuffer, audio or storage symbol |
| `src/hal/rpi4/board_cores.h`, `board_cores.c` | HAL printers and the K accumulators (5.5). *[rev 2, B1: it takes **no `am_machine_t`**; its inputs are `board_cores_obs_t` (plain integers) and `am_cores_stall_t` (a record by value), both filled by the stage]* |

Exactly one of the three wrapper units is compiled into an image, the one its options select; each defines the one entry symbol `smp_den_worker_main(am_cores_t *c)`.

### 3.2 The assembly, the descriptor, the constants

The loop is A81 D2.2 verbatim. `smp_entry.S` `smp_idle` (under `AMINDS_SMP_CORES`): `cmp x21, #1; b.eq smp_den_worker` before the existing body; OFF: unchanged. `main.c` fills `g_den_ctx` immediately before `smp_rpi4_release_all()` (`pub = (uint64_t)(uintptr_t)&g_machine.cores.P.pub`, `repl = ...&g_machine.denise.replayed_serial`, `cores = ...&g_machine.cores`; address-of only, no machine state is read) and the K/H/W/C wrappers all read nothing else of the HAL.

**The stack paint** is the first act of `smp_den_worker_main`'s caller: in `smp_den_worker` before `dw_loop`, a short loop stores `SMP_STK_PATTERN` over this core's own stack region below the live frame (the stack is `g_smp_stack`'s 16 KiB slice for the core, above the canary: `smp_layout.h`); the exact bounds are `smp_layout.h`'s symbols for the core. Core 0 reads the high-water mark (the lowest address no longer holding the pattern) at the status print. The canary rules of `check_smp_release.sh` (R16 there) are not changed: core 1 writes only core 1's slice.

**The constants W9 uses** (rules 1 and 5): the allowed system registers of rule 1 are `cntpct_el0` everywhere, and, in K images and inside the two pair functions only, `pmccntr_el0`, `pmcr_el0`, `pmcntenset_el0`, `pmovsclr_el0`, `pmccfiltr_el0`, `pmceid0_el0`, `pmevcntr0_el0` ... `pmevcntr5_el0`, `pmevtyper0_el0` ... `pmevtyper5_el0` (the registers `am_pmu_rpi4.c` itself uses). Rule 5 forbids a literal (a `movz`/`movk` sequence, a literal-pool word, an `adrp` page) with a value in `0xFE000000-0xFFFFFFFF` in the C range *[rev 2, N7 (§6.4): the window is `MMU_DEVICE_BASE` (`src/hal/rpi4/mmu.h:69`, `0xFE000000`; the PL011, the mailbox, EMMC2 and the interrupt controllers are all at or above it); rev 1's `0xFC000000` and "the PMU's MMIO block" were unsourced - **no HAL header defines a PMU MMIO base**: the PMU is reached by system registers, which rule 1 polices (A72 TRM per-core PMU map, R0533's excerpt: offsets only)]*.

### 3.3 The allow-list (rule 4), fixed

`am_cores_worker_run`, `am_cores_worker_step`, `am_denise_replay`, `am_denise_process_reset_only`, `am_denise_reset`, `den_apply_entry`, `den_collide_rebuild`, `den_replay_range`, `den_fold`, `am_lock_take`, `am_lock_try`, `am_lock_drop`, `memcpy`, `memset`; in K images also `am_pmu_rpi4_worker_begin`, `am_pmu_rpi4_worker_read`. Clone suffixes (`.lto_priv.N`, `.constprop.N`, `.isra.N`, `.part.N`, `.cold`) are resolved to the base name. The root `smp_den_worker_main` is the range's entry and not itself a target. PROTO P3 (`docs/prototype/p_g1_w9.out`): both wrappers reach 10 functions, all in the list. *[rev 2, C6: the wrappers' own helpers (`k_accumulate`, `k_publish`, `k_ee_inc`, `lfsr_next`, `cntpct`) are not on the list because they are never call targets: each is `static inline __attribute__((always_inline))` (rule 9 checks it), so under `-flto` none can stay out of line; an `always_inline` that cannot be inlined is a compile error.]*

### 3.4 `tests/check_den_worker.sh` (A81 D4)

A shell front-end and a Python scanner (`python3 -I`), in the form of `check_log_grammar.sh` and `check_pmu_confinement.sh`. Inputs: the linked ELF of an image (`objdump -d`, `nm`), the image kind (`C|H|W|K`, from the ELF's banner string or an argument), and the sources. Output: one line per rule, `[PASS]`/`[FAIL]`, exit 1 on any failure. The rules are A81 D4's 1-9:

| rule | what the scanner does | mutant that kills it |
|---|---|---|
| 1 | every `mrs`/`msr` in the range is `cntpct_el0`, or (K) a register of 3.2 inside one of the two pair functions | a PMU `mrs` in the neutral wrapper; one in the K wrapper |
| 2 | no `svc hvc smc sev sevl wfi` and no `wfe` in the range | a `wfi`; a `wfe` |
| 3 | no `br`, no `blr` in the range | a `blr` (a function pointer) |
| 4 | every `bl`/`b` target (and `b.cc`/`cbz`/`tbz`) is a function in 3.3 | a call to `uart0_puts`; a callee inlined |
| 5 | no literal in the peripheral window (`0xFE000000` up) | a `movz/movk` of `0xFE201000` |
| 6 | no `__aarch64_*` symbol in the image (`nm`) | a reference to `__aarch64_swp4_acq` |
| 7 | exclusive-pair and LSE instructions only in `am_lock_take`, `am_lock_try`, and (whole image) the one `ldaxr` of `dw_loop`; *[rev 2, N12, C1]* the scan covers the byte, half-word and pair forms (`ldxrb ldaxrh ldxp ldaxp stxp stlxp`...) and the LSE forms, on **all of C, H, W and K, each linked with the ROM** | a `ldaxr` in `am_denise_replay`; a byte `ldxrb`; a K-cell `seq++` on an `_Atomic` |
| 8 | the assembly's form: `ldar xA,[xR]; ldaxr xB,[xP]; cmp xB, xA; b.hi; wfe; ...; b dw_loop`; the compared register is the `ldaxr`'s; the address register is loaded from `CTX_PUB`; exactly one `bl` | `b.ne`; the address loaded from `CTX_REPL`; a second `bl` |
| 9 | source rules: W4's include set in the three wrappers *[rev 2: plus `smp_den_k.h` in K]*; none names a UART, PMU (K wrapper: only the pair), MMU, framebuffer, audio or storage symbol; *[rev 2, C6]* every function a wrapper unit defines other than `smp_den_worker_main` is `static inline __attribute__((always_inline))` | an `#include "uart0.h"` in a wrapper; `mrs` text in the K wrapper; a helper without the attribute |

`--selftest` plants each mutant in a copy of the listing or sources and requires its named rule (and no other) to fail; the identity case (no mutant) must pass on each of the images the check is given. The check is run on the linked ELF of **every** cores image built (C, H, W, K) by `build_bench_images.sh` and by the identity script's cores configurations. The frozen assertions of ADR-0074 D8.1-D8.2 are amended where they live (A81 D16): `check_smp_release.sh` R4 (no `bl` in `smp_entry.S` ... is replaced under the option by: the only `bl` of the file's worker is in `smp_den_worker.S`), R13-R15 and the idle-loop shape of R14 (`smp_idle` has the `cmp x21, #1; b.eq` form under the option), `check_smp_barrier.sh` B7 and the rules that pin `smp_entry.S` unchanged (the pin holds with the option OFF; with it ON the file's diff is exactly that branch).

### 3.5 The wrappers' code (shapes)

*[Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."), Amends A1-12, for the W image: see section 10.1 below.]*

*Neutral* (`smp_den_worker_main.c`): `#include <stdint.h> <stddef.h> "aminds/am_cores.h"`; `void smp_den_worker_main(am_cores_t *c) { (void)am_cores_worker_run(c); }` (PROTO: `p_wrapper_neutral.c`).
*Forced-wait* (`smp_den_worker_main_fw.c`; *[rev 2, C6]* `lfsr_next` and `cntpct` are `static inline __attribute__((always_inline))`): `for (;;) { d = lfsr_next() % 4697u; t = cntpct(); while (cntpct() - t < d) {} if (am_cores_worker_step(c) == 0u) break; }` with `lfsr_next` the 32-bit Galois LFSR of A81 D13.3 (state in a static of the unit, seed `0x0000ACE1`, `x = (x >> 1) ^ (-(x & 1u) & 0x80200003u)`), `cntpct()` = `isb; mrs ..., cntpct_el0` (PROTO: `p_wrapper_step.c` is its shape with a different LFSR). *K*: 6.1.

---

## 4. Part A - the board: options, images, `[BF]`, comparison, run sheet (b) (commits A2, A5-A8)

### 4.1 Options, refusals, banner, matrix (A81 D6)

*[Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."), Amends A1-12, for the W image: see section 10.2 below.]*

`src/hal/rpi4/CMakeLists.txt`: `option(AMINDS_SMP_CORES ... OFF)`, `option(AMINDS_CORES_K ... OFF)`, `option(AMINDS_CORES_FORCE_WAIT ... OFF)`. With `AMINDS_SMP_CORES`: `add_compile_definitions(AM_CORES=1)` *[rev 2, B1: and, with `AMINDS_BOARD_HASH` too, `AM_CORES_FRAME_HASH=1` - the H and W images only]*, `add_compile_options(-mno-outline-atomics)` and `add_link_options(-mno-outline-atomics)` (every unit and the link line), the sources `src/machine/am_cores.c` (with `set_source_files_properties(... COMPILE_OPTIONS "-fno-lto")`), `smp_den_worker.S`, `smp_den_ctx.c`, `board_cores.c` and the one wrapper unit; with `AMINDS_CORES_K` also `AM_CORES_SWITCH=1` and the K sources; *[rev 2.1, CE (ii): with `AMINDS_CORES_FORCE_WAIT` also `AM_CORES_FORCE_WAIT=1` - a new compile definition, read by `board_cores.c` alone to print `kind=w`]*; the banner's configuration string gains ` smp-cores=on`, ` cores-k=on`, ` cores-fw=on`.

**The thirteen refusals** *[rev 2, N2: was eleven]* (`message(FATAL_ERROR ...)`, each saying what to type; wording in the style of R0535/R0539): (1) `CORES` without `AMINDS_SMP` (`type -DAMINDS_SMP=ON`); (2) with `AMINDS_SMP_BARRIER`; (3) with `AMINDS_SMP_FAULT_TEST`; (4) with `AMINDS_SUBSTRATE_PROBE`; (5) with `AMINDS_ENGINE_PROFILE`; (6) `CORES_K` without `CORES`; (7) `CORES_K` without `AMINDS_KICKSTART_ROM`; (8) `CORES` without `AMINDS_KICKSTART_ROM`; (9) `CORES_K` with `AMINDS_BOARD_HASH`; (10) `FORCE_WAIT` without `CORES`, without `AMINDS_BOARD_HASH`, or with `CORES_K`; (11) `AMINDS_SMP=ON` with `AMINDS_BOARD_HASH=ON` without `CORES` (the existing refusal at `CMakeLists.txt:555-557`, its condition becoming `AMINDS_SMP AND NOT AMINDS_SMP_CORES`, its text keeping ADR-0078 D2 and adding "R0542: or give -DAMINDS_SMP_CORES=ON"); *[rev 2, N2]* (12) `CORES` with `AMINDS_LAYOUT` other than `default` (`type -DAMINDS_LAYOUT=default`: the `pin` layout's link script does not know the new units; `align64` is the known-bad candidate); (13) `CORES` with `AMINDS_VSYNC_ALIGN=ON` (`type -DAMINDS_VSYNC_ALIGN=OFF`: a deferred flip on core 0 in a cores image) *[rev 2.1, N10: rev 2 refused `CORES_K` only; H, W and C with it are combinations nobody sits (R0535's rule), so every cores image is covered]*. `check_smp_flip.sh` F1 (the refusal texts) is amended. A configure test (in this release's `tests/host/check_cores_options.sh`) configures the thirteen refusals and the accepted combinations of 4.1's matrix and asserts each message and each success.

**The matrix:**

| image | options | for | sat | W9 scan |
|---|---|---|---|---|
| the eight defaults | none new | unchanged | no | n/a |
| **C** | `-DAMINDS_SMP_CORES=ON` + ROM | the future default's code | **no** | yes |
| **H** | `-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON` + ROM, *State of the Art* | (b) boots 1-2 | yes | yes |
| **W** | H `-DAMINDS_CORES_FORCE_WAIT=ON` | (b) boots 3-4 | yes | yes |
| **K** | `-DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON` + ROM, *Capricorn One* (and *State of the Art*) | (c) | yes | yes (K rules) |

### 4.2 The default images are byte-identical (A81 D6.4; ADR-0080 D1.4)

R0541's `offbuild_identity.sh` is rerun by name (it is disabled in `verify` because it needs the Arm toolchain and the ROM; the ROM is read in place): `check` against `releases/R0541_Denise_Core1/tests/host/baseline_hashes.txt`: the eight configurations (`plain`, `ks`, `hash`, `probe`, `off-plain`, `off-ks`, `k-bar`, `k-fault`), `kernel8.img` **and** the ELF `cmp`-identical to the base's. A failure is a Gate 3 defect (the only expected cause is a `__LINE__`-bearing string reaching a default image through an edited line; the edit is restructured, A81 D6.5). The grammar checker's OFF-boot rule (5.4) asserts that a default image's status line holds no `cores:` field and that no `[CK]`/`[BF]` line appears.

### 4.3 The hash and forced-wait images (A81 D8, D13)

*[Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."), Amends A1-12, for the W image: see section 10.3 below.]*

- **No window (H, W).** *[rev 2, B1: by `main.c`, not by a stage edit]* `main.c`'s call `guest_set_present_window(...)` is wrapped in `#ifndef AM_CORES_FRAME_HASH`; with it undefined for the call, `g_ks_win_pers` stays 0 and `guest_run_kickstart`'s existing test (`g_ks_plog != NULL && g_ks_win_pers != 0u`) skips `am_machine_present_window`. The existing hash image without cores keeps its behaviour. Every other cores image calls the window **before** `am_machine_cores_start`.
- **The frame-hash tap in the framebuffer sink** *[rev 2, B1; rev 1 had a standalone `bh_frame_sink()` passed as `disp`, which R16 (g) (ii) refuses]*. `am_fb_rpi4.c`, under `AM_CORES_FRAME_HASH`: `fb_on_line`'s **first statement** is `if (line != NULL) bh_frame_row(line->vpos, line->units, line->flags, line->colour);` (before the `ready` and window returns: every delivered row, as the exporter's `on_line`), and `fb_on_frame` calls `bh_frame_end()`. `board_hash.c`, under the same macro: `bh_frame_row` folds `(vpos, units, colour[units])` into the running FNV-1a 64 (`vpos` taken as 0 for a row whose `flags` bit 0 is set), counts `lines`; `bh_frame_end` sets the flag. Neither prints or calls anything but the hash and the flag. `am_fb_rpi4_sink`, `main.c`'s `g_fb_sink = am_fb_rpi4_sink(&g_fb);` and the call `guest_run_kickstart(&g_machine, &g_fb_sink, ...)` are unchanged (R16 (g) (i), (ii)). **The H and W images draw**, as the existing R0522 hash image does; nothing about the picture is judged (N6 does not arise). *Audio:* the existing audio sink stays attached as in the R0522 hash image. *[rev 2, N8: `bh_frame_row`, `bh_frame_end`, `bh_frame_emit` and the tap are all under `AM_CORES_FRAME_HASH`, so the default `hash` image of the eight is byte-identical to the base's - the `cmp` of 4.2 judges.]*
- **`[BF]`.** After each `am_machine_step` return at which the flag is set, `bh_frame_emit()` builds `[BF] <n> <hash> <lines> <check>` (decimal `n` from 0; 16 lowercase hex digits for the hash and the check; the check is FNV-1a 64 of the text up to the last space, as `[BH]`'s), appends it with `bh_append` (the reserve rule of `[BH]`: never dropped by it), and clears the flag, the hash and the line count. The test of the flag is in `guest_run_kickstart` right after `am_machine_step` returns and before the boundary processing (the order of the exporter: the F line is written after the step, before the next advance). A `[BF]` is 50 bytes; ADR-0070 D4's bounds are recomputed in A81 D8.7.
- **The `cores:` status block** for H and W is printed by the stage (5.5), `kind=h` or `kind=w` *[rev 2.1, CE (ii): `kind=w` iff `AM_CORES_FORCE_WAIT` is defined (5.1)]*.
- **W's wrapper** is 3.5's. **Banner:** H has ` smp-cores=on`; W also ` cores-fw=on`.
- **`check_board_hash.sh`** gains a clause: `bh_frame_row` and `bh_frame_end` print nothing and call only the hash function and the flag; `fb_on_line`'s tap is its first statement, under `AM_CORES_FRAME_HASH`. *[rev 2, B1]* **`check_component_observation.sh` is run unedited** against the modified tree: rows (1)-(17) (the OFF view) must report no finding, and the ON view of row (17)'s five rules must report exactly ADR-0081 D17.4's list (PROTO P4 and, *[rev 2.1, CA]*, `p_g2r21_onview.out` did, in a scratch tree).
- **The host test of the routine** (`tests/host/test_bf_routine.c` of this release): the board's `bh_frame_row` / `bh_frame_end` and the real exporter's `on_line` (`refexport.c`) are fed the same synthetic rows (R0522's T-FA recipes, with flags bit 0 set and clear, `units` 1..456, a row at `vpos` 0) and must produce the same hash and line count; mutants: one wrong colour word in the board's input; the `vpos` rule dropped; `<check>` off by one byte (the checker of 4.4 must call it damaged).
- **The host end-to-end test of `[BF]`'s grain and ordinals** *[rev 2, C8]* (`tests/host/test_bf_e2e.c` of this release; **it passes before run sheet (b) is written**): it drives the real machine as the stage does - attach order (the sinks after `am_machine_reset` and before the first step), the step loop, the flag tested after every `am_machine_step`, the board's own `bh_frame_row` / `bh_frame_end` / `bh_frame_emit` fed by a host stand-in for `fb_on_line`'s tap (the same row pointer) - on the serial schedule and on the cores host schedule (the host worker), over at least the first 400 fields of *State of the Art* and of *Capricorn One* (ROM and diskettes read in place), including fields whose `frame_lines` is not 312 or 313 (3,916 of *State of the Art*'s 12,800 golden F lines); the produced capture goes through the real `board_compare.sh` step 6 and each `[BF] n` must equal the exporter's F line `n` (hash and lines). **Mutants:** the flag tested once per line; the sinks attached before the reset; the ordinal off by one; the tap placed after the window returns; the `vpos` rule dropped; *[rev 2.1, N8]* **the window declared** (the stage calls `guest_set_present_window` in an H image: R-BF-WINDOW's own failure mode, which D8.3 says makes every `[BF]` differ - the test must show the FAIL). A false FAIL in sitting (b) restores the lift, blocks the merge and costs a sitting; this test is what stands in front of it.

### 4.4 `tools/board_compare.sh` step 6 (A81 D8.5)

Inserted after the existing step 5; the existing steps, strings and exit codes are unchanged. If the banner's configuration holds ` smp-cores=on`:

1. collect, in capture order, the `[BF]` lines; a line is **valid** if it has five space-separated fields (`[BF]`, `n`, a 16-hex hash, a decimal `lines`, a 16-hex check), its check equals `oracle fnv` of its text before the last field (the way `pre.j` is made for `[BH]`), and its `n` is the next expected ordinal; the first invalid line ends the run of valid lines (a **damage**);
2. keep the valid lines that precede, in capture order, the last valid `[BH]` line (the one the existing step 5 compares last);
3. from the host replay's manifest (`host.manifest`, already produced by step 4) take the F lines in order; if there are fewer F lines than kept `[BF]` lines the verdict is `FAIL at [BF] <k>: the host run has only <m> F lines`; compare, for each kept line `n`, its hash with field 3 and its `lines` with field 6 of F line `n`; the first difference is `FAIL at [BF] <n>: board <hash> <lines>, host <hash> <lines>` and exit 1;
4. a **damage** at step 1 prints `DAMAGED at [BF] <n>: ...` and exit 3 after the comparison of the lines before it; **zero valid `[BF]` lines in a cores capture is a damage** (`DAMAGED at [BF] 0: no valid [BF] line in a cores capture`);
5. on success print `BF: <k> lines equal, <u> not compared` before the existing `PASS over n fields ...` line, which is unchanged; `<u>` is the number of valid `[BF]` lines **after** the last valid `[BH]`, which the host script does not determine and step 6 does not compare *[rev 2, N1: ADR-0080 D14's "every `[BF]` equals the host's frame hash" is read as every `[BF]` the host script determines]*.

A capture without ` smp-cores=on` (every R0522 capture) takes no new step and prints exactly what it printed. **Tests** (`tests/host/test_board_compare_bf.sh`, `board_compare.sh --selftest`, this release's): a golden capture (a host run of the exporter piped through the board's emission) passes, with its `<u>`; a flipped hash digit fails with its `n`; a **planted wrong colour word** in the synthetic rows fails; a damaged line (one byte changed) is DAMAGED, never FAIL; a lost line (a gap in `n`) is DAMAGED; a cores capture with its `[BF]` lines removed is DAMAGED; an R0522 capture is unchanged. `--selftest` is a new mode that runs these on synthetic captures built in the script.

### 4.5 `cores_sitting_rule.py b` (the verdict of sitting (b))

> **The rule exactly as ratified** (ADR-0080 D14, restated; Francesco's R0541 Q5 "sì"; A81 D14 changes nothing of it): *"Sitting (b): the hash image, State of the Art, two cold boots to at least 3,000 fields; PASS iff `board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each, the two boots' `[BH]` lines are identical over the common prefix, no `FATAL` or `WARNING`, and every `[BF]` equals the host's frame hash; plus a forced-wait pair of boots (a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles, so that core 1 is the slower side and `fq` and `ww` run thousands of times) that must show the same stream **and `fqw` > 0 and `ww` > 0** (a pair that never waited is INVALID, not a pass)."* *[rev 2, C3: the words are ratified; what `ww > 0` tests is A-Q3 - `ww` counts every wrap-wait entry (`am_bus.c:1712`), so it is above 0 in every cores capture, and the clause as ratified rests on `fqw` alone. The script implements Francesco's answer; the recommendation is (c): INVALID unless `fqw` > 0 and `wws` > 0; (b): `fqw` > 0 or `wws` > 0; (a): `fqw` > 0 alone. It prints `fqw`, `ww`, `wws` for each W boot whatever the answer *[rev 2.1: A-Q3 depends on A-Q2 - `fqw` and `wws` are read from the `cores:` block, which exists only under A-Q2 (a) or (b)]*; until he answers it implements the ratified words literally.]* The script below implements exactly this and adds nothing to it.

Python (`python3 -I -B`), in `tests/` of this release; `--selftest` with planted-defect mutants; a second reader (a different implementation of the same rule, in awk, run by the run sheet and required to agree). **Inputs:** the four captures (roles from the banners: H or W by ` cores-fw=on`), and the four `board_compare.sh` outputs. **Per boot:** (i) the banner is a cores hash image (` smp-cores=on`, ` board-hash=on`; W also ` cores-fw=on`); (ii) the capture passes `check_cores_log_grammar.sh`; (iii) `board_compare.sh` printed `PASS over n fields` with n >= 3,000 and exit 0 and its `BF: <k> lines equal, <u> not compared` line (**fewer than 3,000 fields at 205 s is a FAIL by the ratified rule**, *[rev 2, N5]*; `<u>` is reported); (iv) no `FATAL` or `WARNING` line; (v) `start4.elf` and no `armstub*.bin` is Francesco's statement in the run sheet's form (the script prints the reminder and does not check it). **Per pair:** boots 1-2 (H): the `[BH]` lines are identical over the common prefix (byte for byte, in order). Boots 3-4 (W): the same against boots 1-2's (`[BH]` over the common prefix), **and `fqw` > 0 and `ww` > 0 on the last valid status line of each W boot** (`cores:` is cumulative; *[rev 2, C3: read per A-Q3 - (c) `fqw` > 0 and `wws` > 0; the script prints `fqw`, `ww`, `wws`]*); a W boot whose last valid status line fails that reading (as ratified, literally: `fqw == 0` or `ww == 0`) makes the pair **INVALID**, a verdict distinct from FAIL and from PASS (exit 4). **Reported, not judged:** `fqw` > 0 on an H boot (re-opens R-QUEUE-WAIT-READING: a finding); `pres_inline` is not read. **Output:** one line per boot, one per pair, and the verdict `SITTING (b): PASS | FAIL | INVALID | DAMAGED`; exit 0, 1, 4, 3. **Mutants** (each must change the verdict): a `[BH]` digit changed in boot 2; `fqw` = 0 in a W boot; *[rev 2, C3; rev 2.1, N2: corrected]* `wws` = 0 with `ww` > 0 and `fqw` > 0 in a W boot (**INVALID under (c) only; valid under (a) and (b)** - under (b) 'fqw > 0 or wws > 0' holds because `fqw` > 0; rev 2 wrote 'INVALID under (b)-(c)'. The script's mode is selected by A-Q3's answer and all three outcomes are tested); `fqw` = 0 with `wws` > 0 (INVALID under (a) and (c), valid under (b)); a `FATAL` line in a boot; n = 2,999; a missing `BF:` line; the roles swapped. `--selftest` also runs the identity case (a synthetic all-pass set). *[ruling 2026-10-12: Francesco, "R0542 riga tagliata: a." - a reading of ADR-0080 D14 / ADR-0081 D14, made before any capture: the capture's LAST line, if the file does not end with a newline, is the cut of the power-off; it is set aside ("cut tail (power-off), not compared", its bytes and first characters printed) and the lines before it are compared - at least 3,000 fields, all equal, and the boot passes. Only the final line and only if unterminated; a terminated damaged line, a damaged line elsewhere, a lost line and a NUL byte stay DAMAGED. Done in `board_compare.sh` (cores captures only), the grammar checker, and both readers; the readers FAIL a capture with a tail whose comparison output lacks the note. Selftests and mutants: `mutate_cut_tail.sh`.]*


**[ruling 2026-10-12: Francesco's decision D1, "R0542 seduta b: D1 a, D2 ripeti, D3 b." - D1 (a): picocom's OWN text is not board output. Its header (26 lines, `picocom v3.1` through `Terminal ready`) at the very start and its closing block (the newline it prints before it, `Terminating...`, `Skipping tty reset...`, `Thanks for using picocom`) at the very end are removed from a cores capture, matched by exact text and only there, before the cut-tail rule, which then applies unchanged; each removal is printed `picocom header removed (not board output)` / `picocom trailer removed (not board output)`; a `cat | tee` capture is read as before. It lives in `board_compare.sh`, `check_cores_log_grammar.sh`, `cores_sitting_rule.py` and the second readers `cores_sitting_rule_b2.sh` and `cores_sitting_rule_c2.sh`. With it, the readers take the comparison output from `tools/board_compare_exit.sh` (which writes the `EXIT n` line itself), and the `[BH]` streams of the pairs are compared over each boot's valid prefix (`PASS over n fields`), so a boot's transport damage is damage and not a stream difference. D2 and D3 (a new forced-wait W image, an ADR-0081 amendment, a new W pair) are recorded in `docs/gate4_sitting_b_attempt1.md`.]**

### 4.6 Run sheet (b) (Italian, `tests/target/run_sheet_b.md`, at Gate 3; the content)

*[Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."), Amends A1-12, for the W image: see section 10.4 below.]*

- **Preconditions:** the firmware as in the last sittings (`start4.elf` of 2026-06-18, no `armstub*.bin`: his words); HDMI as usual; RX of the adapter on GPIO14 (pin 8), common grounds; the Pico, keyboard, mouse and joystick not used; `/aminds/disks/` holds only *State of the Art (Spaceballs).adf*, exactly named; the capture open before power-on; boots cold, 5 s with the power off between; **hands off**.
- **The images** (built by `build_bench_images.sh` from the committed tree on `r0542-gate3`, names of equal length, sizes and sha256 printed): `r0542-bench-h` (H) and `r0542-bench-w` (W), `kernel8.img` from `build-r0542-h-sota/` and `build-r0542-w-sota/`.
- **The boots:**

| boot | image | kernel | capture | stop |
|---|---|---|---|---|
| 1 | H | `build-r0542-h-sota/kernel8.img` | `logs/r0542_1_h.log` | at least 3,100 `[BH]` lines (`grep -c '^\[BH\]'`), never after 205 s |
| 2 | H | the same | `logs/r0542_2_h.log` | the same |
| 3 | W | `build-r0542-w-sota/kernel8.img` | `logs/r0542_3_w.log` | the same |
| 4 | W | the same | `logs/r0542_4_w.log` | the same |

  Order H H W W (the forced-wait pair is compared with the plain pair; drift is not a factor: the machine is deterministic).
- **After the boots, on the host:** `bash tools/board_compare.sh <capture> <rom> <adf>` for each; `bash tests/check_cores_log_grammar.sh <capture>` for each (must pass before the capture is committed); `python3 cores_sitting_rule.py b <four captures> <four compare outputs>`; the second reader; the verdict and the four `board_compare.sh` lines go in the Release Document's Gate 4 section.
- **Stops (not repeats):** a hang, a `FATAL`, a `WARNING`: report with the capture. **Repeats (once, only by his call):** a capture with a lost byte, a wrong diskette or image name. **A pair that never waited is INVALID**, reported as such. *[rev 2]* The report also gives each boot's `<u>` (the `[BF]` lines after the last `[BH]`, not compared) and says that **the screen shows the machine's picture** (the H and W images draw through the framebuffer sink; the picture is not judged).
- **The session stops at this sheet.**

### 4.7 The build recipe (`build_bench_images.sh`; the commands the run sheets show)

```sh
# from a COMMITTED, clean tree (the exporter and board_compare.sh refuse a dirty build id)
SRC=/tmp/r0542-src; mkdir -p "$SRC" && git -C /home/francesco/projects/Aminds archive r0542-gate3 | tar -x -C "$SRC"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
T="State of the Art (Spaceballs).adf"; C="Capricorn One (Cydonia).adf"
cfg() { # cfg <dir> <name> <disk> <extra options...>
  d=$1; n=$2; disk=$3; shift 3
  cmake -B "$d" -S "$SRC/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$SRC/tools/rpi4-baremetal.toolchain.cmake" \
        -DAMINDS_KICKSTART_ROM="$ROM" -DAMINDS_IMAGE_NAME="$n" -DAMINDS_DISK_IMAGE="$disk" \
        -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "$@" && cmake --build "$d" -j4 ; }
cfg build-r0542-h-sota     r0542-bench-h "$T" -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
cfg build-r0542-w-sota     r0542-bench-w "$T" -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON
cfg build-r0542-k-capricorn r0542-bench-k "$C" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
cfg build-r0542-k-sota     r0542-bench-k "$T" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
cfg build-r0542-c-sota     r0542-bench-c "$T" -DAMINDS_SMP_CORES=ON            # built and scanned, not sat
```
The script prints, per image, `size` and `sha256sum` of `kernel8.img`, runs `check_den_worker.sh` on each ELF, and prints the configure line `R0542 cores: ON` (and `K: ON`, `FORCE_WAIT: ON`) so the run sheet can show it. `AMINDS_SMP` defaults ON (R0539): the hash image of R0522 needs `-DAMINDS_SMP=OFF` unless `AMINDS_SMP_CORES` is given (refusal 11). The disk-image option names are those of R0539's recipe.

---

## 5. The console grammars (A81 D7; checker `tests/check_cores_log_grammar.sh`, commits A5/A8 for H and W, B3 for K)

### 5.1 The status block

In a status line (`[R0449 KS] t=<N>s ...`) of a capture whose banner holds ` smp-cores=on` and one of ` board-hash=on`, ` cores-fw=on`, ` cores-k=on`: exactly one

`CORES = " cores: kind=(?:h|w|k) fqw=N ww=N wws=N mw=N fqt=N wwt=N mwt=N pend=N stkhw=N"` (`N = [0-9]+`)

*[rev 2, B1: **the line's last field - after every field `ks_on_status` prints (` smp=a/3 wk=...`, the WARNINGs, ` fifo_empty_drains=` ... the audio fields) and before the newline.** Rev 1 put it before ` fifo_empty_drains=`, which needed machine reads in `ks_on_status`; R18 (c) forbids them. The checker takes the block as the line's tail.]* `kind` agrees with the banner (`h`: hash, no ` cores-fw=on`; `w`: ` cores-fw=on`; `k`: ` cores-k=on`). *[rev 2.1, CE (ii): **the guard.** The stage prints the block, and fills `board_cores_obs_t`, only under `#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)` (H, W: the first; K: the second), so image C never prints it. **`kind` is known in `board_cores.c` by macros**: `#if defined(AM_CORES_SWITCH)` -> `k`; `#elif defined(AM_CORES_FORCE_WAIT)` -> `w`; `#else` -> `h`. `AM_CORES_FORCE_WAIT=1` is a **new compile definition** (A81 D7.1, A-Q1 (lxxxiv)): CMake defines it for `AMINDS_CORES_FORCE_WAIT`, which already requires `AMINDS_SMP_CORES` and `AMINDS_BOARD_HASH` and is refused with `CORES_K`; nothing else reads it. The checker's banner/kind agreement and `check_cores_board_structure.sh` (6.8) both test the guard.]* `fqw`, `ww`, `wws`, `mw`, `fqt`, `wwt`, `mwt` are non-decreasing across the capture's status lines and are **cumulative since `am_machine_cores_start`** *[rev 2, N10]*. `ww` counts every wrap-wait entry and `wws` those that really waited (`wait_spun`) *[rev 2, C3]*. `pend = pub > replayed_serial ? pub - replayed_serial : 0` *[rev 2, C5]*. An OFF or default boot, and image C, has no ` cores:` field.

### 5.2 The `[CK]` lines (K only)

After each status line, exactly three lines in this order, the same `t` as the status line *[rev 2, C4: and, after the three lines of the status line labelled `t` = 200 only, one `[CH]` line]*:

```
CKP = ^\[CK\] N P n=N lines=N cyc=N ticks=N tmed=N tp95=N tmax=N ev=N/N/N/N/N/N fq=N/N ww=N/N mw=N/N lag=N/N wk=N ee=N [0-9a-f]{16}$
CKS = ^\[CK\] N S  ... the same fields ...
CK1 = ^\[CK\] N 1 rp=N bt=N bc=(?:N|-) ev=(?:N/N/N/N/N/N|-/-/-/-/-/-) worst=N/N k1=(?:ok|void|pending) pm=0x[0-9A-F]{8} snap=(?:ok|torn|span) [0-9a-f]{16}$
CH  = ^\[CH\] 200 P n=N bins=N(?: N:N)* [0-9a-f]{16}$   [rev 2, C4: once per K boot that reaches t = 200]
```
The last field of each is the `<check>` (FNV-1a 64 of the text before it, as `[BH]`'s); the checker recomputes it. Field meanings (the window's counted intervals of that class): `n` intervals, `lines`, `cyc` PMCCNTR cycles, `ticks` CNTPCT ticks, `tmed tp95 tmax` the median, p95 (bin lower edges, 1,024-cycle bins) and exact worst interval `T`; `ev` core 0's six events (order: `INST_RETIRED`, `L1I_CACHE_REFILL`, `L1I_CACHE`, `BR_MIS_PRED`, `BR_PRED`, `L1D_CACHE_REFILL`); `fq`, `ww`, `mw` as `count/ticks` deltas; `lag` as `sum/max` of `pub - replayed_serial` at the reads; `wk` core 1's wake-counter delta; `ee` the empty-entry delta. Core 1 (`1`): `rp` replays in the window, `bt` busy ticks, `bc` busy cycles (`-` when `k1` is not `ok`), `ev` the six write-side events of A81 D5.3 (`-` likewise), `worst` the window's upper-bound ticks and the exact since-boot worst ticks, `k1` the probe (`pending` until the first replay), `pm` core 1's `PMCEID0`, `snap` whether the seqlock read succeeded (`torn`: the window's core-1 readings are void *[rev 2.1, N4: and the line prints no number it did not read - `rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0` (the `-` forms the grammar already has); `k1` and `pm` as the last good snapshot holds them; the grammar checker accepts those and the rule script does not read the numeric fields of a `torn` line]*; *[rev 2, C1]* `span`: the previous window was torn, `prev` was not updated, and this window's core-1 counts and histogram cover two windows - void as per-window figures, a finding). *[rev 2, C4]* `[CH]`: the **pooled** P-class histogram of counted-interval `T` (`cyc / lines`, the 1,024-cycle bins of 6.4) summed over the status windows labelled `t` = 185, 190, 195 and 200 of the boot; `n` the pooled counted P intervals; the bins as `<lower edge in cycles>:<count>`, ascending, non-empty only; the same FNV-1a check. The pooled p95 is the bin holding rank `ceil(0.95 n)`, `[lo, hi)` with `hi = lo + 1,024`; the rule script prints it and reports **above** (`lo` > 96,450 with the mean below), **indeterminate at bin resolution** (`lo` <= 96,450 < `hi`, i.e. the bin `[96,256, 97,280)`) or **below** (`hi` <= 96,450) *[rev 2.1, CE (iii): rev 2 took the lower edge and so never flagged a p95 inside the bin that holds 96,450]*. A K capture's status lines each have `kind=k`; no H/W capture has a `[CK]` line.

### 5.3 The `FATAL` lines

```
FATAL cores-stall wait=(?:fq|merge|wrap|drain-reset|drain-sink|drain-switch|quiesce|lock) awaited=N replayed=N pub=N bus=N paula=N pending=N elapsed=N site=(?:step|status|switch)(?: lock=[012] holder=[12])?$
FATAL cores-class refused class=[PS] field=N$
\[R0542 KS\] \[FAIL\] am_machine_cores_start$
```
` lock=... holder=...` is present **iff** `wait=lock`. `elapsed` is in 54 MHz ticks; the checker also prints it in cycles (x 27.91) and in ms. A `FATAL` ends the capture's expectations (the checker accepts a capture that ends at a `FATAL` and says so; the sitting rule treats it as a stop). *[rev 2, C7, N4: `site=step` is a stall returned by `am_machine_step`; `site=status` is one returned by the drain behind the status print - a second call site of ADR-0080 D9's `quiesce`; **[rev 2.1, CD] `site=switch` is one returned by `am_machine_cores_set_class` in its P -> S drain (`wait=drain-switch`) - the ratified stall, counted for R-Q3-RETURN like the other two.** `FATAL cores-class` (a non-stall refusal of `set_class`) **and `[R0542 KS] [FAIL] am_machine_cores_start` (a refused start, N6) are instrument stops, not R-Q3-RETURN**; the rule scripts treat the first `FATAL cores-stall` as a stop that returns Q3 and the other two as a stop with a finding. A fault on core 1's first PMU access would appear as `FATAL cores-stall` at the first record (R-PMU-CORE1); the hand-off names that reading and still goes to Francesco.]*

### 5.4 The checker

`tests/check_cores_log_grammar.sh <capture>` (exit 0 pass, 1 grammar failure, 2 usage): includes R0535's rules (G1-G5, ST, W1, W2 verbatim from `releases/R0535_Secondary_Release/tests/host/check_log_grammar.sh`, which is not edited; *[rev 2, B1: the checker removes the status line's ` cores:` tail, which is the line's last field, before it applies them - R0535's "after ST only W1s then W2s" tail rule is thereby kept as written]*), the `cores:` rules of 5.1, the `[CK]` rules of 5.2, `[BF]`'s grammar and order for H and W (`[BF] N` continuous from 0), the `FATAL` grammar, the banner/kind agreement, and the OFF-boot rule (no ` cores:`, `[CK]`, `[BF]` in a boot whose banner lacks ` smp-cores=on`). A token table (every literal the C prints for these lines - *[rev 2.1, N6]* the start-failure line `[R0542 KS] [FAIL] am_machine_cores_start` and the three `site=` values included - as R0536's `TOKENS`) is checked against the regular expressions so the C and the grammar cannot drift (`tests/check_cores_board_structure.sh` requires every string literal `board_cores.c` prints to be in it). A capture that ends early passes if every line it has is in the grammar and in order; the verdict says so. **Mutants:** a changed digit under a `<check>`; *[rev 2.1]* `site=switch` with the line missing `wait=drain-switch`'s fields; a `cores:` block in a capture whose banner has none of ` board-hash=on`, ` cores-fw=on`, ` cores-k=on` (image C); a missing `[CK] ... 1` line; `kind` disagreeing with the banner; a `cores:` field in an OFF boot; `lock=` with `wait=fq`; `fqw` decreasing; *[rev 2]* a `cores:` field not at the line's tail; `wws` decreasing; a `[CH]` line at a `t` other than 200; `site=` missing.

### 5.5 The stage wiring (`guest.c`, `main.c`, `board_cores.c`; A81 D6-D12, D15.6 of A80, **D17**) *[rev 2, B1: rewritten]*

Rev 1 had `board_cores_*(m)` accessors in a HAL unit reading `am_bus_t` and Denise's words through `m`, `am_bus_cores_quiesce(&m->bus)` inside `board_cores_color00(m, ...)`, a `disp` other than `&g_fb_sink` and the status block in `ks_on_status`. Each of those is refused by a ratified pin (R18 (b), R18 (c), R16 (g) (ii)). **The wiring below is all under `AM_CORES*`** (nothing in the OFF view), and PROTO P4 ran the pins against it (`docs/prototype/p_g2_wiring.patch`, `p_g2_pins.out`).

**5.5.1 The HAL unit** `board_cores.h` / `board_cores.c` takes **no machine pointer**: `board_cores_clock(void)` returns the `am_cores_clock_t { now = CNTPCT_EL0 read, ctx NULL, delta 5,400,000, delta_lock 54,000 }`; `typedef struct board_cores_obs { uint64_t fqw, ww, wws, mw, fqt, wwt, mwt, pub, repl; } board_cores_obs_t;` (plain integers); `board_cores_status_print(const board_cores_obs_t *o)` (the ` cores:` block, computing `pend` with the clamp of 5.1; **declared and compiled only under the guard of 5.1** *[rev 2.1, CE (ii)]*; `kind` by 5.1's macros); `board_cores_fatal_line(const am_cores_stall_t *sr, unsigned site)` (the `FATAL` line; `site` is `BOARD_CORES_SITE_STEP`, `_STATUS` or `_SWITCH` *[rev 2.1, CD]*); in K images `board_cores_k_class(uint64_t watch_fields)` (the class table lookup), `board_cores_k_class_fatal(uint64_t watch_fields)`, `board_cores_k_field_end(const board_cores_obs_t *o, uint64_t watch_fields)`, `board_cores_k_status(const board_cores_obs_t *o)`, `board_cores_k_taint(void)` (6.4). It includes `aminds/am_cores.h` (the stall record's type) and no other machine header.

**5.5.2 The stage (`guest_run_kickstart`, under `AM_CORES*`)** - the prototype's shape:
1. **start.** After the window block and before `on_start`: `const am_cores_clock_t clk = board_cores_clock(); if (am_machine_cores_start(m, &clk) != AM_OK) { uart0_puts("[R0542 KS] [FAIL] am_machine_cores_start\n"); (void)am_machine_shutdown(m); return 4; }` - *[rev 2, N3: `am_machine_shutdown` after a **refused** start is legal - the machine is not started; the check is "no `am_machine_shutdown` after a **successful** `am_machine_cores_start` and before the stage's returns"]*.
2. **a stall from the step.** In the `st != AM_OK` branch: `if (st == AM_ERROR_WORKER_STALLED) { am_cores_stall_t sr = m->bus.stall; board_cores_fatal_line(&sr, BOARD_CORES_SITE_STEP); }`, then the existing failure path (`bh_flush()` in the hash images, `uart0_tx_flush()`, `return 2`); the stage **never calls `am_machine_shutdown` after a successful start**.
3. **the drain behind the status read** (ADR-0080 D3.5 (2), ratified: `m->denise.colour[0]` "is read behind a drain at the status print"): at the head of the `m->timing.cck >= next_status` block: `if (am_bus_cores_quiesce(&m->bus) != AM_OK) { am_cores_stall_t sr = m->bus.stall; board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS); [#ifdef AMINDS_BOARD_HASH] bh_flush(); [#endif] uart0_tx_flush(); return 2; }` *[rev 2.1, CE (i): **`bh_flush()` first in the hash images (H, W)**, as every halt path of the hash image does (A-Q1 (xliv)); without it a stall at a status print would lose the buffered `[BH]`/`[BF]` lines. The K image has no hash buffer and so no `bh_flush`.]* The `ks_put_hex(m->denise.colour[0], 4)` is **unchanged, where it is** (R18 (a)'s row for it is unchanged). The wait is inside a print, which a K image's taint excludes (A81 D10.6). *[A §14.2 point: the HAL calls a bus function; the machine has no non-stopping quiesce - A81 D17.3 (c), Amends row 25. Rev 2.1, N9: the call updates the bus's instrument words (`wait_n`, `wait_spun`, `spins`, `wait_max`, and `stall` on a stall), all hash exclusions (`am_machine.c:1184-1193`): epsilon = 0 is unaffected.]*
4. **the `cores:` block** *[rev 2.1, CE (ii): under `#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)` only - H, W and K; image C neither copies nor prints]*, after `on_status` returns and before the newline: `board_cores_obs_t o; o.fqw = m->bus.fqw; o.ww = m->bus.ww; o.mw = m->bus.mw; o.wws = m->bus.wait_spun[AM_CORES_W_WRAP]; o.fqt = m->bus.fqw_t; o.wwt = m->bus.ww_t; o.mwt = m->bus.mw_t; o.pub = m->cores.P.pub; o.repl = m->denise.replayed_serial; board_cores_status_print(&o);` - copies into a HAL struct, class (I) *[rev 2.1, CA (iv): **written as plain lvalue reads, as above** - `o.pub = m->cores.P.pub;` is a sequentially consistent load (one `ldar`, observed); NOT `atomic_load_explicit(&m->...)`, which adds an `&m->` site to R18 (b) per copy and breaks the exact list]*; in K images `board_cores_k_status(&o)` follows the newline (the three `[CK]` lines and, at `t` = 200, the `[CH]`).
5. **K only**, in the `AM_LINE_WATCH_FIELD` branch, **before** `on_field(ctx)`: `{ const am_status_t cs = am_machine_cores_set_class(m, board_cores_k_class(watch.fields)); if (cs == AM_ERROR_WORKER_STALLED) { am_cores_stall_t sr = m->bus.stall; board_cores_fatal_line(&sr, BOARD_CORES_SITE_SWITCH); uart0_tx_flush(); return 2; } if (cs != AM_OK) { board_cores_k_class_fatal(watch.fields); uart0_tx_flush(); return 2; } }` *[rev 2.1, CD: a worker stall in the P -> S drain is the ratified `FATAL cores-stall wait=drain-switch ... site=switch` (R-Q3-RETURN, A81 D7.4), **not** `FATAL cores-class refused`, which is printed only for a non-stall return (`AM_ERROR_INVALID_ARGUMENT` etc.) and is an instrument stop. The K image has no hash buffer, so no `bh_flush`.]*; and, **after** `on_field(ctx)`, the field-end read: the same nine copies into a `board_cores_obs_t` and `board_cores_k_field_end(&o, watch.fields)` (6.4). The two other prints of the loop that do not end the run (the rewind note, the LED-change line) are followed by `board_cores_k_taint()`.
6. **`main.c`**: `g_den_ctx` filled with address-of expressions before `smp_rpi4_release_all()` (3.2); `guest_set_present_window` under `#ifndef AM_CORES_FRAME_HASH` (4.3); `g_fb_sink` assigned and passed as today.

**5.5.3 What row (17)'s rules say about it** *[rev 2.1, CA: rewritten - rev 2 ran R16 and R18 only]* (`docs/prototype/p_g2r21_onview.out`, with the revision 2.1 wiring `p_g2r21_wiring.patch`, which also **compiles** for C, H, W and K): the committed `check_component_observation.sh`, unedited, rows (1)-(17) (the OFF view) and (7c): **no finding**. All five rules of row (17) in the ON view (`local $CORES_ON = 1`, every `AM_CORES*` macro defined - the **union** of H/W's and K's, which no image has, A81 D17.7): **R16: 0; R17: 1 (R0541's, already declared in (7c)); R18 (c), (e): 0; R19: 0; R18 (a): one finding, eleven paths at 22 sites, all class (I)** - `bus.stall` (3 sites: step, switch, status), `bus.fqw`, `bus.ww`, `bus.mw`, `bus.wait_spun[AM_CORES_W_WRAP]`, `bus.fqw_t`, `bus.ww_t`, `bus.mw_t`, `cores.P.pub`, `denise.replayed_serial` (2 sites each: the status block and the K field-end read) and `bus` (the quiesce's `&m->bus`); **R18 (b): two findings** - '`&m->` occurs 4 time(s), 3 as the argument of ...' and '`m` is passed bare to `am_machine_cores_start`, `am_machine_cores_set_class`'; **R17 (e) (2): two findings** - '`main.c` calls `guest_set_present_window(` at [none], want exactly one call' and 'does not take the four constants in that order' (the H/W window skip, D8.3). **These five findings are the declared differences A-Q2 puts to Francesco.** If he answers (a), row (7c) is extended: it runs all five rules in the ON view and requires their findings to be exactly this list, each named with its decision and the image kinds that hold it (a finding not declared, or a declared one gone, fails), with the mutants of A81 D17.6 - rev 1's `bh_frame_sink()` as `disp` (R16 (g) (ii)), a machine read added to `ks_on_status` (R18 (c)), a copy written `atomic_load_explicit(&m->...)` (R18 (b): 'occurs 8'), a fourth `m->` path in the stage (R18 (a)) and the window call restored in the H/W branch (R17 (e) (2) gone). R16, R17, R18 are not edited; the text of row (7c) is.

---

## 6. Part B - the tripwire (K) image (commits B1-B4)

### 6.1 The K wrapper (`smp_den_worker_main_k.c`)

```c
void smp_den_worker_main(am_cores_t *c) {
    unsigned n = 0;
    for (;;) {
        am_pmu_worker_delta_t d;
        am_pmu_rpi4_worker_begin();                       /* programs core 1's PMU on its first call; starts a bracket */
        if (am_cores_worker_step(c) == 0u) { if (n == 0) k_ee_inc(); break; }
        (void)am_pmu_rpi4_worker_read(&d);                /* ends the bracket; deltas */
        k_accumulate(&d); n++;                            /* outside the bracket; core 1's private line */
    }
    if (n != 0) k_publish();                              /* the K cell, once per run, under the sequence word */
}
```
Includes `am_pmu_rpi4.h`, `smp_den_k.h` and machine headers; names no PMU register (W9 rule 9). `k_accumulate`, `k_publish` and `k_ee_inc` are `static inline __attribute__((always_inline))` *[rev 2, C6]*. `k_ee_inc` writes the separate `ee` cell (A81 D9.3) as a plain load and store *[rev 2, C1]*. The empty first `begin` (the terminating call) is the instrument's cost, not counted anywhere.

### 6.2 The PMU pair (`am_pmu_rpi4.c`, under `AMINDS_CORES_K`; A81 D5)

```c
typedef struct am_pmu_worker_delta { uint64_t ticks, cycles; uint32_t ev[6]; } am_pmu_worker_delta_t;
__attribute__((noinline)) void am_pmu_rpi4_worker_begin(void);
__attribute__((noinline)) int  am_pmu_rpi4_worker_read(am_pmu_worker_delta_t *d);   /* 1: the bracket and the probe are valid */
```
`begin`: if this core's `g_pmu_worker_state` (a core-1 static) is `0 (fresh)`: program the PMU (the sequence of `am_pmu_rpi4_begin` with the six events `0x03 0x15 0x16 0x17 0x18 0x19` in counters 0-5), run the probe (stream a 64 KiB static array with loads, read the counters; the counters that must advance are `PMCCNTR_EL0`, counter 0 (`0x03`) and counter 2 (`0x16`)), set the state to `ok` or `void`; then, always: `isb; mrs` `CNTPCT_EL0`, `PMCCNTR_EL0`, counters 0-5 into statics; `isb`. `read`: the same reads, `d->x = now - start` (32-bit modular for the events); returns 0 if the state is `void` (then `cycles` and `ev` are zero). The pair is the only code that names a PMU register in the K range (rule 1). **Not prototyped** at Gate 1 (core 1's PMU has never been programmed: F-K); Gate 3 builds it and the K image's first sitting is its test.

### 6.3 The K cell and its snapshot (A81 D9) *[rev 2, C1: rewritten]*

`smp_den_k.h` defines `k_cell_t` (`_Alignas(128)`, `_Static_assert(sizeof(k_cell_t) % 128 == 0)`): `_Atomic uint64_t seq; _Atomic uint64_t replays, bticks, bcycles, ev[6], worst_ticks, worst_cycles; _Atomic uint32_t probe, pmceid0; _Atomic uint32_t hist[150];` (150 bins: 100 of 50 ticks below 5,000, 49 of 1,000 ticks from 5,000 to 54,000, one overflow bin at and above 54,000), `g_k_cell`; core 1's private accumulators `g_k_priv` (type `k_priv_t`: plain fields, `_Alignas(128)`, written outside the bracket, shared with nothing core 0 writes); and `g_k_ee` (type `k_ee_t`: `_Alignas(128)`, one `_Atomic uint64_t` and nothing else in its lines *[rev 2.1, N3: **the alignment is on the type**, so `sizeof` rounds up to a multiple of 128 and nothing can share the last line - `_Static_assert(sizeof(k_ee_t) % 128 == 0)` and `_Static_assert(sizeof(k_priv_t) % 128 == 0)`, as for `k_cell_t`; the prototype's `ee_cell_t` (sizeof 128) is the model; an `_Alignas` on the variable alone would leave `sizeof` at 8]*: ADR-0079 D2.3 and ADR-0075 D5.3's spacing - rev 1 put `ee` "in core 1's own line").

**The writer** (`k_publish`, core 1, the single writer - no read-modify-write anywhere): `s = load(seq, relaxed); store(seq, s + 1, relaxed);` *(odd)* `atomic_thread_fence(memory_order_release);` *(`dmb ish`)* the fields, each `store(..., relaxed)`; `store(seq, s + 2, release)` *(even; `stlr`)*. `k_ee_inc`: `store(ee, load(ee, relaxed) + 1, relaxed)`. **PROTO P5** (`docs/prototype/p_g2_kcell.c`, `p_g2_kcell.out`; `aarch64-none-elf-gcc` 15.2.1, `-O3 -mcpu=cortex-a72 -mgeneral-regs-only -mno-outline-atomics`): `ldr; add; str` (odd), `dmb ish`, the field stores, `stlr` (even); `k_ee_inc` is `ldr; add; str`; **no exclusive-pair or LSE instruction in the object**. *(Rev 1's `seq++` on an `_Atomic` compiles to `ldxr`/`stlxr`; its "odd store with release, then relaxed field stores" let the field stores become visible before the odd `seq`: a reader could accept a torn snapshot under two equal even values.)*

**The reader** (`k_snapshot(k_priv_t *out)`, core 0): up to 8 attempts of: `s1 = load(seq, acquire)`; odd -> next attempt; the fields, relaxed loads; `atomic_thread_fence(memory_order_acquire)`; `s2 = load(seq, relaxed)`; `s1 != s2` -> next attempt; equal -> success. After 8 failed attempts: failure (`snap=torn`). **After a torn read `prev` (the previous snapshot) is not updated**; the next successful snapshot's difference then spans two windows and its `[CK] 1` line prints `snap=span` (one rule). The window's core-1 figures are the difference of two successive good snapshots (counts and histogram), except `worst_*` since boot and `ee`/the wake counter, which are cumulative; core 0 keeps `prev` (core 1 is never written by core 0).

### 6.4 The class switch and the field-end read (A81 D10) *[rev 2, B1, C2, C5: rewritten]*

In the stage's `AM_LINE_WATCH_FIELD` branch, **K images only** (5.5.2 item 5), in this order (A81 D10.2): (a) `st = am_machine_cores_set_class(m, board_cores_k_class(watch.fields))` where `board_cores_k_class(k)` is `("SSPSSPSSPSSPPPPP"[k % 16] == 'P')`; a non-`AM_OK` return is `FATAL cores-class refused class=<P|S> field=<watch.fields>`, `uart0_tx_flush()`, `return 2`; (b) `on_field(ctx)`; (c) the read: the stage copies the nine machine words into a `board_cores_obs_t` (5.5.2 item 5) and calls `board_cores_k_field_end(&o, watch.fields)`, which reads `cy = am_pmu_rpi4_cycles_sync(); tk = cntpct(); am_pmu_rpi4_snapshot(&c0, ev);` and core 1's wake word and the `ee` cell, computes `lag = o.pub > o.repl ? o.pub - o.repl : 0` *[rev 2, C5]*, attributes the differences from the previous read to the **class that ended** (`cur_class`), then sets `cur_class` to the class set in (a); (d) the rebase (the stage's). The machine starts in P (after `am_machine_cores_start`); the first interval is dropped (no previous read). **Accumulators per class per window** (reset at each status print by `board_cores_k_status`): `n`, `lines` (the lines the interval's steps closed: the watch's serial difference, R0536's way), `cyc`, `ticks`, the histogram of the interval's `cyc / lines` (1,024-cycle bins, 256 bins and one overflow bin; the exact worst kept), the six events, the three waits (count and ticks), the lag (sum, max), the wake delta, the `ee` delta; **and, for the P class only, one pooled histogram per boot** (the same bins) that adds the P window histogram at the status lines labelled `t` = 185, 190, 195, 200 (`[CH]`, 5.2).

**A counted interval** (A81 D10.6) *[rev 2, C2: corrected]*: `taint` is set to 32 by a print (`board_cores_k_status`, and `board_cores_k_taint()` after the rewind note and the LED-change line); at each field-end read **`counted = (taint == 0)` is taken first, then `if (taint) taint--`**. The interval in which a print happened ends with `taint == 32` and is not counted; nor are the 31 after it; the first interval is not counted. **Every accumulator above - `n`, `lines`, `cyc`, `ticks`, the histogram, the events, the waits, the lag, the wake and `ee` deltas, the pooled histogram - adds the interval only if it is counted.** `n` is the number of counted intervals. *(Rev 1 counted an interval "only if it was 0 at its start", which counts the print's own interval and its UART time.)* **Host unit test** `tests/host/test_k_instrument.c` (commit B2; ADR-0081 D10.9) over synthetic reads, with its six mutants.

### 6.5 The status line and `[CK]` lines (5.1-5.2)

`board_cores_status_print(&o)` prints ` cores: kind=k ...` (the line's last field, 5.1); then after the line's newline `board_cores_k_status(&o)` prints the three `[CK]` lines computed from the accumulators and the snapshot difference, each with its check, and - at the status line labelled `t` = 200 - the `[CH]` line; it sets `taint = 32` and resets the window. The `cores:`, `[CK]` and `[CH]` bytes are direct prints (`uart0_puts`); they add to the print burst whose cost the taint excludes.

### 6.6 The worst-replay reading and Delta (A81 D12; Amends row 16 of A80)

The `worst=` field of `[CK] 1` is the window's upper bound (the upper edge of the highest non-empty bin of the histogram difference) and the exact since-boot worst, in ticks. **Rule (A80 D10.3, ratified):** an exact since-boot worst **above** 54,000 ticks (1 ms: the ratified "above Delta / 100"; rev 1 wrote "at or above", one tick stricter - *[rev 2, N11]*), is a **defect**; a window whose highest non-empty bin is the overflow bin (at or above 54,000) is reported and checked against the exact worst: Delta (5,400,000 ticks) is raised until the margin over the worst replay is at least 100 (that is, Delta >= 100 x the worst replay in ticks), the revision is recorded in the Release Document's Gate 4 section and annotated in ADR-0080 (R-K-WORST-REPLAY). It is a **reading with its own consequence**, **not a sitting pass criterion and not a milestone stop**: Delta is a constant of `board_cores_clock()`; a revision changes no `T` and needs no re-sitting. A `FATAL` on a legal program is R-Q3-RETURN (returns Q3 to Francesco). The rule script prints the worst, 1 ms, and the margin (Delta / worst) per boot.

### 6.7 `cores_sitting_rule.py c` (the verdict of sitting (c))

> **The rule exactly as ratified** (ADR-0080 D14, restated): *"Sitting (c): the tripwire image, Capricorn One to `t` = 205 s on two cold boots (plus State of the Art to 180 s on one); all eight windows `t` = 185-200 valid (`late == fields`, `throttled` = 0 on every status line, **at least 80 counted fields of each class**, **the PMCCNTR/CNTPCT ratio of the P class within 1e-3 of the S class's**) and each window's mean of class P's busy `T` at or below 96,450; any window above or invalid returns the milestone to him with the capture."* ("Counted fields" are read as the counted intervals of A81 D10.3 - *[rev 2, C7]* a reading, identical on *Capricorn One*, listed as A-Q1 (lxxiii); the Italian page no longer says "word for word".) The script below implements exactly this and adds nothing to it.

Python (`python3 -I -B`), with `--selftest`, planted-defect mutants and a second reader. **Inputs:** the K captures: *Capricorn One* two boots to `t` = 205 s, *State of the Art* one boot to 180 s. **Per boot:** the banner is a K image (` cores-k=on`); the capture passes `check_cores_log_grammar.sh`; no `FATAL` or `WARNING` (a stop). **The eight windows** `t` = 185, 190, 195, 200 of each *Capricorn One* boot: a window is the status line labelled `t` and its three `[CK]` lines. **Valid iff** (all four): `late == fields` (the existing `aw:` tokens `fields=` and `late=` of that status line); `throttled=0x00000000` on **every status line of the window** (the 5 s window ending at `t`: the status line itself; the state file words it: "the \"every status line\" is the ADR's gloss, A-Q1 (x)"); **at least 80 counted intervals of each class** (`n` of `CKP` and `CKS`); **the cross-check** `|rho_P / rho_S - 1| <= 1e-3`, `rho = cyc / ticks` of that class's `[CK]` line. **Per valid window:** `T_P = cyc_P / lines_P`; **PASS iff all eight windows are valid and each `T_P <= 96,450`**. Any window above 96,450 or invalid: the verdict is `SITTING (c): MILESTONE RETURNS TO FRANCESCO` (exit 1) with the numbers of all eight windows, and the session reports and proposes no rescue. **Recorded, not judged** (printed): per class and window the median, p95 and worst interval `T`; `T_S` against R0537's `S` = 125,938 (finding if the difference exceeds 7,934); `T_P' = T_P x 125,938 / T_S`; core 1's busy cycles and the six events per replay, core 0's `l1d` (event 5) per line; the lag, `fqw`/`ww`/`mw` ticks; `T_P - T_S`; the pooled p95 of `T` over the P intervals of windows 185-200 of a boot, *[rev 2, C4; rev 2.1, CE (iii)]* **taken from the boot's `[CH]` line** as the bin `[lo, hi)` holding rank `ceil(0.95 n)` (a 1,024-cycle resolution), printed as such and reported **'above'** (`lo` > 96,450 with the mean below), **'indeterminate at bin resolution'** (`lo` <= 96,450 < `hi`, with the mean below) or **'below'** (`hi` <= 96,450); the first two are findings, none is a stop; a boot with no `[CH]` has none; `ee` per window (finding if > 0 in S); core 1's probe; the worst replay and the Delta margin (6.6); the *State of the Art* boot's windows with the same readings. **Mutants:** a window with `late < fields`; `throttled` non-zero on a line; `n_P = 79`; `rho_P` 0.2 % off; `T_P` = 96,451; `T_P` = 96,450 (passes); a damaged `[CK]` check; a `FATAL`; a missing window; *[rev 2]* a damaged `[CH]` check; a pooled histogram whose p95 bin is above 96,450 with the mean below (flag, verdict unchanged); *[rev 2.1]* one whose p95 bin is `[96,256, 97,280)` (indeterminate, a finding, verdict unchanged) and one whose p95 bin is `[95,232, 96,256)` (below, no finding); a `snap=span` window (finding). The identity case passes.

### 6.8 `tests/check_cores_board_structure.sh` (A81 D10.7, D16, G0 F-J)

Structural, on sources and the linked ELF: (1) no `wfe`/`wfi` reachable from the field loop of `guest_run_kickstart` outside `park_loop`, `hang`, `smp_halt`, `smp_core0_fatal` (the K image's counted intervals; observed satisfiable: G0 `p_wfe.out`), **mutant:** a `wfe` in a wait; (2) the wiring: the descriptor filled before `smp_rpi4_release_all`; `am_machine_present_window` (non-hash images) before `am_machine_cores_start`; no `am_machine_shutdown` **after a successful** `am_machine_cores_start` and before the stage's returns *[rev 2, N3]*; the K wrapper's allowed calls; *[rev 2, B1]* the stage's machine-facing calls are exactly `am_machine_cores_start`, `am_machine_cores_set_class` and `am_bus_cores_quiesce(&m->bus)` and `board_cores.c` names no `am_machine_t`, no `g_machine` and no `m->`; *[rev 2, C2]* every print site of the field loop that does not end the run is the status block or is followed by `board_cores_k_taint()` *[rev 2.1, N5: the check covers `guest.c`'s three loop sites; the prints reached through the callbacks - `ks_field` -> `ks_swap_boundary` (11 `uart0_puts`), `ks_disk_swap` (19) in `main.c` - are named in the reading (A81 D10.6) and are outside it: they do not fire under hands-off]*; *[rev 2.1, CE (ii)]* **per image kind (C, H, W, K)**: the `cores:` block's call is under the guard of 5.1 and nowhere else (a mutant: the block printed under plain `AM_CORES`, image C prints it); `AM_CORES_FORCE_WAIT` is read only by `board_cores.c`; *[rev 2.1, CD]* every `board_cores_fatal_line` call names a site and the three sites are `step`, `switch` (K only) and `status`; the `set_class` return is tested for `AM_ERROR_WORKER_STALLED` before the generic refusal (a mutant: the order swapped); *[rev 2.1, CE (i)]* in the hash images the status-drain `FATAL` path calls `bh_flush()` before `uart0_tx_flush()` (a mutant: the call removed); (3) every string literal `board_cores.c` prints is in the grammar checker's token table (5.4); (4) the pair is `noinline`. Each with its mutant.

### 6.9 Run sheet (c) (Italian, `tests/target/run_sheet_c.md`, at Gate 3; the content)

- **Preconditions:** as 4.6, with *Capricorn One (Cydonia).adf* (boots 1-2) and *State of the Art (Spaceballs).adf* (boot 3) the only diskette in `/aminds/disks/`; the prediction written down before the capture (`T_P` 76-81 k plus 1-3 k; above about 90 k is the first sign of a cost the model did not hold; the bar is 96,450).
- **The boots:**

| boot | title | kernel | capture | stop |
|---|---|---|---|---|
| 1 | *Capricorn One* | `build-r0542-k-capricorn/kernel8.img` | `logs/r0542_c1_k.log` | `t=205s` |
| 2 | *Capricorn One* | the same | `logs/r0542_c2_k.log` | `t=205s` |
| 3 | *State of the Art* | `build-r0542-k-sota/kernel8.img` | `logs/r0542_c3_k.log` | `t=180s` |

- **After the boots:** `check_cores_log_grammar.sh` on each; `python3 cores_sitting_rule.py c <three captures>`; the second reader; the verdict and the eight window lines in the Release Document.
- **If any window is above 96,450 or invalid: the milestone returns to Francesco** with the captures and the numbers; the session stops there. A boot is repeated at most once and only by his call. A hang, `FATAL` or `WARNING` is a stop with a finding; a `FATAL` on a legal program also returns Q3.
- **The session stops at this sheet.**

### 6.10 The tripwire's stop, and what is not a stop

*Stops that end the session's work:* any of the eight windows invalid or above 96,450 (the milestone returns); a hang, `FATAL` or `WARNING` in any sitting (a `FATAL` on a legal program also returns Q3, R-Q3-RETURN, untouched); a sitting (b) FAIL (the hash lift is restored and nothing merges, A81 D15.2); a damaged or incomplete capture is repeated, never repaired. *Not stops* (findings): a worst replay above 1 ms (a Delta revision); a pooled p95 above the bar with the mean below *[rev 2: from `[CH]`]*; `fqw` > 0 on H; `T_S` outside 7,934 cycles of R0537's S; `ee` > 0 in S; a `void` core-1 probe or a torn or spanning snapshot. **The hand-off at each stop is the capture, the rule script's verdict and the Release Document's section with the numbers.**

---

## 7. Declared before any capture exists (A81 D14; ADR-0079 D5.2, D5.4, D11)

*[Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."), Amends A1-12, for the W image: see section 10.5 below.]*

| item | value | where |
|---|---|---|
| minimum counted intervals per class per window | **80** (a window has about 218, 109 of each; one extra print leaves 93, two leave 77) | 6.7 |
| cross-check tolerance | **1e-3** on `rho = cyc / ticks`, `|rho_P / rho_S - 1|` | 6.7 |
| `T` of a window | `sum(cyc) / sum(lines)` of the class's counted intervals | 6.4 |
| the class table, index, boundary, unit | `SSPSSPSSPSSPPPPP`; `watch.fields mod 16` at the read; `set_class`, `on_field`, read, rebase; the interval; first interval uncounted | 6.4 |
| taint | a print voids the interval and the 31 after (`taint = 32`); *[rev 2, C2]* tested at the read that ends the interval, before the decrement; any print of the loop | 6.4 |
| the bar and the window | `T_P <= 96,450` cycles, the window mean of class P, eight windows, all valid | 6.7 |
| bins | core 0 interval `T`: 1,024 cycles (256 + overflow); core 1 replay: 50 ticks to 5,000, 1,000 ticks to 54,000, overflow | 6.3-6.4 |
| the seqlock's retry limit; the torn-read rule | 8; `prev` not updated, next window `snap=span` *[rev 2, C1]* | 6.3 |
| Delta rule | worst replay **above** 54,000 ticks is a defect (the ratified 'above Delta / 100'); Delta >= 100 x the worst *[rev 2.1, N1: rev 2 still read '>= 54,000' here, against 6.6 and A81 D14.5]* | 6.6 |
| the pooled p95 *[rev 2, C4; rev 2.1, CE (iii)]* | the bin `[lo, hi)` holding rank `ceil(0.95 n)` of the `[CH]` line; windows 185-200; 'above' (`lo` > 96,450) and 'indeterminate at bin resolution' (`lo` <= 96,450 < `hi`) with the mean below are findings | 5.2, 6.7 |
| findings that are not stops | worst replay > 1 ms; pooled p95 above or indeterminate with mean below *[rev 2.1]*; `fqw > 0` on H; `T_S` outside 7,934 of 125,938; `ee > 0` in S; `void` probe; `torn` snapshot | 6.10 |
| sitting (b) | n >= 3,000 fields on each of boots 1-4 *[rev 2: fewer at 205 s is a FAIL]*; `[BH]` identical over the common prefix; every `[BF]` the host script determines equal *[rev 2, N1]*; no `FATAL`/`WARNING`; W pair: `fqw > 0` and `ww > 0` else INVALID *[rev 2: read per A-Q3]* | 4.5 |
| sitting (b)'s stop | at least 3,100 `[BH]` lines, never after 205 s | 4.6 |
| sitting (c)'s stops | `t = 205 s` (*Capricorn One*), `180 s` (*State of the Art*) | 6.9 |
| the forced-wait delay | `lfsr % 4,697` ticks before each step call; the LFSR of A81 D13.3 | 3.5 |
| the prediction | `T_P` 76-81 k plus 1-3 k; above about 90 k the first sign; 96,450 the stop | 6.9 |
| the verdict scripts | `cores_sitting_rule.py b|c`, second readers, mutants | 4.5, 6.7 |
| common | cold boots, hands off; fresh named build directories; image names of equal length; captures pass the grammar checker; `throttled=0x00000000` in every counted window; `start4.elf`, no `armstub*.bin` (his words); a capture with a lost byte is repeated, never repaired; a hang/`FATAL`/`WARNING` is a stop; no stop time above 205 s | 4.6, 6.9 |

---

## 8. Acceptance list (what Gate 4 reads on the host before Francesco sits)

1. `verify` green on the branch's head and on every commit (1.3).
2. R0541's cores host tests unchanged and green with `am_cores_worker_step` (2.2) and with the real assembly (2.3, aarch64 host).
3. `check_den_worker.sh` passes on the linked ELFs of C, H, W, K and kills its mutants; the frozen R4/R13-R15/B7/F1/CS3 and mutant 12 amended and green.
4. `offbuild_identity.sh check`: the eight default images byte-identical (kernel8.img and ELF).
5. `check_board_hash.sh` green; **`check_component_observation.sh` as committed green with no edit to R16, R17 or R18 (OFF view; PROTO P4)** and, if A-Q2 is answered (a), row (7c) extended to all of row (17)'s rules and green with exactly A81 D17.4's declared list and its mutants (D17.6) *[rev 2, B1; rev 2.1, CA]*; **the wiring compiles for each of C, H, W, K and the default configurations preprocess to the base's text** *[rev 2.1]*; `board_compare.sh --selftest` green; the planted wrong colour word fails; an R0522 capture unchanged; **the host end-to-end test of `[BF]` (4.3) green *[rev 2, C8]*; the host unit test of the K instrument (6.4) green with its six mutants *[rev 2, C2, C5]*; `cores_mutants` all 28 *[rev 2, N12]***.
6. `check_cores_log_grammar.sh`, `cores_sitting_rule.py b|c --selftest`, their second readers and mutants green; a synthetic H, W and K capture through each. *[rev 2: with `wws`, `site=`, `snap=span` and `[CH]`.]*
7. `check_cores_board_structure.sh` green with its mutants.
8. The images' sizes and sha256; the run sheets (b) and (c) in Italian.
9. R-Q3-RETURN untouched; the pass rules of A81 D14 verbatim.

---

## 9. What Gate 2 should attack, and what is unsettled

*[Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."), Amends A1-12, for the W image: see section 10.7 below.]*

1. **The `[BF]` pairing rule** (4.4 step 2): "the valid `[BF]` lines that precede the last valid `[BH]`" and its soundness argument (A81 D8.5): is a `[BF]` printed before `[BH] n-1` always determined by the script? In particular, a `[BF]` of a wrapping step that also closed lines of the next field.
2. **The interval and the drain's charge** (A81 D10.3-D10.4): that the S -> P call lands in S and the P -> S drain in P, and that `T_S`'s upward bias cannot move the stop.
3. **The probe narrowing** (A81 D5.5, A-Q1 (xxii)): a `void` core-1 probe not invalidating a window.
4. **The host test of the assembly worker stops by fixed rounds and a process exit** (2.3; N13): that the primary form is sufficient on the CI host.
5. **The K cell's seqlock on a core that may also be preempted** (it is not: no interrupts, DAIF masked) and the cost of the publish; the unprototyped PMU pair (F-K).
6. **W9 rule 1's K clause relies on `noinline` surviving `-flto`** (it does for the attribute in GCC 15.2; PROTO did not build the pair).
7. **The status-read drain of 5.5.2 item 3**: the form is now fixed (`am_bus_cores_quiesce(&m->bus)` at the head of the status block, `site=status`); Gate 2 should check the cost is charged to the right class and that a HAL call of a bus function (§14.2) is acceptably listed.
10. *[rev 2]* **A-Q2's wiring (A81 D17; 5.5)**: that the ON-view list is complete (P4 ran only the pieces the prototype wrote, and rev 2 ran two of row (17)'s five rules; **rev 2.1 ran all five against a wiring that compiles** (`p_g2r21_onview.out`), but Gate 3's code may add a read), that the OFF-view blindness of R16/R18 is the right thing to close by extending (7c), and that no option of A-Q2 is a circumvention.
11. *[rev 2]* **The K cell's reader/writer protocol and its codegen (A81 D9.2; P5)**; **the taint test at the read that ends the interval (D10.6)** against R0536's `smp_bar.c`; **the `[CH]` pooled p95 (D7.3)**; **the `pend`/`lag` clamp**; **the end-to-end `[BF]` test (C8)**.
8. **The hash image's pace** (4.6): the stop is a count of `[BH]` lines; the wall time is not known.
9. **The trailing delay of the forced-wait loop** (A81 D13.3, 3.5): the delay count is the number of step calls, not of replays.

---

## 10. Amendment A1 - the W image's working depth and the hold *[A1 rev 2: RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."): A1-Q1 none struck, A1-Q2 (a), A1-Q4 (a), so every conditional below holds; where it and `docs/adr/0081-denise-replay-on-core-1-board-instruments.md` (last section) differ, the ADR wins]*

Source: `docs/adr_0081_A1.md` (D18-D23). Nothing above this section is edited; the sections named below are amended **by this section** (A1 is ratified) and carry a pointer note since the ratification commit; their own text is not edited. *[A1 rev 2: if A1-Q2 is (b) (depth 32 and no hold), 10.1's `fw_hold` and everything that names it, the reads of 10.1 item 5 and the constants of 10.5 other than the depth fall; 10.2-10.4 and the rest stand.]*

### 10.1 3.5 *Forced-wait* - the wrapper's shape *[A1 rev 2: amends 3.5's last-but-one paragraph]*

`smp_den_worker_main_fw.c` gains, before the existing loop body, one inlined function and its state: the LFSR's static and the hold's `pprev` become **one struct of core 1's own, alone in a 64-byte line** (ADR-0081 D9.2's rule for the K image's equivalents; A1 N12): `static struct { uint32_t lfsr; uint64_t pprev; } g_fw __attribute__((aligned(64))) = { FW_LFSR_SEED, 0u };` and `static inline __attribute__((always_inline)) void fw_hold(am_cores_t *c)`; the loop becomes `for (;;) { fw_hold(c); d = lfsr_next() % 4697u; t = cntpct(); while (cntpct() - t < d) {} if (am_cores_worker_step(c) == 0u) break; }`. `fw_hold` (the prototype is `docs/prototype/a1r2_hold_depth.patch`; rev 1's is `a1_hold_depth.patch`):
1. `p = acquire(c->P.pub)`; `r = acquire(c->den->replayed_serial)`; `moved = (p != g_fw.pprev)`; `g_fw.pprev = p`; return if `!moved` or `p <= r` or `p - r < 4` *[A1 rev 2, C1: the trigger is 4, rev 1's was 8]*.
2. `t0 = tq = cntpct(); plast = p;` then loop: `now = cntpct(); p = acquire(c->P.pub);` exit if `p - r >= c->pool_n`; else if `p != plast` { `plast = p; tq = now` } else if `now - tq >= 10800` exit; and exit if `now - t0 >= 270000`. (`r` is not re-read in the loop: core 1 alone advances `replayed_serial` in W and it does not replay during the hold.)
3. Constants (ticks of the 54 MHz counter, `cntpct_el0`): trigger **4** records, quiet 10,800 ticks (200 us), bound 270,000 ticks (5 ms), as plain `#define`s `FW_HOLD_TRIG`, `FW_HOLD_QUIET`, `FW_HOLD_MAX` beside `FW_DELAY_MOD`. **No `#ifndef` override of any of them, no `FW_NOHOLD`, no `FW_STATS`** *[A1 rev 2, C6.4]*: the file the board runs has one value of each. A host test that needs another value compiles a configure-time `sed` copy and says so (as the build already does for `cntpct_el0`). Includes: `<stdint.h> <stddef.h> "aminds/am_cores.h" "aminds/am_denise.h"` (W4: machine headers). Exactly two mentions of `cntpct_el0` in the file (the CMake guard of the host copy).
4. The measure-only counters of the prototype (`a1r2_fwstats.patch`) are **not** part of the image.
5. *[A1 rev 2, C2]* The loads of `c->P.pub`, `c->den`, `c->pool_n` and `c->den->replayed_serial` from this HAL unit amend ADR-0080 D4.2 (as amended by row 32) and ADR-0081 D3.1 (A1 rows A1-15, A1-16); they write nothing.
6. *[A1 rev 2, C3]* For core-0 waits other than the full queue only the 200 us rule releases core 1 (A1 D19.5; A1-Q4); the AM_CORES_CHECK predicates are not changed.

### 10.2 4.1 *Options, refusals, banner, matrix* - the define and the token *[A1 rev 2: amends 4.1; no option and no refusal is added]*

When `AMINDS_CORES_FORCE_WAIT` is ON, `src/hal/rpi4/CMakeLists.txt` defines **`AM_DEN_DEPTH=32u` on every unit of the image** (the machine sources and the wrapper: one value of the macro in the image, A1 N7) beside the `AM_CORES*` definitions and appends ` cores-depth=32` after ` cores-fw=on` (and before `board-hash=on`) to the banner's configuration string. `include/aminds/am_cores.h` defines `AM_DEN_DEPTH` as `AM_DEN_POOL` unless defined, and carries, beside the define, **`_Static_assert(AM_DEN_DEPTH >= 2u && AM_DEN_DEPTH <= AM_DEN_POOL, "AM_DEN_DEPTH: the working depth must be in [2, AM_DEN_POOL] ...")`** *[A1 rev 2, C7: `am_bus_den_start` checks only `n_recs < 2u`; a depth above the array would write past `den_rec`]*; `src/machine/am_machine.c` (the `am_bus_den_start` call under `AM_CORES`) and `src/machine/am_bus.c` (`am_bus_cores_start`'s equality) use it instead of `AM_DEN_POOL`. The matrix row W reads: H plus `FORCE_WAIT`, depth 32. `check_cores_options.sh` checks that W's configure line defines it and prints the token, and that C, H and K do neither. The thirteen refusals are unchanged. **CS10** of `tests/check_cores_structure.sh` gains the sixth library of 10.4 (A1-25), amended where it lives at Gate 3.

### 10.3 4.3 *The hash and forced-wait images* - "W's wrapper is 3.5's" *[A1 rev 2]*

Stands, with 3.5 as amended by 10.1. The H image is unchanged (depth 256): `fqw` > 0 on H stays a finding and stays 0.

### 10.4 4.5 and 4.6 *The verdict and run sheet (b)* *[A1 rev 2]*

`cores_sitting_rule.py b` requires ` cores-depth=32` in the banner of a W boot (the role W is still ` cores-fw=on`) and **refuses a W capture without it** ("an old W image"); **`tests/host/cores_sitting_rule_b2.sh`, the second reader (it parses `cores-fw=on` at line 48), requires and refuses the same** *[A1 rev 2, C6.1]*, and the primary script's `--selftest` and a mutant gain the refusal; `check_cores_log_grammar.sh` accepts the token in a W banner and fails it in any other. **The host build at depth 32** *[A1 rev 2, C6.2]*: a new machine library `aminds_machine_cores_d32` (`AM_CORES AM_DEN_DEPTH=32u`), a sixth PUBLIC -D set beside CS10's five, linked only by the new test `test_den_worker_asm_w32.c` of this release; the existing `test_den_worker_asm` stays on `aminds_machine_cores` at depth 256. Run sheet (b), Italian, at Gate 3 after ratification: *[A1 rev 2, C6.3, C8: Francesco's D1 (a), D2 "ripeti" and D3 (b) are recorded in A1 Context 0.]* **The H boots are not repeated** (D1 (a): picocom's own lines are stripped, then the cut-tail rule applies); his D2 "ripeti" concerned boot 3, **already repeated as boot 3bis** (old W image, `logs/r0542_3bis_w.log`), which stands as boot 3's capture and is **retired** with the old W pair; boots 3-4 of the new pair use the **new** W image (name of equal length, `build-r0542-w-sota/` rebuilt from the committed tree; sizes and sha256 printed by `build_bench_images.sh`); the prediction line is **`fqw > 0` and `wws > 0` on both boots**; the stop is the same (at least 3,100 `[BH]` lines or 205 s; the estimate is 77-79 s of fields, A1 D22.3); the report also gives `fqt`, `fqt / fqw`. **Two exporter builds** are needed (A1 N9): the H captures and the old W's carry the build id `63fee210…`, the new W image's another, and `board_compare.sh:287` refuses an exporter whose id differs from the capture's. A pair with either counter 0 is INVALID, not a pass. Sitting (c) comes before the new pair (his "R0542: seduta c prima della b: sì").

### 10.5 7 *Declared before any capture exists* - added rows *[A1 rev 2]*

| item | value | where |
|---|---|---|
| the forced-wait image's working depth | **32** of the 256-slot array (`AM_DEN_DEPTH`), range-asserted `[2, AM_DEN_POOL]` | 10.2 |
| the hold: trigger, quiet, bound | **4 records** (rev 1: 8); 10,800 ticks (200 us); 270,000 ticks (5 ms) | 10.1 |
| the hold's margin to Delta | operative bound for a non-`fq` wait about 354 us (282 times below Delta 100 ms); the cap 5 ms is Delta / 20 (5.15 ms with a delay and a replay, 19 times) | A1 D20 |
| the forced-wait delay | `lfsr % 4,697` ticks before each step call (**unchanged**), the hold before it | 3.5, 10.1 |
| override knobs in the image | **none** | 10.1 |
| the W pair's prediction | `fqw > 0` and `wws > 0` on both boots, with the condition for failure stated (A1 Context 4) | 10.4 |
| the W banner | ` smp-cores=on cores-fw=on cores-depth=32 board-hash=on` (order as the existing tokens) | 10.2 |

### 10.6 8 *Acceptance list* - added items *[A1 rev 2]*

10. The prototype's R3 and R4 as tests of this release (`tests/host/`, new file `test_den_worker_asm_w32.c`, linked to `aminds_machine_cores_d32`): the real assembly worker with the hold at depth 32 over 3,100 fields of *State of the Art*: `fqw > 0`, `wws > 0`, F-line digest and row chain equal to the serial run's at 256; the same at 256: `fqw == 0` (the necessity result); the same with the host clock hook (Delta_h): no stall. Mutants: the hold removed (`fqw` falls), the hold's bound removed (the injected-clock stall), the `moved` test removed (`by_quiet` rises), depth 256 on the W image (the options check), **an `AM_DEN_DEPTH` outside `[2, 256]` (the build fails)**.
11. `test_cores_bf_e2e` at depth 32: `PASS over 3,099 fields`, as `a1_bf_e2e_depth32.out`.
12. `check_den_worker.sh` on the W ELF (the new reads and the new struct); `check_component_observation.sh` unedited green (rows (1)-(17), (7c)); `check_cores_structure.sh` green (CS10 with its sixth pin); `offbuild_identity.sh check`: the eight default images byte-identical.
13. *[A1 rev 2]* `cores_sitting_rule.py b --selftest` and `cores_sitting_rule_b2.sh` both refuse a W capture without ` cores-depth=32`.

### 10.7 9 *What Gate 2 should attack, and what is unsettled* - added items *[A1 rev 2]*

12. **The bound of the occupancy** (A1 Context 2): that the lag at any moment is at most 1 plus the lines the current step has closed, for *every* path (the Paula guard, a failed step, the reset's open, `wrap_pending` carried over a failed step) - Gate 2 attempt 1 verified it.
13. **The step census** (A1 Context 3) is *State of the Art*'s first 3,100 fields on the host (6,000 in Gate 2 attempt 1's run: still 199 at most); the board's `max_step_cck` agrees at 199 lines, but the board's distribution of long steps is not measured; depth 32 holds for the 58-line shortest and would need re-deriving for another title (R-W-STEPS).
14. **The hold as a third core-1 wait** (D19.5): *[A1 rev 2]* two of the three exits are time; for every core-0 wait other than the full queue only the 200 us rule frees core 1 (A1-Q4); no deadlock is possible (core 0 stores `pub` only at a close and at start).
15. **The first board run of the full-queue wait**: a `FATAL cores-stall wait=fq` would be a finding with its attribution (R-Q3-RETURN); the operative margin to Delta is 282 times.
16. **The pace** (D22.3) is derived from the first W pair (24.9 ms a field); the stop is a count of lines.
17. *[A1 rev 2]* **The condition on `rho`** (A1 Context 4): the queue fills only if core 0's line inside a long step is less than 0.90 (58 lines) to 0.97 (143 lines) of core 1's cycle with trigger 4; the board's evidence is 0.70-0.73 (inferred); the pair can fail on it.
