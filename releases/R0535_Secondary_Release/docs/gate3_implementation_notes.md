# R0535 - Gate 3 implementation notes (Secondary Release, specification revision 2)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`; Gate Model Policy rule 13: R0535 introduces new architecture and CPU state, and ADR-0074's Gate 2 and the Release Document assign Gate 3 to Opus; run as the `gate-new-mechanism-implementation` subagent; no fallback observed). Gate 3, 2026-10-09. Authority: `docs/adr/0074-secondary-core-release.md` (RATIFIED by Francesco 2026-10-09, "atifico ADR-0074, A-Q3 a") and `specs/secondary_release.md` revision 2 (`c9b18b51`). Base: **`3977983b`** (`tests/host/base_commit.txt`). Local commits only: nothing pushed, nothing tagged. **Nothing was done on the board**; Bare-Metal Target Validation is Francesco's (Gate 4). Logs: `logs/r0535_*` (git-ignored). Build directories (git-ignored, repository root): `build-r0535-id-plain`, `build-r0535-id-ks` (identity), `build-r0535-host-rel` (host `verify`, Release), **`build-r0535-k-off-rpi4`, `build-r0535-k-smp-rpi4`, `build-r0535-k-smp-fault-rpi4`** (the sitting's three kernels).

**One finding stops one item** (Finding 1): `tests/check_pmu_confinement.sh` fails on three new files the specification itself names. A-Q1 covered `smp_entry.S` only, so the guard was changed exactly as A-Q1 says and nothing more; R24 and `verify` fail on it, and only on it. **Francesco's decision is needed** before A2/A5 can hold. The kernels are not affected.

## Commits

| commit | what |
|---|---|
| `8c86cdce` | the implementation and its tests (22 files, 4,076 insertions, 9 deletions); **the three kernels are built from it** (clean tree) |
| (this file's) | `docs/gate3_implementation_notes.md` only |

`git diff --stat 3977983b HEAD -- src/machine include/aminds reference` is **empty** (0 lines). `bash tests/check_reference_frozen.sh`: "reference/ equals commit 8aa205e5 plus 2 correction(s) (corrections/R0530_level_latch.patch corrections/R0531_last_sector.patch) (30 listed files)". `tests/host/untouched_set.sh` (spec 5.5 (b), base `3977983b`, 22 changed files): intersection **empty, PASS**. No model file changed, so the Perceptual Oracle and the barrier-hash comparison were **not rerun** (spec 5.5).

## What changed, per file

| file | change |
|---|---|
| `src/hal/rpi4/smp_layout.h` (new, 101 lines) | the spec 2.2 listing verbatim (plus a header comment) |
| `src/hal/rpi4/smp_rpi4.h` (new, 121 lines) | the spec 2.3 listing verbatim: the record and parameter types, every offset `_Static_assert`ed, the four public functions, the shared symbols |
| `src/hal/rpi4/smp_entry.S` (new, 379 lines) | the spec 2.4 listing: **no order, base register or value changed**; comments only added (all `/* */`), one listing comment reworded ("UART wait hook" -> "console's wait hook", "boot.S:106" -> "boot.S"). Assembled: `.text.smp` **1,068 B** (K-SMP), **1,136 B** (K-SMP-FAULT), `.text.smp_vec` **4,096 B** - exactly Gate 1's scratch measurement |
| `src/hal/rpi4/smp_rpi4.c` (new, 507 lines) | spec 2.5: the storage (`g_smp_rec` aligned 256, `g_smp_param` 64, `g_smp_stack` 64, `g_smp_c0_fatal_stack` 16, `g_smp_c0_faulted`); the seam block (target: the one-asm-block `smp_fetch`; host: civac/dsb/rd64); `smp_snapshot` (the 44 named fields, one explicit fetch each); `smp_release_core` (`noinline`, pre-check, t0, store, `dc cvac`, `dsb sy`, `sev`, bounded poll, `seen` on both exits, snapshot, read-back); the classification and the G1-G3 lines; `smp_rpi4_release_all` (refusals, canaries, parameter publication, one CNTFRQ read, the three releases); `smp_rpi4_status_field` (ST, latched W1/W2); `smp_core0_fatal` (G5, flush, halt); own H16/H8/D helpers; EC names of the spec 2.5 table |
| `src/hal/rpi4/main.c` | the five edits of spec 2.6 (16 lines, one replaced): the include, `smp_rpi4_core0_vectors()` before `mmu_enable()`, `smp_rpi4_release_all()` after marker 4, `smp_rpi4_status_field()` first in `ks_on_status` (each alone under `#ifdef AMINDS_SMP`), and R-PLAIN-WERROR's `__attribute__((unused))` on `vs_status` with its comment |
| `src/hal/rpi4/CMakeLists.txt` | +54 lines: `AMINDS_SMP`, `AMINDS_SMP_FAULT_TEST` (OFF), the fault-test-without-SMP and SMP-with-probe refusals beside them, the SMP-with-board-hash refusal in the board-hash block, ` smp=on` / ` smp-fault-test=on` above the freeze, `smp_rpi4.c smp_entry.S` with `-fno-lto` on `smp_rpi4.c` |
| `CMakeLists.txt` (root) | `add_test(smp_release_check ...)`, `add_test(smp_release_unit ...)`; two echo + run pairs in `verify` (echo text without parentheses or apostrophes: R0534's lesson) |
| `tests/check_pmu_confinement.sh` | A-Q1, three places: `ALLOWED` gains `src/hal/rpi4/smp_entry.S` (with a comment line naming Francesco's answer), the header (lines 2-6) and the PASS message name it. The FAIL message is unchanged (spec 2.8). **Nothing else** - see Finding 1 |
| `tools/check_rpi4_driver_syntax.sh` | three `-fsyntax-only` passes: `main.c -DAMINDS_SMP=1`; `main.c -DAMINDS_KICKSTART=1 -DAMINDS_SMP=1`; `smp_rpi4.c -DAMINDS_SMP=1` |
| `tools/check_rpi4_boot_image.sh` | comment and `[FAIL]` wording only (the premise restated, ADR D5.5); no pattern, no logic |
| `tests/check_smp_release.sh` (new) | the structural check, 29 rules (below) |
| `releases/R0535_Secondary_Release/tests/host/` (new) | `test_smp_rpi4.c` (T1-T18), `run_unit_tests.sh`, `gen_golden.py` + `golden_event_order.txt` (466 events) + `golden_fatal.txt`, `check_log_grammar.sh` (spec 3.1's regexes verbatim), `offbuild_identity.sh` + `baseline_hashes.txt` (recorded on `3977983b` before the first edit) + `base_commit.txt`, `mutate_smp.sh`, `untouched_set.sh` |

Not edited (spec 2.1): `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt`, `substrate_probe.*`, `src/machine/`, `include/aminds/`, `reference/`, `tests/check_substrate_probe.sh` and its baseline (R8 checks the first six byte-for-byte against the base).

## Results

**I1 - the OFF images are byte-identical** (`offbuild_identity.sh check`, `logs/r0535_identity_check.log`; baseline `logs/r0535_identity_record.log`, recorded on `3977983b` with 0 modified paths under `src tools`, image name `r0535-identity`):

| configuration | `kernel8.img` | `.elf` |
|---|---|---|
| plain | 609,028 B `8ab4300c...93fe9a33` | 746,280 B `0f15fb7c...5bce3bd5f8` |
| Kickstart bench (ROM required, present) | 891,956 B `8c5d4343...1270c10018` | 1,031,584 B `d694b5b0...04c629fe6d8b2cdec79de56b161ccd0e10d` |

All four equal the baseline. **The baseline's plain build used R0534's `-Wno-error=unused-function` waiver (the base cannot build plain without it); the check's plain build used NO waiver** - edit 5 makes the project's own flags build it, and the bytes are the same: R-PLAIN-WERROR is resolved, and edit 5 is shown code-generation-neutral for the two hashed configurations. Neither OFF configure's generated build files name `smp_rpi4` or `smp_entry`. For the other configurations OFF identity is argued, **[inferred]** (spec 2.6, m2).

**Structural check** (`tests/check_smp_release.sh`): **29 rules, 28 PASS, 1 FAIL (R24, Finding 1)** in every run:
- default form (objects compiled here with the project's flags; `logs/r0535_verify_after_guard.log`): R18's three scratch configures all refused (fault test without SMP; SMP with the probe; SMP with the board hash, ROM present), R24's guard run fails (Finding 1), R25's script passes.
- **on the real K-SMP build** (`SMP_BUILD_DIR=build-r0535-k-smp-rpi4`, `logs/r0535_structural_k-smp.log`) and **on the real K-SMP-FAULT build** (`logs/r0535_structural_k-smp-fault.log`): the object rules ran on the builds' own `smp_rpi4.c.obj`, `smp_entry.S.obj` and ELF, **no SKIP**: R2 one `sev`, `dsb sy` before it, `dc cvac` and `str` before that; R3 all 66 `dc civac` followed at once by `dsb sy` and an `ldr` from the same base; R6 `.text.smp_vec` aligned 2048, slot k's `mov w15, #k` at +0x80k in both tables, ELF tables at `0x112000` (EL2) and `0x112800` (EL1); R15 the K-SMP ELF has no `hvc` (the K-SMP-FAULT ELF has one, at `0x1117c8`); R19 `g_smp_stack` 49,152 B at `0x6926c0`, `g_smp_rec` 1,536 B at `0x690f00`, `g_smp_param` 64 B at `0x691640`.
- In the K-SMP ELF, `kernel_main` calls `smp_rpi4_core0_vectors` at `0x8bf28`, then the inlined `mmu_enable` writes `ttbr0_el1` (`0x8c08c`) and `sctlr_el1` (`0x8c0a0`), then calls `smp_rpi4_release_all` at `0x8c164`.

**Unit test** (`run_unit_tests.sh`, also inside the `verify` tail): **123 checks, 0 failed** (T1-T16, T18), the goldens equal `gen_golden.py`'s output, then **T17: 9 PASS** - `check_log_grammar.sh` passes on the T1, T3 and T11 captures (G1x3; G1,G2,G1; G2,G1,G1 with 3 latched W1s), fails on five deliberately malformed captures (lowercase hex, a missing core line, a status line without ST, SMP output in an OFF boot, a latched W1 dropped), passes on an OFF capture. Every run under `timeout 20`; a compiling variant of M12 (the timeout break disabled) is killed by that timeout in 20.3 s (checked once, scratch only).

**Mutants** (`mutate_smp.sh`, `logs/r0535_mutants.log`, 46 s; the unmutated copy passes first, structural rc 0 and unit rc 0): **53 mutants, 53 killed, 0 survived.**

| mutant | killed by (actual) | spec said |
|---|---|---|
| M1 no `dc cvac` | R2, T1, golden | R2, T1 |
| M2 no `dsb` before `sev` | R2, T1, golden | R2, T1 |
| M3 `dsb`/`sev` swapped | R2, T1, golden | R2, T1 |
| M4 no `sev` | R2, unit compile (`smp_sev` unused under `-Werror`) | R2, T1 |
| M5 no `dc civac` in the target `smp_fetch` | R3 | R3 |
| M5b no `smp_dc_civac` in the host `smp_fetch` | R3, unit compile (the fake unused) | R3, T1 |
| M6 `bl mmu_enable` | R4, R13, R8 (names `mmu_enable`) | R4, R13 |
| M7 `bl uart0_puts` | R4, R13 | R4, R13 |
| M8 `bl smp_rpi4_release_all` before the join | R4, R9 | R4 |
| M9 tables 128-aligned (see Finding 2) | R6 | R6 |
| M9b `SMP_SLOT` without `.balign 0x80` | R6 | R6 |
| M10 FPEN `#(1 << 20)` | R10 | R10 |
| M11 no `bic #(1 << 10)` | R10 | R10 |
| M12 no timeout break | R17, unit compile (`tmo` unused); the compiling variant dies on the 20 s timeout | R17, T3 |
| M13 release before `mmu_enable` | R7 | R7 |
| M13b no MMU/cache refusal | T5 | T5 |
| M14 `mov x24, #0x40` / `msr` | R11 | R11 |
| M15 `HCR_EL2` by `mrs`/`orr`/`msr` | R12 | R12 |
| M16 a `.bss` clear loop | R13, R9 | R13 |
| M17 `str x0, [x20, ...]` after the join | R9 | R9 |
| M18 a pre-join store via `x26` | R9 | R9 |
| M19 `dc cisw` | R5 | R5 |
| M20 `sev` in the idle loop | R14, R15 | R14, R15 |
| M21 `wfi` | R14 | R14 |
| M22 no `bic #4` before `cnthctl_el2` | R12 | R12 |
| M23 no `add #SMP_STACK_SIZE` | R19, R26 | R19 |
| M24 no canaries | T9, T1, T4, T10, T11, golden | T9 |
| M25 WARNING only on first sight | T11, T17 | T11 |
| M26 `hvc` out of its `#ifdef` | R15 | R15 |
| M27 no `mov sp, x5` | R6b | R6b |
| M28 no `dsb` before JOINED | R22 | R22 |
| M29 valid stored first | R21 | R21 |
| M30 no fault-test refusal | R18 (text and the scratch configure) | R18 |
| M31 `mmu.c` edited | R8 | R8 |
| M32 machine header in `smp_rpi4.c` | R1, unit compile | R1 |
| M33 `ALLOWED` back to two files | R24 | R24 |
| M33b the PASS message back to two files | R24 | R24 |
| M34 no `-fno-lto` | R18 | R18 |
| M35 no pre-check | T2, T1, golden | T2 |
| M36 a store into a record line | R16, T1, golden | R16 |
| M37 `SMP_E_MIDR` 0x20 | R20, unit compile | R20 |
| M38 no `add_test(smp_release_unit)` | R23 | R23 |
| M39 one syntax pass deleted | R25 | R25 |
| M40-M41 `SMP_SCTLR_EL1_INIT`, `SMP_SPSR_EL1H` changed | R26 | R26 |
| M42 `SMP_SCTLR_MCI` 0x1001 | R26, T4 | R26 |
| M43 stack 32 KiB / shift 15 | R26, R19 (object size) | R26 |
| M44 no `tbnz x7, #2` | R27 | R27 |
| M45 no `cbnz x6, smp_halt` | R28 | R28 |
| M46 `mrs fpcr` after `STEP_E 16` | R10 | R10 |
| M47 no probe refusal | R18 (text and the scratch configure) | R18 |
| M48 `smp_fetch` split into three asm statements | R3 | R3 |
| M49 no `noinline` | R2 | R2 |

The runner runs the structural check with `SMP_SKIP_RUN=R18fire,R24run,R25run` for speed (each skip printed by the check), except for M30 and M47 (R18's configures run). M33, M33b and M39 are killed by the text halves of R24 and R25. With R24's run skipped, the unmutated baseline is clean, so Finding 1 does not stand in the runner's way; it is reported by every full run of the check instead.

**Boot-image check** (`tools/check_rpi4_boot_image.sh` with `RPI4_OBJDUMP`, `RPI4_READELF`, `RPI4_NM` from the Arm toolchain): **40 PASS, 0 FAIL on each of K-OFF, K-SMP and K-SMP-FAULT** (`logs/r0535_bootcheck_k-off.log`, `..._k-smp.log`, `..._k-smp-fault.log`), the FP/SIMD scan included (`mrs fpcr` is not an FP data instruction).

**R0534's checks, unedited:** `tests/check_substrate_probe.sh` 19 rules, 0 failed; its unit runner "UNIT TESTS PASS (default + 8 skip builds + all-skipped)" (`boot.S` has no diff).

**Host `verify`** (`cmake --build build-r0535-host-rel --target verify -j4`, a **Release** build from the committed tree `8c86cdce`, `logs/r0535_verify.log`, 7 min 4 s): **rc 2, [PASS] 31,125, [FAIL] 3. It stopped at `tests/check_pmu_confinement.sh`**, the target's 481st line, whose three FAIL lines are Finding 1. A custom target stops at its first failing COMMAND, so the 50 recipe lines after the guard (R0534's two checks, R0535's two, and the rest of the target) did not run in it. **Diagnostic, not a substitute for `verify`:** those 50 lines, taken verbatim from CMake's own generated recipe (`build-r0535-host-rel/CMakeFiles/verify.dir/build.make`, lines 763-812), run one after another without stopping (`logs/r0535_verify_after_guard.log`): **[PASS] 144, [FAIL] 1, one non-zero command** - `check_smp_release.sh`, on R24 (Finding 1 again). So every FAIL line of the whole target traces to the one finding: 31,269 PASS lines in all, against R0534's 31,232. The cross `-fsyntax-only` passes (`check_rpi4_driver_syntax.sh`, now with R0535's three) are before the guard and pass.

**`ctest -R "smp_release|substrate_probe"`** (`logs/r0535_ctest.log`): 3 of 4 passed; `smp_release_check` fails on R24 (Finding 1). The full `ctest` was not rerun (nothing the machine computes changed).

## The sitting's three kernels

Built from the committed, clean tree **`8c86cdce`** (`git status --short` empty), each in its own git-ignored directory at the repository root (the board CMake's fail-closed placement rule admits them: `git check-ignore` reports `build-*/` ignored), with the spec 6.1 command: toolchain `/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`, `-DCMAKE_TOOLCHAIN_FILE=/home/francesco/projects/Aminds/tools/rpi4-baremetal.toolchain.cmake` (absolute), `-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, `-DAMINDS_IMAGE_NAME=r0535-<name>`, **`-DAMINDS_DISK_IMAGE=r0535-none.adf`** (a name not on the card: the empty drive's steady insert-disk screen).

| boot | directory | extra options | `kernel8.img` | sha256 | ELF bytes, sha256 | banner `[...]` |
|---|---|---|---|---|---|---|
| 1 **K-OFF** | `build-r0535-k-off-rpi4` | none | **891,948 B** | `71b3df4e1ae4051e8b4560e6f3012a01f07951defc1407c5d37294acc3f5658d` | 1,031,576, `bf7a483c2237d75d53f7607c86be6eb488ecfd729020d202ef7b57c4c76ab7bf` | `r0535-k-off [layout=default kickstart=yes music=on stages=off disk=r0535-none.adf]` |
| 2 **K-SMP** | `build-r0535-k-smp-rpi4` | `-DAMINDS_SMP=ON` | **915,116 B** | `0f61d3ddf675fd34b2f93f9f67d27998441113a5c37c56299407f361900b8cd9` | 1,056,080, `22179546c20c6782ec7dabe76ca8ce2ff4ff05a68801167d0656cf26d3db38d3` | `r0535-k-smp [layout=default kickstart=yes music=on stages=off smp=on disk=r0535-none.adf]` |
| 3 **K-SMP-FAULT** | `build-r0535-k-smp-fault-rpi4` | `-DAMINDS_SMP=ON -DAMINDS_SMP_FAULT_TEST=ON` | **915,140 B** | `f721b868f09030f3b5fd600f58767b8bb5a14dc3cc8681fa5397761d086f4dca` | 1,056,216, `cf7073e0cb2b8b33fcdc786f155e9068d6bbf8e4ba23ef7e0fabf23fc7993978` | `r0535-k-smp-fault [layout=default kickstart=yes music=on stages=off smp=on smp-fault-test=on disk=r0535-none.adf]` |

**K-OFF is the base's image** (spec 6.1): built at `3977983b` before any edit with the same name and options it was 891,948 B, `71b3df4e...`, ELF `bf7a483c...` (`logs/r0535_koff_base_hash.txt`); rebuilt from `8c86cdce`, byte-identical, in its first directory and again in `build-r0535-k-off-rpi4` (the directory does not enter the bytes). So boot 1 benchmarks a tree whose image equals the base's (A1's statement). Each image passes the boot-image check (40/0, above). The banners' `smp=on` sits before `disk=` (the disk append comes later in the CMake file, as R0534's banner had it).

## Findings

1. **`tests/check_pmu_confinement.sh` fails on three new files, and the specification makes it so (stops R24 and `verify`; Francesco's decision).** The guard's pattern is case-insensitive (`grep -acEi`) and strips comments but not string literals. It matches the specification's own normative identifiers `SMP_E_MDCR_EL2` (`smp_layout.h`, spec 2.2) and `e_mdcr_el2` (`smp_rpi4.h`, spec 2.3), and the G1 grammar token `" mdcr_el2="` (spec 3.1), a string literal `smp_rpi4.c` must print. Hits (file lines): `smp_layout.h:69` (1), `smp_rpi4.h:35, 87` (2), `smp_rpi4.c:174, 325` (2) - the guard's "1 + 2 + 2 reference(s)" in its three FAIL lines. Gate 1's measurement (spec G1-9: "measured on a scratch assembly of the listing in 2.4") swept `smp_entry.S` only. The specification therefore cannot satisfy both halves of R24 ("ALLOWED is exactly" the three files **and** "the guard passes on the tree"). **What I did:** applied A-Q1 exactly (the third file, the header, the PASS message), left the guard failing, and changed nothing else. **What I did not do, because each goes beyond A-Q1 and changes a ratified text or a guard:** (a) add `smp_layout.h`, `smp_rpi4.h`, `smp_rpi4.c` to `ALLOWED`; (b) narrow the guard's pattern to whole words (`\bmdcr_el2\b` would match `mrs`/`msr` operands and not `e_mdcr_el2`, `SMP_E_MDCR_EL2` or `" mdcr_el2="`) or to `mrs`/`msr` contexts, which changes R0460's guard design; (c) rename `SMP_E_MDCR_EL2`/`e_mdcr_el2`, which changes the normative listings and still leaves the grammar's token (only splitting the string literal would hide that, which is Alternative 13's kind of hack). The kernels are unaffected. Until a decision, A2 (R24) and A5 (`verify` rc 0) cannot hold; the diagnostic above shows nothing else fails.
2. **M9 as worded is an equivalent mutant.** "`.balign 128` instead of `2048`" on one line changes nothing: the EL2 table is exactly 16 x 0x80 = 0x800 bytes, so the EL1 table lands on a 2 KiB boundary anyway, and the section keeps 2 KiB alignment from the other line. Checked by assembling both single-line forms in a scratch directory: `.text.smp_vec` bytes identical to the unmutated object (sha256 prefix `41183f93b74cd7a6` in all three), symbol offsets `0x0`/`0x800`, section alignment 2048 in all three. `mutate_smp.sh` applies M9 to both lines (tables only 128-aligned), which R6 kills. The spec did not mark M9 as an equivalent, so this is recorded rather than decided.
3. **The listing's target `smp_halt_forever` lacks `noreturn`, and the image does not build without it.** GCC 15 reports "'noreturn' function does return" in `smp_core0_fatal` (declared `noreturn` in spec 2.3) under `-Werror`. Fixed with the smallest change: `static inline __attribute__((noreturn)) void smp_halt_forever(void)`, with a comment. No instruction changes in what is reachable.
4. **Test-authoring bugs found and fixed (recorded, not silently corrected):** (i) my `functions()` helper in `check_smp_release.sh` took `__attribute__` as the name of `static __attribute__((noinline)) void smp_release_core(...)` (R0534's helper has the same weakness; it never met an attribute), so R17 first FAILED on correct code - now the name is the identifier before the last parenthesised group; (ii) R2's "inside the loop" regex stopped at the `}` of `smp_rel_t o = { 0 };` - now brace-counted; (iii) R6's ELF half used `objdump -j .text.smp_vec`, which a linked ELF does not have (merged into `.text`) - now an address window; (iv) M31's anchor matched twice in `mmu.c` (runner exit 2, as designed) - lengthened; (v) a `-Wformat-truncation` error in the test's first compile; (vi) T11's first expectation said `wk=-/0/30` where the fake left core 2's 20 wakes - the test was wrong, not the code.
5. **Five mutants are killed by a unit-test compile error rather than the named case** (M4, M5b, M12, M32, M37: an unused function or variable, a missing header, a failed `_Static_assert`). Each is also killed by its named structural rule. For M12, whose named case is T3's timeout, a compiling variant was checked once and dies on the 20 s timeout.

## Deviations from the specification, stated plainly

1. **The CNTFRQ read is in `smp_rpi4_release_all`, once, and `smp_release_core` takes it as a parameter** (`smp_release_core(unsigned n, uint64_t freq, smp_rel_t *o)`, `tmo = freq / SMP_TIMEOUT_DIV`). Spec 2.5's pseudocode leaves the read's place open, and T1's event list (spec 5.3) has no `freq` read inside the per-core sequence; this placement keeps T1's per-core order exactly as listed. R17 checks the chain (`smp_rd_freq()` -> `smp_freq()` -> `freq` -> `tmo`).
2. **T1's golden has three events spec 5.3 does not list:** `FREQ` (once, after the parameter line's `dsb`), `ENTRY` (the `smp_entry_addr` seam, logged because "every seam call appends to an event log"), and per core, after the spin read-back, the canary fetch that classification needs (`stk=ok`, spec 2.5).
3. **Private state:** `g_smp` gains `uint64_t ttbr0` (the "private copy" of spec 2.5's `join=ok` rule); `smp_rel_t` carries the release's result, snapshot and timing; `g_smp.fault[].late` is set but not read (kept as the spec's struct has it).
4. **`smp_halt_forever` is `noreturn`** (Finding 3).
5. **Rule implementations, where the spec leaves the how:** the assembly is preprocessed twice (with an empty `smp_layout.h` beside a copy, so the rules read the offsets by name; and normally), and its gas macros (`STEP_E`, `SMP_SLOT`, `SMP_TABLE`) are expanded by the check itself (cpp does not); `STEP_E k` leaves a marker for R10. R6's "16 SMP_SLOT expansions per table" is read from the `SMP_TABLE` macro body and its expansion; its teeth are the object/ELF slot check. R7 also checks the status-field call (once, in `ks_on_status`) and the include, each under `#ifdef AMINDS_SMP`. R8's `git show` reads the base from `SMP_GIT` (the mutation runner's scratch copy has no `.git`). R18's board-hash configure needs the ROM (the hash block refuses a ROM-less image first); it configures in a temporary directory outside every work tree, which the ROM placement rule admits, and deletes it at once - the generated header exists there for about a second. `SMP_SKIP_RUN` lets the mutation runner skip the slow execution parts (R0534's `SP_SKIP_R7` pattern).
6. **M9** applied to both `.balign 2048` lines (Finding 2). **M13b** deletes the refusal and adds `(void)sctlr;` so the mutant compiles and T5, not `-Werror`, decides it.
7. **`check_log_grammar.sh`** treats a capture as a sequence of boots, one per banner (R0534's capture had two banners), and passes a capture that ends before marker 5 if what it has is in order (R0534's rule for a hang), saying so in the verdict.
8. **`untouched_set.sh`** also exempts `tests/check_pmu_confinement.sh` (the A-Q1 change, spec 5.5 (b) names it).
9. **The K-OFF image was built three times** (at the base, then twice from `8c86cdce`, the second time in `build-r0535-k-off-rpi4`, the directory name this Gate was asked for); the redundant `build-r0535-k-off` was removed. My scratch build directories `build-r0535-scratch-smp`/`-fault` (first compile checks) and scratch-pad files were removed.

## What Gate 4 still owes (not done here)

- **Francesco's decision on Finding 1** (a, b or c above, or another); then R24 and `verify` re-run to rc 0 (A2, A5). It does not block the sitting: the images do not change with any of the three options' source edits except (c), which would change `smp_rpi4.c`'s strings or names and so K-SMP's bytes.
- The Italian run sheet and the three-boot sitting of spec 6 (Francesco's alone): before it, he confirms the card's firmware is unchanged (`start4.elf` 2026-06-18, no `armstub*.bin`) and that `/aminds/disks/` holds no `r0535-none.adf`.
- Each capture through `tests/host/check_log_grammar.sh` on the original before it is committed (`tests/target/01-k-off.log`, `02-k-smp.log`, `03-k-smp-fault.log`, with a provenance header); the P1-P7 verdicts, the P2 table, the P6 comparison, the 6.7 arrival-time figures; the register rows of A7 at the freeze. At Gate 4, R2/R3/R6/R19 run again on the images' own build directories (`SMP_BUILD_DIR=...`), never SKIPped.

**Guard finding resolved, 2026-10-09: Francesco's decision "guardia: a".** At Gate 3 `tests/check_pmu_confinement.sh` failed on `smp_layout.h`, `smp_rpi4.h` and `smp_rpi4.c`. Its case-insensitive pattern matches `mdcr_el2` where these files use it only as a record field (`SMP_E_MDCR_EL2`, `e_mdcr_el2`) and as the `[SMP]` line's output token `" mdcr_el2="`. None of them accesses the register. Option (a) was applied:
- the three files are added to the guard's `ALLOWED`;
- new rule **R29** in `tests/check_smp_release.sh` forbids any `mrs`/`msr` naming a PMU register in those three files, using the guard's own `PAT`. The confinement therefore still holds, checked another way;
- new mutant **M50** (an `msr mdcr_el2` in `smp_rpi4.c`) is killed by R29.

Results:
- structural check: 30 rules, 0 failed, on the K-SMP objects;
- mutants: **54 of 54 killed**;
- host `verify` on `build-r0535-host-rel`: rc 0, **31,272 `[PASS]`, 0 `[FAIL]`** (`logs/r0535_guard_a_verify.log`).

No source under `src/` changed, so the three kernels stand as built.
