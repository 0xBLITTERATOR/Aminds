# SPEC - R0542 Denise's replay on core 1, the board half (Gate 3's specification)

**Status:** PROPOSED with ADR-0081 (revision 1, R0542 Gate 1, 2026-10-12, Sonnet 5.5). Normative for Gate 3 **once Francesco ratifies A-Q1**; until then it is a draft, and where it and ADR-0081 disagree ADR-0081 wins (and this file is fixed). It carries **no decision that is not a numbered item of ADR-0081's A-Q1**: it implements D1-D16 and says how. Authority order while the release is open: Manifest -> Release Document -> ADR-0079, ADR-0080, ADR-0081 -> this specification -> the acceptance tests -> the code.

**Base:** `main` at `9e91961e` (R0541 frozen at `341e985e`). **Branch:** `r0542-gate3`, pushed, based on `main` (ADR-0081 D15). **Nothing here is run on the board by the session**: the session builds, scans and tests on the host, writes the run sheets, and stops at each sitting (CLAUDE.md).

**Citations.** ADR-0081 = "A81 Dn"; ADR-0080 = "A80 Dn"; ADR-0079 = "A79 Dn"; Gate 0 = "G0 n / F-x"; the prototype = "PROTO P1-P3" (`docs/prototype/`).

**Two ordered parts of one Gate 3** (A81 D15): **Part A** = sections 2-5 (the host function and tests, the worker and its checks, the board options, the hash and forced-wait images, `[BF]`, `board_compare.sh`, the grammar for H and W, run sheet (b)); **Part B** = section 6 (the PMU pair, the K cell, the K image, its instrument, the rule script, run sheet (c)). Section 7 is the declarations; section 8 the acceptance list; section 9 what Gate 2 should attack.

---

## 1. Scope, order, and the evidence per part

### 1.1 What is built

`src/machine/am_cores.c` and `include/aminds/am_cores.h` (one function); `src/hal/rpi4`: `smp_entry.S` (one branch, under the option), new `smp_den_worker.S`, `smp_den_ctx.[ch]`, three wrapper units, `board_cores.[ch]` (the accessors and printers), `am_pmu_rpi4.[ch]` (the pair, under the K option), `board_hash.[ch]` (`[BF]`), `guest.c`, `main.c`, `CMakeLists.txt`, comments of `mmu.h` and `link.ld`; `tools/board_compare.sh`; `tests/` (new checks, amended checks: A81 D16); `releases/R0542_Denise_Core1_Board/tests/` (the release's own new tests: `host/`, `target/`; CLAUDE.md: a release's NEW tests go in its own `tests/`).

### 1.2 What is not

The default's flip; any other component on a core; the GIC; `reference/`; the Manifest; the Roadmap; a sitting of image C; the milestone's closing speedup sitting; *Workbench 1.3* for the tripwire; `src/machine` beyond `am_cores_worker_step`.

### 1.3 The commit order of Gate 3 (every commit keeps `verify` green: a test whose text pins the old shape is amended in the commit that changes the shape - R0541's Gate 4 recorded four commits that did not)

**Part A**
1. **A1** `am_cores_worker_step` and `am_cores_worker_run` as its loop; CS3 and mutant 12's anchors amended where they live; R0541's host tests rerun (2).
2. **A2** the board options, the eleven refusals, `-fno-lto` for `am_cores.c`, `-mno-outline-atomics` image-wide, the size assertion and the comments (4.1-4.2); `check_smp_flip.sh` F1 amended; the identity script (`cmp` of the eight default images) run.
3. **A3** the descriptor unit, `smp_den_worker.S`, the entry branch, the neutral wrapper, the stack paint, `main.c`'s fill; `check_smp_release.sh` R4/R13-R15 and `check_smp_barrier.sh` B7 amended; the host test of the real assembly worker (2.3).
4. **A4** `tests/check_den_worker.sh`, its scanner, `--selftest`, the mutants (3.4).
5. **A5** the hash image: no window, the standalone sink, the `[BF]` routine and its host test, the `cores:` block for H, the `FATAL` printer, the deadline hook, the stage wiring (4.3, 5); `check_board_hash.sh`; R16/R18 run, amended only if the run shows a change.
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

R0541's `cores_*` tests: `cores_fa`, `cores_layout`, `cores_queue`, `cores_queue_check`, `cores_merge`, `cores_reset`, `cores_stall`, `cores_teardown`, `cores_teardown_tsan`, `cores_mark`, `cores_sinks`, `cores_switch`, `cores_live` (full), `cores_live_outline`, `cores_live_plain`, `cores_live_tsan`, `cores_wake_lat`, `cores_off_preprocessed_identity`, `cores_structure_check`, `cores_structure_selftest` and `cores_mutants` (28 mutants). The host harness (`tools/refexport/rx_cores.c`) still calls `am_cores_worker_run`. **Two frozen texts pin the old shape and are amended in A1** (A81 D16): `tests/check_cores_structure.sh` CS3 (`am_cores_worker_run` calls only `am_cores_worker_step`; `am_cores_worker_step` calls only `am_denise_*` and `am_cores_check_fail`) and `releases/R0541_Denise_Core1/tests/host/mutate_cores.sh` mutant 12's anchors (a `static` cursor read in `am_cores_worker_step` and incremented before `return 1u`). The message of `tests/check_denise_process_structure.sh` "R0541 ON (18)" is annotated (the `lock_me` assignment moves to `am_cores_worker_step`); the check passes unchanged.

### 2.3 R0541's tests with the real assembly worker (A81 D2, ADR-0080 D15.7; R0536's precedent: the worker assembled for the host)

A new test, `tests/host/test_den_worker_asm.c` of this release, links `smp_den_worker.S` itself (not a copy) with: a host `smp_den_worker_main` (C, the neutral wrapper's body plus a stop check), a host `g_den_ctx` filled with the addresses of a `cores` machine (as `main.c` fills it), a scratch word as the late area (`x26`), and runs R0541's T-LIVE-quick and T-FA scenarios (the harness `cores_harness.h` with the worker thread's entry changed to the assembly). It runs **only on an aarch64 host** (the instructions are aarch64); on another host it prints `SKIPPED: not an aarch64 host` and the verdict of R-HOST-ASM stays open for the board. The assembly has no exit, so the harness **stops the thread after the machine is quiesced** (`am_machine_cores_stop` has returned: `replayed_serial >= pub`) by `pthread_cancel` with asynchronous cancellation (the thread is idle in `wfe`, holds no lock); this is the harness's, never the assembly's, so the assembly stays exactly the board's. The test also asserts the form the board check pins (3.4 rule 8) on the assembled object and the form of the monitored address (`&cores->P.pub`), and runs a mutant (`b.ne`) whose S-field behaviour is shown by the wake counter. **Unsettled for Gate 3 (named in section 9):** whether async cancellation in `wfe` is reliable on the CI host; the fallback is a process-exit stop (the test runs a fixed number of rounds and exits, as R0536's litmus did).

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
| `src/hal/rpi4/board_cores.h`, `board_cores.c` | HAL accessors and printers (5.5) |

Exactly one of the three wrapper units is compiled into an image, the one its options select; each defines the one entry symbol `smp_den_worker_main(am_cores_t *c)`.

### 3.2 The assembly, the descriptor, the constants

The loop is A81 D2.2 verbatim. `smp_entry.S` `smp_idle` (under `AMINDS_SMP_CORES`): `cmp x21, #1; b.eq smp_den_worker` before the existing body; OFF: unchanged. `main.c` fills `g_den_ctx` immediately before `smp_rpi4_release_all()` (`pub = (uint64_t)(uintptr_t)&g_machine.cores.P.pub`, `repl = ...&g_machine.denise.replayed_serial`, `cores = ...&g_machine.cores`; address-of only, no machine state is read) and the K/H/W/C wrappers all read nothing else of the HAL.

**The stack paint** is the first act of `smp_den_worker_main`'s caller: in `smp_den_worker` before `dw_loop`, a short loop stores `SMP_STK_PATTERN` over this core's own stack region below the live frame (the stack is `g_smp_stack`'s 16 KiB slice for the core, above the canary: `smp_layout.h`); the exact bounds are `smp_layout.h`'s symbols for the core. Core 0 reads the high-water mark (the lowest address no longer holding the pattern) at the status print. The canary rules of `check_smp_release.sh` (R16 there) are not changed: core 1 writes only core 1's slice.

**The constants W9 uses** (rules 1 and 5): the allowed system registers of rule 1 are `cntpct_el0` everywhere, and, in K images and inside the two pair functions only, `pmccntr_el0`, `pmcr_el0`, `pmcntenset_el0`, `pmovsclr_el0`, `pmccfiltr_el0`, `pmceid0_el0`, `pmevcntr0_el0` ... `pmevcntr5_el0`, `pmevtyper0_el0` ... `pmevtyper5_el0` (the registers `am_pmu_rpi4.c` itself uses). Rule 5 forbids a literal (a `movz`/`movk` sequence, a literal-pool word, an `adrp` page) with a value in `0xFC000000-0xFFFFFFFF` (the BCM2711 peripheral window: the PL011, the mailbox, the PMU's MMIO block, the interrupt controllers) in the C range.

### 3.3 The allow-list (rule 4), fixed

`am_cores_worker_run`, `am_cores_worker_step`, `am_denise_replay`, `am_denise_process_reset_only`, `am_denise_reset`, `den_apply_entry`, `den_collide_rebuild`, `den_replay_range`, `den_fold`, `am_lock_take`, `am_lock_try`, `am_lock_drop`, `memcpy`, `memset`; in K images also `am_pmu_rpi4_worker_begin`, `am_pmu_rpi4_worker_read`. Clone suffixes (`.lto_priv.N`, `.constprop.N`, `.isra.N`, `.part.N`, `.cold`) are resolved to the base name. The root `smp_den_worker_main` is the range's entry and not itself a target. PROTO P3 (`docs/prototype/p_g1_w9.out`): both wrappers reach 10 functions, all in the list.

### 3.4 `tests/check_den_worker.sh` (A81 D4)

A shell front-end and a Python scanner (`python3 -I`), in the form of `check_log_grammar.sh` and `check_pmu_confinement.sh`. Inputs: the linked ELF of an image (`objdump -d`, `nm`), the image kind (`C|H|W|K`, from the ELF's banner string or an argument), and the sources. Output: one line per rule, `[PASS]`/`[FAIL]`, exit 1 on any failure. The rules are A81 D4's 1-9:

| rule | what the scanner does | mutant that kills it |
|---|---|---|
| 1 | every `mrs`/`msr` in the range is `cntpct_el0`, or (K) a register of 3.2 inside one of the two pair functions | a PMU `mrs` in the neutral wrapper; one in the K wrapper |
| 2 | no `svc hvc smc sev sevl wfi` and no `wfe` in the range | a `wfi`; a `wfe` |
| 3 | no `br`, no `blr` in the range | a `blr` (a function pointer) |
| 4 | every `bl`/`b` target (and `b.cc`/`cbz`/`tbz`) is a function in 3.3 | a call to `uart0_puts`; a callee inlined |
| 5 | no literal in the peripheral window | a `movz/movk` of `0xFE201000` |
| 6 | no `__aarch64_*` symbol in the image (`nm`) | a reference to `__aarch64_swp4_acq` |
| 7 | exclusive-pair and LSE instructions only in `am_lock_take`, `am_lock_try`, and (whole image) the one `ldaxr` of `dw_loop` | a `ldaxr` in `am_denise_replay` |
| 8 | the assembly's form: `ldar xA,[xR]; ldaxr xB,[xP]; cmp xB, xA; b.hi; wfe; ...; b dw_loop`; the compared register is the `ldaxr`'s; the address register is loaded from `CTX_PUB`; exactly one `bl` | `b.ne`; the address loaded from `CTX_REPL`; a second `bl` |
| 9 | source rules: W4's include set in the three wrappers; none names a UART, PMU (K wrapper: only the pair), MMU, framebuffer, audio or storage symbol | an `#include "uart0.h"` in a wrapper; `mrs` text in the K wrapper |

`--selftest` plants each mutant in a copy of the listing or sources and requires its named rule (and no other) to fail; the identity case (no mutant) must pass on each of the images the check is given. The check is run on the linked ELF of **every** cores image built (C, H, W, K) by `build_bench_images.sh` and by the identity script's cores configurations. The frozen assertions of ADR-0074 D8.1-D8.2 are amended where they live (A81 D16): `check_smp_release.sh` R4 (no `bl` in `smp_entry.S` ... is replaced under the option by: the only `bl` of the file's worker is in `smp_den_worker.S`), R13-R15 and the idle-loop shape of R14 (`smp_idle` has the `cmp x21, #1; b.eq` form under the option), `check_smp_barrier.sh` B7 and the rules that pin `smp_entry.S` unchanged (the pin holds with the option OFF; with it ON the file's diff is exactly that branch).

### 3.5 The wrappers' code (shapes)

*Neutral* (`smp_den_worker_main.c`): `#include <stdint.h> <stddef.h> "aminds/am_cores.h"`; `void smp_den_worker_main(am_cores_t *c) { (void)am_cores_worker_run(c); }` (PROTO: `p_wrapper_neutral.c`).
*Forced-wait* (`smp_den_worker_main_fw.c`): `for (;;) { d = lfsr_next() % 4697u; t = cntpct(); while (cntpct() - t < d) {} if (am_cores_worker_step(c) == 0u) break; }` with `lfsr_next` the 32-bit Galois LFSR of A81 D13.3 (state in a static of the unit, seed `0x0000ACE1`, `x = (x >> 1) ^ (-(x & 1u) & 0x80200003u)`), `cntpct()` = `isb; mrs ..., cntpct_el0` (PROTO: `p_wrapper_step.c` is its shape with a different LFSR). *K*: 6.1.

---

## 4. Part A - the board: options, images, `[BF]`, comparison, run sheet (b) (commits A2, A5-A8)

### 4.1 Options, refusals, banner, matrix (A81 D6)

`src/hal/rpi4/CMakeLists.txt`: `option(AMINDS_SMP_CORES ... OFF)`, `option(AMINDS_CORES_K ... OFF)`, `option(AMINDS_CORES_FORCE_WAIT ... OFF)`. With `AMINDS_SMP_CORES`: `add_compile_definitions(AM_CORES=1)`, `add_compile_options(-mno-outline-atomics)` and `add_link_options(-mno-outline-atomics)` (every unit and the link line), the sources `src/machine/am_cores.c` (with `set_source_files_properties(... COMPILE_OPTIONS "-fno-lto")`), `smp_den_worker.S`, `smp_den_ctx.c`, `board_cores.c` and the one wrapper unit; with `AMINDS_CORES_K` also `AM_CORES_SWITCH=1` and the K sources; the banner's configuration string gains ` smp-cores=on`, ` cores-k=on`, ` cores-fw=on`.

**The eleven refusals** (`message(FATAL_ERROR ...)`, each saying what to type; wording in the style of R0535/R0539): (1) `CORES` without `AMINDS_SMP` (`type -DAMINDS_SMP=ON`); (2) with `AMINDS_SMP_BARRIER`; (3) with `AMINDS_SMP_FAULT_TEST`; (4) with `AMINDS_SUBSTRATE_PROBE`; (5) with `AMINDS_ENGINE_PROFILE`; (6) `CORES_K` without `CORES`; (7) `CORES_K` without `AMINDS_KICKSTART_ROM`; (8) `CORES` without `AMINDS_KICKSTART_ROM`; (9) `CORES_K` with `AMINDS_BOARD_HASH`; (10) `FORCE_WAIT` without `CORES`, without `AMINDS_BOARD_HASH`, or with `CORES_K`; (11) `AMINDS_SMP=ON` with `AMINDS_BOARD_HASH=ON` without `CORES` (the existing refusal at `CMakeLists.txt:555-557`, its condition becoming `AMINDS_SMP AND NOT AMINDS_SMP_CORES`, its text keeping ADR-0078 D2 and adding "R0542: or give -DAMINDS_SMP_CORES=ON"). `check_smp_flip.sh` F1 (the refusal texts) is amended. A configure test (in this release's `tests/host/check_cores_options.sh`) configures the eleven refusals and the accepted combinations of 4.1's matrix and asserts each message and each success.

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

- **No window (H, W).** `guest_run_kickstart` skips the `am_machine_present_window` call (`guest.c`, the block after `am_machine_present_start`) when the image is H or W (`#ifdef AMINDS_BOARD_HASH` with `AM_CORES`: the existing hash image, without cores, keeps its behaviour); `main.c` does not call `guest_set_present_window` for them. Every other cores image calls the window **before** `am_machine_cores_start`.
- **The standalone hashing sink.** `board_hash.c` gains `bh_frame_sink()`, an `am_display_sink` whose `on_line` folds `(vpos, units, colour[units])` of each delivered row into the running FNV-1a 64 (with `vpos` taken as 0 for a row whose `flags` bit 0 is set), counts `lines`, and whose `on_frame` sets a flag; it draws nothing and calls no other sink. `main.c` passes it as the `disp` argument of `guest_run_kickstart` in H and W (no new `am_machine_attach_display_sink` call site; no `->on_line(` forward). *Audio:* the existing audio sink stays attached as in the R0522 hash image (the samples are not part of `[BF]`).
- **`[BF]`.** After each `am_machine_step` return at which the sink's flag is set, `bh_frame_emit()` builds `[BF] <n> <hash> <lines> <check>` (decimal `n` from 0; 16 lowercase hex digits for the hash and the check; the check is FNV-1a 64 of the text up to the last space, as `[BH]`'s), appends it with `bh_append` (the reserve rule of `[BH]`: never dropped by it), and clears the flag, the hash and the line count. The test of the flag is in `guest_run_kickstart` right after `am_machine_step` returns and before the boundary processing (the order of the exporter: the F line is written after the step, before the next advance).
- **The `cores:` status block** for H and W is printed by `board_cores_status_field()` (5.5); H prints `kind=h`, W `kind=w`.
- **W's wrapper** is 3.5's. **Banner:** H has ` smp-cores=on`; W also ` cores-fw=on`.
- **`check_board_hash.sh`** gains a clause: `bh_frame_sink` prints nothing, calls only the hash function and `bh_append`'s emitter, and `main.c` passes it as `disp`; and R16 (a) and (e) and R18 are run against the modified tree (they are predicted to pass unchanged; any row they flag is amended where it lives with the annotation "R0542 / ADR-0081").
- **The host test of the routine** (`tests/host/test_bf_routine.c` of this release): the board's hashing sink and the real exporter's `on_line` (`refexport.c`) are fed the same synthetic rows (R0522's T-FA recipes, with flags bit 0 set and clear, `units` 1..456, a row at `vpos` 0) and must produce the same hash and line count; mutants: one wrong colour word in the board's input; the `vpos` rule dropped; `<check>` off by one byte (the checker of 4.4 must call it damaged).

### 4.4 `tools/board_compare.sh` step 6 (A81 D8.5)

Inserted after the existing step 5; the existing steps, strings and exit codes are unchanged. If the banner's configuration holds ` smp-cores=on`:

1. collect, in capture order, the `[BF]` lines; a line is **valid** if it has five space-separated fields (`[BF]`, `n`, a 16-hex hash, a decimal `lines`, a 16-hex check), its check equals `oracle fnv` of its text before the last field (the way `pre.j` is made for `[BH]`), and its `n` is the next expected ordinal; the first invalid line ends the run of valid lines (a **damage**);
2. keep the valid lines that precede, in capture order, the last valid `[BH]` line (the one the existing step 5 compares last);
3. from the host replay's manifest (`host.manifest`, already produced by step 4) take the F lines in order; if there are fewer F lines than kept `[BF]` lines the verdict is `FAIL at [BF] <k>: the host run has only <m> F lines`; compare, for each kept line `n`, its hash with field 3 and its `lines` with field 6 of F line `n`; the first difference is `FAIL at [BF] <n>: board <hash> <lines>, host <hash> <lines>` and exit 1;
4. a **damage** at step 1 prints `DAMAGED at [BF] <n>: ...` and exit 3 after the comparison of the lines before it; **zero valid `[BF]` lines in a cores capture is a damage** (`DAMAGED at [BF] 0: no valid [BF] line in a cores capture`);
5. on success print `BF: <k> lines equal` before the existing `PASS over n fields ...` line, which is unchanged.

A capture without ` smp-cores=on` (every R0522 capture) takes no new step and prints exactly what it printed. **Tests** (`tests/host/test_board_compare_bf.sh`, `board_compare.sh --selftest`, this release's): a golden capture (a host run of the exporter piped through the board's emission) passes; a flipped hash digit fails with its `n`; a **planted wrong colour word** in the synthetic rows fails; a damaged line (one byte changed) is DAMAGED, never FAIL; a lost line (a gap in `n`) is DAMAGED; a cores capture with its `[BF]` lines removed is DAMAGED; an R0522 capture is unchanged. `--selftest` is a new mode that runs these on synthetic captures built in the script.

### 4.5 `cores_sitting_rule.py b` (the verdict of sitting (b))

> **The rule exactly as ratified** (ADR-0080 D14, restated; Francesco's R0541 Q5 "sì"; A81 D14 changes nothing of it): *"Sitting (b): the hash image, State of the Art, two cold boots to at least 3,000 fields; PASS iff `board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each, the two boots' `[BH]` lines are identical over the common prefix, no `FATAL` or `WARNING`, and every `[BF]` equals the host's frame hash; plus a forced-wait pair of boots (a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles, so that core 1 is the slower side and `fq` and `ww` run thousands of times) that must show the same stream **and `fqw` > 0 and `ww` > 0** (a pair that never waited is INVALID, not a pass)."* The script below implements exactly this and adds nothing to it.

Python (`python3 -I -B`), in `tests/` of this release; `--selftest` with planted-defect mutants; a second reader (a different implementation of the same rule, in awk, run by the run sheet and required to agree). **Inputs:** the four captures (roles from the banners: H or W by ` cores-fw=on`), and the four `board_compare.sh` outputs. **Per boot:** (i) the banner is a cores hash image (` smp-cores=on`, ` board-hash=on`; W also ` cores-fw=on`); (ii) the capture passes `check_cores_log_grammar.sh`; (iii) `board_compare.sh` printed `PASS over n fields` with n >= 3,000 and exit 0 and its `BF: k lines equal` line; (iv) no `FATAL` or `WARNING` line; (v) `start4.elf` and no `armstub*.bin` is Francesco's statement in the run sheet's form (the script prints the reminder and does not check it). **Per pair:** boots 1-2 (H): the `[BH]` lines are identical over the common prefix (byte for byte, in order). Boots 3-4 (W): the same against boots 1-2's (`[BH]` over the common prefix), **and `fqw` > 0 and `ww` > 0 on the last valid status line of each W boot** (`cores:` is cumulative); a W boot whose last valid status line has `fqw == 0` or `ww == 0` makes the pair **INVALID**, a verdict distinct from FAIL and from PASS (exit 4). **Reported, not judged:** `fqw` > 0 on an H boot (re-opens R-QUEUE-WAIT-READING: a finding); `pres_inline` is not read. **Output:** one line per boot, one per pair, and the verdict `SITTING (b): PASS | FAIL | INVALID | DAMAGED`; exit 0, 1, 4, 3. **Mutants** (each must change the verdict): a `[BH]` digit changed in boot 2; `fqw` = 0 in a W boot; a `FATAL` line in a boot; n = 2,999; a missing `BF:` line; the roles swapped. `--selftest` also runs the identity case (a synthetic all-pass set).

### 4.6 Run sheet (b) (Italian, `tests/target/run_sheet_b.md`, at Gate 3; the content)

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
- **Stops (not repeats):** a hang, a `FATAL`, a `WARNING`: report with the capture. **Repeats (once, only by his call):** a capture with a lost byte, a wrong diskette or image name. **A pair that never waited is INVALID**, reported as such.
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

`CORES = " cores: kind=(?:h|w|k) fqw=N ww=N mw=N fqt=N wwt=N mwt=N pend=N stkhw=N"` (`N = [0-9]+`)

**after** the ST/W1/W2 fields of R0535 (` smp=a/3 wk=...`) and **before** ` fifo_empty_drains=` (or the end of the line). `kind` agrees with the banner (`h`: hash, no ` cores-fw=on`; `w`: ` cores-fw=on`; `k`: ` cores-k=on`). `fqw`, `ww`, `mw`, `fqt`, `wwt`, `mwt` are non-decreasing across the capture's status lines. An OFF or default boot, and image C, has no ` cores:` field.

### 5.2 The `[CK]` lines (K only)

After each status line, exactly three lines in this order, the same `t` as the status line:

```
CKP = ^\[CK\] N P n=N lines=N cyc=N ticks=N tmed=N tp95=N tmax=N ev=N/N/N/N/N/N fq=N/N ww=N/N mw=N/N lag=N/N wk=N ee=N [0-9a-f]{16}$
CKS = ^\[CK\] N S  ... the same fields ...
CK1 = ^\[CK\] N 1 rp=N bt=N bc=(?:N|-) ev=(?:N/N/N/N/N/N|-/-/-/-/-/-) worst=N/N k1=(?:ok|void|pending) pm=0x[0-9A-F]{8} snap=(?:ok|torn) [0-9a-f]{16}$
```
The last field of each is the `<check>` (FNV-1a 64 of the text before it, as `[BH]`'s); the checker recomputes it. Field meanings (the window's counted intervals of that class): `n` intervals, `lines`, `cyc` PMCCNTR cycles, `ticks` CNTPCT ticks, `tmed tp95 tmax` the median, p95 (bin lower edges, 1,024-cycle bins) and exact worst interval `T`; `ev` core 0's six events (order: `INST_RETIRED`, `L1I_CACHE_REFILL`, `L1I_CACHE`, `BR_MIS_PRED`, `BR_PRED`, `L1D_CACHE_REFILL`); `fq`, `ww`, `mw` as `count/ticks` deltas; `lag` as `sum/max` of `pub - replayed_serial` at the reads; `wk` core 1's wake-counter delta; `ee` the empty-entry delta. Core 1 (`1`): `rp` replays in the window, `bt` busy ticks, `bc` busy cycles (`-` when `k1` is not `ok`), `ev` the six write-side events of A81 D5.3 (`-` likewise), `worst` the window's upper-bound ticks and the exact since-boot worst ticks, `k1` the probe (`pending` until the first replay), `pm` core 1's `PMCEID0`, `snap` whether the seqlock read succeeded (`torn`: the window's core-1 readings are void). A K capture's status lines each have `kind=k`; no H/W capture has a `[CK]` line.

### 5.3 The `FATAL` lines

```
FATAL cores-stall wait=(?:fq|merge|wrap|drain-reset|drain-sink|drain-switch|quiesce|lock) awaited=N replayed=N pub=N bus=N paula=N pending=N elapsed=N(?: lock=[012] holder=[12])?$
FATAL cores-class refused class=[PS] field=N$
```
` lock=... holder=...` is present **iff** `wait=lock`. `elapsed` is in 54 MHz ticks; the checker also prints it in cycles (x 27.91) and in ms. A `FATAL` ends the capture's expectations (the checker accepts a capture that ends at a `FATAL` and says so; the sitting rule treats it as a stop).

### 5.4 The checker

`tests/check_cores_log_grammar.sh <capture>` (exit 0 pass, 1 grammar failure, 2 usage): includes R0535's rules (G1-G5, ST, W1, W2 verbatim from `releases/R0535_Secondary_Release/tests/host/check_log_grammar.sh`, which is not edited), the `cores:` rules of 5.1, the `[CK]` rules of 5.2, `[BF]`'s grammar and order for H and W (`[BF] N` continuous from 0), the `FATAL` grammar, the banner/kind agreement, and the OFF-boot rule (no ` cores:`, `[CK]`, `[BF]` in a boot whose banner lacks ` smp-cores=on`). A token table (every literal the C prints for these lines, as R0536's `TOKENS`) is checked against the regular expressions so the C and the grammar cannot drift (`tests/check_cores_board_structure.sh` requires every string literal `board_cores.c` prints to be in it). A capture that ends early passes if every line it has is in the grammar and in order; the verdict says so. **Mutants:** a changed digit under a `<check>`; a missing `[CK] ... 1` line; `kind` disagreeing with the banner; a `cores:` field in an OFF boot; `lock=` with `wait=fq`; `fqw` decreasing.

### 5.5 The stage wiring (`guest.c`, `main.c`, `board_cores.c`; A81 D6-D12, D15.6 of A80)

`board_cores.h` (HAL; may include `aminds/am_machine.h` and `am_bus.h`): `board_cores_set_descriptor(void)` (main.c's fill, 3.2); `board_cores_clock(void)` returning the `am_cores_clock_t { now = CNTPCT_EL0 read, ctx NULL, delta 5,400,000, delta_lock 54,000 }`; `board_cores_status_field(const am_machine_t *m)` (the ` cores:` block, reading `m->bus.fqw` ... and `m->bus.cores->P.pub`, `m->denise.replayed_serial` here, **not in `guest_run_kickstart`**, so R18's table is not touched); `board_cores_fatal(const am_machine_t *m)` (the `FATAL` line from `m->bus.stall`); in K images `board_cores_k_field_end(...)` and `board_cores_k_status(...)` (6.4). Wiring in `guest_run_kickstart` (under `AM_CORES`):
1. after `am_machine_present_start` (and, in images other than H/W, the window call): `am_machine_cores_start(m, &clock)`; a failure is `[R0542 KS] [FAIL] am_machine_cores_start`, `am_machine_shutdown`, `return 4` (as the neighbouring failures);
2. in the step loop, on `st != AM_OK`: if `st == AM_ERROR_WORKER_STALLED` print `board_cores_fatal(m)`; then the existing failure path (`bh_flush()` in the hash images, `uart0_tx_flush()`, `return 2`); the stage **never calls `am_machine_shutdown` after the start** (the existing failure paths do not; a check pins it: "no `am_machine_shutdown` between `am_machine_cores_start` and the stage's returns", G0 F-J) - the two shutdown calls of the Kickstart stage (`present_start` failed; window failed) are before the start;
3. the drain behind the status read (ADR-0080 D3.5 (2), ratified: `m->denise.colour[0]` "is read behind a drain at the status print (the print is between steps, the worker idle after the drain)"): under `AM_CORES` the stage's `ks_put_hex(m->denise.colour[0], 4)` becomes `board_cores_color00(m, &v)`, which calls `am_bus_cores_quiesce(&m->bus)` (the `quiesce` wait: `replayed_serial >= pub`, a public bus function, `am_bus.h`) and then reads `m->denise.colour[0]`; a non-`AM_OK` status is a stall: the stage prints `board_cores_fatal(m)` and takes the failure path of item 2. The wait is inside a print, which a K image's taint excludes (A81 D10.6); with the option OFF the line is the base's. `check_component_observation.sh` R18 pins this read by path and site: **its row for `m->denise.colour[0]` is expected to be amended** (the read moves behind the accessor); Gate 3 runs R18 and amends exactly the rows it flags, with the annotation "R0542 / ADR-0081".
4. at the status print: `board_cores_status_field(m)` at the position of 5.1; in K images `board_cores_k_status(...)` prints the three `[CK]` lines after the status line's newline.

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
Includes `am_pmu_rpi4.h` and machine headers; names no PMU register (W9 rule 9). `k_ee_inc` writes the separate `ee` word (A81 D9.3). The empty first `begin` (the terminating call) is the instrument's cost, not counted anywhere.

### 6.2 The PMU pair (`am_pmu_rpi4.c`, under `AMINDS_CORES_K`; A81 D5)

```c
typedef struct am_pmu_worker_delta { uint64_t ticks, cycles; uint32_t ev[6]; } am_pmu_worker_delta_t;
__attribute__((noinline)) void am_pmu_rpi4_worker_begin(void);
__attribute__((noinline)) int  am_pmu_rpi4_worker_read(am_pmu_worker_delta_t *d);   /* 1: the bracket and the probe are valid */
```
`begin`: if this core's `g_pmu_worker_state` (a core-1 static) is `0 (fresh)`: program the PMU (the sequence of `am_pmu_rpi4_begin` with the six events `0x03 0x15 0x16 0x17 0x18 0x19` in counters 0-5), run the probe (stream a 64 KiB static array with loads, read the counters; the counters that must advance are `PMCCNTR_EL0`, counter 0 (`0x03`) and counter 2 (`0x16`)), set the state to `ok` or `void`; then, always: `isb; mrs` `CNTPCT_EL0`, `PMCCNTR_EL0`, counters 0-5 into statics; `isb`. `read`: the same reads, `d->x = now - start` (32-bit modular for the events); returns 0 if the state is `void` (then `cycles` and `ev` are zero). The pair is the only code that names a PMU register in the K range (rule 1). **Not prototyped** at Gate 1 (core 1's PMU has never been programmed: F-K); Gate 3 builds it and the K image's first sitting is its test.

### 6.3 The K cell and its snapshot (A81 D9)

`board_cores.c` (or `smp_den_k.c`) defines `k_cell_t` (128-aligned): `uint64_t seq; uint64_t replays, bticks, bcycles, ev[6], worst_ticks, worst_cycles; uint32_t probe, pmceid0; uint32_t hist[150];` (150 bins: 100 of 50 ticks below 5,000, 49 of 1,000 ticks from 5,000 to 54,000, one overflow bin at and above 54,000). `k_publish()` (core 1): `seq++` (odd, `release`), copy the private accumulators (relaxed stores), `seq++` (even, `release`). The separate word `ee` (and core 1's late-area `SMP_L_WAKES`) are plain 64-bit words read with relaxed loads. `k_snapshot(k_cell_t *out)` (core 0): `s1 = load_acquire(seq)`; if odd retry; copy; `fence acquire`; `s2 = load(seq)`; if `s1 != s2` retry; **at most 8 retries**, then return failure (`snap=torn`). The window's core-1 figures are the difference of two snapshots (counts and histogram), except `worst_*` since boot; core 0 keeps the previous snapshot (core 1 is never written by core 0).

### 6.4 The class switch and the field-end read (A81 D10)

`board_cores_k_field_end(m, watch_fields)` is called from the stage's `AM_LINE_WATCH_FIELD` branch **only in K images**, in this order (A81 D10.2): (a) `st = am_machine_cores_set_class(m, (CLASS_TABLE[watch_fields % 16] == 'P'))`, with `CLASS_TABLE = "SSPSSPSSPSSPPPPP"`; a non-`AM_OK` return is `FATAL cores-class refused class=<P|S> field=<watch_fields>`, `uart0_tx_flush()`, `return 2`; (b) `on_field(ctx)`; (c) the read `K_READ()`: `cy = am_pmu_rpi4_cycles_sync(); tk = cntpct(); am_pmu_rpi4_snapshot(&c0, ev); pend = pub - replayed_serial; wk = core-1 wake word; ee = ee word; fqw/ww/mw and their ticks`; attribute the differences from the previous read to the **class that ended** (`cur_class`), then set `cur_class` = the class set in (a); (d) the rebase. The machine starts in P (after `am_machine_cores_start`); the first interval is dropped (no previous read). **Accumulators per class per window** (reset at each status print, `board_cores_k_status`): `n`, `lines` (the lines the interval's steps closed: the watch's serial difference, R0536's way), `cyc`, `ticks`, the histogram of the interval's `cyc / lines` (1,024-cycle bins, 256 bins and one overflow bin; the exact worst kept), the six events, the three waits (count and ticks), the lag (sum, max), the wake delta, the `ee` delta. **A counted interval** is one with `taint == 0` (A81 D10.6): `taint = 32` after each status print (set in `board_cores_k_status`), decremented at each read, and the interval is counted only if it was 0 at its start. `n` is the number of counted intervals.

### 6.5 The status line and `[CK]` lines (5.1-5.2)

`board_cores_k_status()` runs after the status line's other fields: it prints ` cores: kind=k ...` (inside the line), then after the line's newline the three `[CK]` lines computed from the accumulators and the snapshot difference, each with its check; it sets `taint = 32` and resets the window. The `cores:` and `[CK]` bytes are direct prints (`uart0_puts`); they add to the print burst whose cost the taint excludes.

### 6.6 The worst-replay reading and Delta (A81 D12; Amends row 16 of A80)

The `worst=` field of `[CK] 1` is the window's upper bound (the upper edge of the highest non-empty bin of the histogram difference) and the exact since-boot worst, in ticks. **Rule (A80 D10.3, ratified):** an exact since-boot worst at or above 54,000 ticks (1 ms), or a window whose highest non-empty bin is the overflow bin, is a **defect**: Delta (5,400,000 ticks) is raised until the margin over the worst replay is at least 100 (that is, Delta >= 100 x the worst replay in ticks), the revision is recorded in the Release Document's Gate 4 section and annotated in ADR-0080 (R-K-WORST-REPLAY). It is a **reading with its own consequence**, **not a sitting pass criterion and not a milestone stop**: Delta is a constant of `board_cores_clock()`; a revision changes no `T` and needs no re-sitting. A `FATAL` on a legal program is R-Q3-RETURN (returns Q3 to Francesco). The rule script prints the worst, 1 ms, and the margin (Delta / worst) per boot.

### 6.7 `cores_sitting_rule.py c` (the verdict of sitting (c))

> **The rule exactly as ratified** (ADR-0080 D14, restated): *"Sitting (c): the tripwire image, Capricorn One to `t` = 205 s on two cold boots (plus State of the Art to 180 s on one); all eight windows `t` = 185-200 valid (`late == fields`, `throttled` = 0 on every status line, **at least 80 counted fields of each class**, **the PMCCNTR/CNTPCT ratio of the P class within 1e-3 of the S class's**) and each window's mean of class P's busy `T` at or below 96,450; any window above or invalid returns the milestone to him with the capture."* ("Counted fields" are the counted intervals of A81 D10.3.) The script below implements exactly this and adds nothing to it.

Python (`python3 -I -B`), with `--selftest`, planted-defect mutants and a second reader. **Inputs:** the K captures: *Capricorn One* two boots to `t` = 205 s, *State of the Art* one boot to 180 s. **Per boot:** the banner is a K image (` cores-k=on`); the capture passes `check_cores_log_grammar.sh`; no `FATAL` or `WARNING` (a stop). **The eight windows** `t` = 185, 190, 195, 200 of each *Capricorn One* boot: a window is the status line labelled `t` and its three `[CK]` lines. **Valid iff** (all four): `late == fields` (the existing `aw:` tokens `fields=` and `late=` of that status line); `throttled=0x00000000` on **every status line of the window** (the 5 s window ending at `t`: the status line itself; the state file words it: "the \"every status line\" is the ADR's gloss, A-Q1 (x)"); **at least 80 counted intervals of each class** (`n` of `CKP` and `CKS`); **the cross-check** `|rho_P / rho_S - 1| <= 1e-3`, `rho = cyc / ticks` of that class's `[CK]` line. **Per valid window:** `T_P = cyc_P / lines_P`; **PASS iff all eight windows are valid and each `T_P <= 96,450`**. Any window above 96,450 or invalid: the verdict is `SITTING (c): MILESTONE RETURNS TO FRANCESCO` (exit 1) with the numbers of all eight windows, and the session reports and proposes no rescue. **Recorded, not judged** (printed): per class and window the median, p95 and worst interval `T`; `T_S` against R0537's `S` = 125,938 (finding if the difference exceeds 7,934); `T_P' = T_P x 125,938 / T_S`; core 1's busy cycles and the six events per replay, core 0's `l1d` (event 5) per line; the lag, `fqw`/`ww`/`mw` ticks; `T_P - T_S`; the pooled p95 of `T` over the P intervals of windows 185-200 of a boot (flag if above 96,450 with the mean below); `ee` per window (finding if > 0 in S); core 1's probe; the worst replay and the Delta margin (6.6); the *State of the Art* boot's windows with the same readings. **Mutants:** a window with `late < fields`; `throttled` non-zero on a line; `n_P = 79`; `rho_P` 0.2 % off; `T_P` = 96,451; `T_P` = 96,450 (passes); a damaged `[CK]` check; a `FATAL`; a missing window. The identity case passes.

### 6.8 `tests/check_cores_board_structure.sh` (A81 D10.7, D16, G0 F-J)

Structural, on sources and the linked ELF: (1) no `wfe`/`wfi` reachable from the field loop of `guest_run_kickstart` outside `park_loop`, `hang`, `smp_halt`, `smp_core0_fatal` (the K image's counted intervals; observed satisfiable: G0 `p_wfe.out`), **mutant:** a `wfe` in a wait; (2) the wiring: the descriptor filled before `smp_rpi4_release_all`; `am_machine_present_window` (non-hash images) before `am_machine_cores_start`; no `am_machine_shutdown` between the start and the stage's returns; the K wrapper's allowed calls; (3) every string literal `board_cores.c` prints is in the grammar checker's token table (5.4); (4) the pair is `noinline`. Each with its mutant.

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

*Stops that end the session's work:* any of the eight windows invalid or above 96,450 (the milestone returns); a hang, `FATAL` or `WARNING` in any sitting (a `FATAL` on a legal program also returns Q3, R-Q3-RETURN, untouched); a sitting (b) FAIL (the hash lift is restored and nothing merges, A81 D15.2); a damaged or incomplete capture is repeated, never repaired. *Not stops* (findings): a worst replay at or above 1 ms (a Delta revision); a pooled p95 above the bar with the mean below; `fqw` > 0 on H; `T_S` outside 7,934 cycles of R0537's S; `ee` > 0 in S; a `void` core-1 probe or a torn snapshot. **The hand-off at each stop is the capture, the rule script's verdict and the Release Document's section with the numbers.**

---

## 7. Declared before any capture exists (A81 D14; ADR-0079 D5.2, D5.4, D11)

| item | value | where |
|---|---|---|
| minimum counted intervals per class per window | **80** (a window has about 218, 109 of each; one extra print leaves 93, two leave 77) | 6.7 |
| cross-check tolerance | **1e-3** on `rho = cyc / ticks`, `|rho_P / rho_S - 1|` | 6.7 |
| `T` of a window | `sum(cyc) / sum(lines)` of the class's counted intervals | 6.4 |
| the class table, index, boundary, unit | `SSPSSPSSPSSPPPPP`; `watch.fields mod 16` at the read; `set_class`, `on_field`, read, rebase; the interval; first interval uncounted | 6.4 |
| taint | a print voids the interval and the 31 after (`taint = 32`) | 6.4 |
| the bar and the window | `T_P <= 96,450` cycles, the window mean of class P, eight windows, all valid | 6.7 |
| bins | core 0 interval `T`: 1,024 cycles (256 + overflow); core 1 replay: 50 ticks to 5,000, 1,000 ticks to 54,000, overflow | 6.3-6.4 |
| the seqlock's retry limit | 8 | 6.3 |
| Delta rule | worst replay >= 54,000 ticks is a defect; Delta >= 100 x the worst | 6.6 |
| findings that are not stops | worst replay >= 1 ms; pooled p95 > 96,450 with mean below; `fqw > 0` on H; `T_S` outside 7,934 of 125,938; `ee > 0` in S; `void` probe; `torn` snapshot | 6.10 |
| sitting (b) | n >= 3,000 fields on each of boots 1-4; `[BH]` identical over the common prefix; every `[BF]` equal; no `FATAL`/`WARNING`; W pair: `fqw > 0` and `ww > 0` else INVALID | 4.5 |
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
5. `check_board_hash.sh`, R16, R18 green; `board_compare.sh --selftest` green; the planted wrong colour word fails; an R0522 capture unchanged.
6. `check_cores_log_grammar.sh`, `cores_sitting_rule.py b|c --selftest`, their second readers and mutants green; a synthetic H, W and K capture through each.
7. `check_cores_board_structure.sh` green with its mutants.
8. The images' sizes and sha256; the run sheets (b) and (c) in Italian.
9. R-Q3-RETURN untouched; the pass rules of A81 D14 verbatim.

---

## 9. What Gate 2 should attack, and what is unsettled

1. **The `[BF]` pairing rule** (4.4 step 2): "the valid `[BF]` lines that precede the last valid `[BH]`" and its soundness argument (A81 D8.5): is a `[BF]` printed before `[BH] n-1` always determined by the script? In particular, a `[BF]` of a wrapping step that also closed lines of the next field.
2. **The interval and the drain's charge** (A81 D10.3-D10.4): that the S -> P call lands in S and the P -> S drain in P, and that `T_S`'s upward bias cannot move the stop.
3. **The probe narrowing** (A81 D5.5, A-Q1 (xxii)): a `void` core-1 probe not invalidating a window.
4. **Whether `pthread_cancel` of the assembly worker is reliable** (2.3) and the fallback.
5. **The K cell's seqlock on a core that may also be preempted** (it is not: no interrupts, DAIF masked) and the cost of the publish; the unprototyped PMU pair (F-K).
6. **W9 rule 1's K clause relies on `noinline` surviving `-flto`** (it does for the attribute in GCC 15.2; PROTO did not build the pair).
7. **The status-read drain of 5.5 item 3**: the spec names the form ADR-0080 D3.5 ratified and leaves the exact line to Gate 3; Gate 2 should check the cost is charged to the right class.
8. **The hash image's pace** (4.6): the stop is a count of `[BH]` lines; the wall time is not known.
9. **The trailing delay of the forced-wait loop** (A81 D13.3, 3.5): the delay count is the number of step calls, not of replays.
