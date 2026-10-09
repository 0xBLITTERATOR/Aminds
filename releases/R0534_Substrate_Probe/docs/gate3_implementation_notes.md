# R0534 - Gate 3 implementation notes (Substrate Probe, specification revision 2)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy default; no escalation, no fallback observed). Gate 3, 2026-10-09. Authority: `specs/substrate_probe.md` revision 2 (`51b94769`), Francesco's answers of 2026-10-08 (Q1 yes, Q2 yes with a note to ADR-0008, Q3 only if it happens, Q4 no for now). Base: `8bb73946`. Local commits only; nothing pushed, nothing tagged; nothing done on the board. Logs: `logs/r0534_*` (git-ignored). Build directories (git-ignored, repository root): `build-r0534-id-plain`, `build-r0534-id-ks` (identity), `build-r0534-host-rel` (host `verify`), **`build-r0534-probe-rpi4` (the sitting's image)**.

## Commits

| commit | what |
|---|---|
| `5fc74ce9` | the implementation and its tests (40 files, 5,135 insertions, no deletion): everything below except this file |
| (this file's) | `docs/gate3_implementation_notes.md` only |

`git diff --stat 8bb73946 HEAD -- src/machine include/aminds reference` is **empty** (0 lines). `bash tests/check_reference_frozen.sh`: "reference/ equals commit 8aa205e5 plus 2 correction(s) ... (30 listed files)". `tests/host/untouched_set.sh` (spec 6.5 (b), base `cc2dae65`): intersection empty, **PASS**.

## What changed, per file

| file | change |
|---|---|
| `src/hal/rpi4/substrate_probe.c` (new, ~600 lines with comments) | the probe, spec 2.3: six seams (`sp_rd_sysreg`, `sp_wr_csselr`, `sp_rd32`, `sp_rd64`; `SP_HOST_SEAM` swaps them for the test's fakes; on the target each is `static __attribute__((noinline, noclone))`, so the object holds one `mrs` per register), `sp_hex/sp_hexn/sp_dec` (one `uart0_putc` per character, no buffer), Class A groups with `step` markers and flushes (`id`, `el2`, `cache` with the CSSELR save/0/1/2/restore, `mem`: `spin`, `fw` raw and fifteen FNV-1a 64 `dig` lines), then B2 (`GICD`, `GICC`), B3 (`CPTR_EL2`, `CPACR_EL1`), B1 (`CBAR_EL1`, `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`), each behind its marker and flush and its `AM_SP_SKIP_*` token, `done`, flush, 20 ms on `CNTPCT_EL0`. No static variable, no table (the windows are computed), includes `<stdint.h>` and `"uart0.h"` only. |
| `src/hal/rpi4/substrate_probe.h` (new) | `void substrate_probe(uint64_t entry_el);` |
| `src/hal/rpi4/boot.S` | the spec 2.2 fragment, verbatim, under `#ifdef AMINDS_SUBSTRATE_PROBE` between `lsr x19, x19, #2` and `cmp x19, #2` (21 lines added, none changed). Preprocessed with the macro undefined it equals HEAD's byte for byte (R6). |
| `src/hal/rpi4/CMakeLists.txt` | `option(AMINDS_SUBSTRATE_PROBE ... OFF)` and `AMINDS_SUBSTRATE_PROBE_SKIP` beside `AMINDS_VSYNC_PROBE`; ON: `AMINDS_SUBSTRATE_PROBE=1`, each token validated against the eight names (else `FATAL_ERROR`) and defined `AM_SP_SKIP_<TOKEN>=1`; SKIP set while OFF: `FATAL_ERROR`; ON with `AMINDS_BOARD_HASH`: `FATAL_ERROR`; banner text ` substrate-probe=on` (and ` skip=a,b`) above the freeze; `target_sources(... substrate_probe.c)` and `set_source_files_properties(... COMPILE_OPTIONS "-fno-lto")`. 66 lines added. |
| `tools/check_rpi4_driver_syntax.sh` | two `-fsyntax-only` passes over `substrate_probe.c` (no skip token; all eight). |
| `CMakeLists.txt` (root) | `verify`: two echo+run pairs (the structural check and the unit runner); `add_test(substrate_probe_check ...)`, `add_test(substrate_probe_unit ...)`. 6 lines added. (The spec said "one line"; two tests are registered because the unit runner is a separate command.) |
| `tests/check_substrate_probe.sh` (new) | the structural check, rules R1, R2, R2b, R3, R3b, R3c, R4, R5, R5b, R6, R6b, R7, R8, R8b, R9a-d, R10 (19 lines of result). Bash wrapper around an embedded `python3 -I` program. |
| `releases/R0534_Substrate_Probe/tests/host/` (new) | `test_substrate_probe.c` (T1-T12), `run_unit_tests.sh` (nine builds), `gen_golden.py` (the goldens, written from the specification, not from the C) and the 22 `golden_*.txt` it writes, `fnv_check.py` (the independent digest), `check_log_grammar.sh`, `compare_stub_dump.py`, `offbuild_identity.sh` + `baseline_hashes.txt` (recorded on HEAD `8bb73946` before any edit) + `boot_S_baseline.pp`, `mutate_probe.sh`, `untouched_set.sh`. |

Not edited (as the spec says): `main.c`, `mmu.c`, `mmu.h`, `uart0.c`, `link.ld`, `config.txt`, `src/machine/`, `include/aminds/`, `reference/`, `tests/check_pmu_confinement.sh`.

## Results

**I1, the OFF images are byte-identical** (`offbuild_identity.sh check`, `logs/r0534_identity_check_final.log`; image name `r0534-identity`, fixed directories, baseline recorded before the first edit, `logs/r0534_identity_record.log`):

| configuration | `kernel8.img` | `.elf` |
|---|---|---|
| plain (see Finding 1) | 609,028 bytes `11b37629...b056e10` | 746,280 bytes `a311d207...06dee497` |
| Kickstart bench (ROM `Kickstart_v1.3_Rev_34.005_A500.rom` present, required) | 891,956 bytes `d5a293cf...e08b` | 1,031,584 bytes `538d5dfa...b80d` |

All four equal the baseline after the edits (full hashes in `baseline_hashes.txt`). R7 on both OFF builds' generated build files: no `substrate_probe`. The other configurations (layouts, music, stages, engine profile, board hash, vsync probe) are **not hashed**: R6 (preprocessed `boot.S` equals the baseline) and R7 cover them, as the spec says. **Which sitting benchmarked a tree whose source equals HEAD's is Gate 4's to state** (A1); not done here.

**Structural check** (`tests/check_substrate_probe.sh`, `logs/r0534_verify.log`): **19 rules checked, 0 failed** (R1, R2 with 20 asm templates, R2b 16 registers, R3, R3b 20 `volatile`, R3c, R4, R5 eight Class B reads, R5b four Class A groups, R10 nine `sp_rd32` and four `sp_rd64` calls, R6, R6b, R7, R8, R8b, R9a-d). On the **probe image's own object** (`build-r0534-probe-rpi4/CMakeFiles/aminds_rpi4_boot.dir/substrate_probe.c.obj`, `logs/r0534_check_on_probe_object.log`): R9a `.text` 4,852 bytes and no `.gnu.lto_*` section; R9b 1,213 instructions, none forbidden, the only `msr` writes `csselr_el1`; **R9c all 20 stores are `sp`-relative**; R9d `mrs` of the B1 encodings 4, of `cptr_el2`/`cpacr_el1` 2.

**Unit test** (`run_unit_tests.sh`, `logs/r0534_unit.log`): default build **273 checks, 0 failed** (T1, T2, T4-T12); T3 per skip token 3 checks each (eight builds) and all-eight 4 checks, 0 failed; `check_log_grammar.sh` passes on the unit test's output. The nine builds compile with `-Wall -Wextra -Werror` (see Finding 3).

**Mutants** (`mutate_probe.sh`, `logs/r0534_mutants.log`, 33 s; the unmutated copy passes first): **24 runs (M1-M22 with M3b and M21 as two variants), 24 killed, 0 survived.**

| mutant | killed by (actual) | spec said |
|---|---|---|
| M1 `msr hcr_el2` | R2, R3, R9b (and the host test dies on SIGILL: the host is aarch64) | R2, R3, R9b |
| M2 `sev` | R2, R3, R9b | R3, R9b |
| M3 volatile C store | R10, R3b, R3c, R9c (and the test crashes on the store) | R3b, R3c, R2 |
| M3b plain-pointer store | R10, R3c, R9c | R3c, R9c |
| M4 `SP_GICC_IAR` read | R10, R4, T1, T3, T4, T7 | R4, T7 |
| M5 flush deleted before CPUECTLR | R5, T1/T2, T3 | R5, T2 |
| M6 unconditional `bl` | R6, and the identity script (its OFF build no longer links) | R6, identity |
| M7 `AM_SP_SKIP_GICD` ignored | T3 | T3 |
| M8 `aminds/` include | R1, R9a (compile), the unit build | R1 |
| M9 window table to `0x220` | T6 (and T1, T3, T4, the grammar check) | T6 |
| M10 no 20 ms wait | T9 (and T1/T2, T3, T4) | T9 |
| M11 lowercase hex | T8, T1, T12, the grammar check | T8, T1 |
| M12 CSSELR not restored | T5 | T5 |
| M13 `mov sp, x0` deleted | R6b | R6b |
| M14 clear loop deleted | R6b | R6b |
| M15 `x19` clobbered | R6b | R6b |
| M16 `bl` twice | R6, R6b | R6, R6b |
| M17 fragment below the first `msr` | R6b | R6b |
| M18 B1 before B2 | T1/T2 (event order), T3, T4 | T2 |
| M19 HCR case reads `sctlr_el2` | **R2b only** (see Finding 5) | R2b, T1 |
| M20 raw `mem` lines | R10, T12, T6, T1, the grammar check | R10, T12, grammar |
| M21a digest bytes big-endian | T11 | T11 |
| M21b FNV-1 (multiply first) | T11 | T11 |
| M22 `-fno-lto` dropped | R8b, and on a real build of the mutant: R9a, R9b, R9d on its LTO object | R8b, R9a |

**Host `verify`** (`cmake --build build-r0534-host-rel --target verify -j4`, a **Release** build, `logs/r0534_verify.log`, 6 min 37 s, from the committed tree `5fc74ce9`): **rc 0, [PASS] 31,232, [FAIL] 0** (the previous Gate 3's count was 31,211; the difference is the 19 structural lines, the grammar line and the unit-runner line). Includes `check_pmu_confinement.sh` (pass, unedited) and the two new `-fsyntax-only` passes. `ctest -R substrate_probe`: **2 of 2 passed** (`logs/r0534_ctest.log`). The full `ctest` was **not** rerun (nothing the machine computes changed; see below).

**Cross side.** `tools/check_rpi4_boot_image.sh` (`RPI4_OBJDUMP`, `RPI4_READELF`, `RPI4_NM` from `/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`): **40 PASS, 0 FAIL on the OFF plain image, on the OFF Kickstart image, and on the probe image** (`logs/r0534_bootcheck_off_plain.log`, `..._off_ks.log`, `..._probe.log`; the probe image's one is also the cross `verify` target's, `logs/r0534_probe_bootcheck.log`).

**The comparison tool** (`compare_stub_dump.py`): needs the reader-fetched `armstub8.S`; I fetched the pinned copy into the scratchpad (outside the tree; sha256 `a8b323ec...c09a`, R0533's pin), ran `--selftest` (`logs/r0534_compare_selftest.log`): builds the three variants (256, 512, 512 bytes), asserts they differ in windows `000`, `0A0`, `140`, then feeds it synthetic boards for each build (verdicts `MATCH armstub8`, `MATCH armstub8-gic`, `MATCH armstub8-gic-highperi`) and a GIC board with one byte changed in window `140` (`NO MATCH`): **selftest PASS**. A copy with another sha256 is **refused** (rc 2, message names the pin). No stub byte is in the repository or in any log; the scratchpad copy is removed at the end.

**No machine-visible change** (spec 6.5): (a) I1 above; (b) `untouched_set.sh` empty; (c) `check_reference_frozen.sh` passes; (d) host `verify` rc 0. The Perceptual Oracle at epsilon 0 was **not run**: no model file changed, `git diff --stat 8bb73946 HEAD -- src/machine include/aminds` is empty (the spec's rule: not rerun where the milestone's "touches what the machine computes" is not engaged).

## The sitting's image

Built from the committed tree `5fc74ce9` (clean tree, `git status --short` empty), configured in a git-ignored directory at the repository root:

```
cmake -B build-r0534-probe-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE=/home/francesco/projects/Aminds/tools/rpi4-baremetal.toolchain.cmake \
      -DAMINDS_SUBSTRATE_PROBE=ON -DAMINDS_IMAGE_NAME=r0534-probe \
      -DCMAKE_C_FLAGS=-Wno-error=unused-function        # Finding 1: not optional at HEAD for a no-ROM build
cmake --build build-r0534-probe-rpi4 -j4
```

| | |
|---|---|
| image | `/home/francesco/projects/Aminds/build-r0534-probe-rpi4/kernel8.img`, **615,372 bytes**, sha256 `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` |
| ELF | `.../aminds_rpi4_boot.elf`, 753,040 bytes, sha256 `785d479f107cd32d9f74c88b409a7f271c5a93e71d8332056ff46b00b23ff3c6` |
| banner (in the image) | `=== Aminds IMAGE: r0534-probe [layout=default kickstart=no music=on stages=off substrate-probe=on disk=Wb13_1.adf] ===` |
| symbols | `substrate_probe` at `0x1088e0`, `_stack_top` `0x39c610`; `bl substrate_probe` at `0x80040`, between the `lsr x19` and the `cmp x19, #2` |
| checks | boot-image check 40/0; R9 on its object 4/4 (above) |

## Findings

1. **At HEAD (`8bb73946`) the plain configuration (no Kickstart ROM) does not build.** `main.c:1195` `vs_status` is "defined but not used" under `-Werror=unused-function`: its one call (`main.c:2010`) is inside the `AMINDS_KICKSTART` block, since R0510-B. Any no-ROM image, ON or OFF, fails to build as the repository stands; this is not caused by R0534 (reproduced on a clean checkout of `8bb73946` in a scratch worktree, since removed, and with `AMINDS_BRINGUP_STAGES=ON`). The spec asks for a plain probe image and a plain identity hash. **What I did, and it is a deviation that is yours to accept or reject:** configured the plain builds with `-DCMAKE_C_FLAGS=-Wno-error=unused-function` (a command-line cache flag; no source edit, no spec file touched) for **both** the plain identity baseline (HEAD) and the plain check (after), so the OFF identity of the plain path is still measured between two trees built the same way; and for the probe image. The image is therefore not one the project's own flags would build. Options for you: (a) accept the flag for this sitting; (b) a one-line fix in `main.c` (guard `vs_status` with `#ifdef AMINDS_KICKSTART`, or mark it unused) in a separate release - it does not change any Kickstart image (their hashes would stay), but `main.c` is outside this release's list; (c) build the probe image with the Kickstart ROM (the banner then reads `kickstart=yes`; this contradicts spec 7 precondition 2). I did not do (b) or (c). The Kickstart bench identity is fully per spec.
2. **Host `verify` in a Debug build fails at HEAD on a frozen test.** `test_denise_unit` (R0526) check "(2) a second peek returns the same row and writes nothing" fails deterministically with `CMAKE_BUILD_TYPE=Debug` (the root `CMakeLists.txt` default when none is given), passes with `Release`; reproduced on a clean `8bb73946` worktree (`logs/r0534_verify_debug_headfail.log`). The test `memcmp`s two stack structs whole, padding included. Frozen test, not mine, not edited. The `verify` run quoted above is a Release build (previous sessions' evidence is consistent with Release: 31,211 PASS). Worth a register row.
3. **`-fsyntax-only` does not report `-Wunused-function`.** Spec 6.4 says the two syntax passes keep `-Wunused` clean under every combination; they cannot (GCC's unused-function warning is emitted after the front end, which `-fsyntax-only` skips). My first draft had `sp_skipped` unused in the default build and the syntax passes were silent about it; the unit test's builds (`-O1 -Wall -Wextra -Werror`, nine of them) caught it, and so would the cross build. Fixed (`SP_MAYBE_UNUSED` on `sp_skipped` and the three marker printers). The coverage of "clean under every combination" is therefore the unit runner's nine compiles, not the syntax passes; the passes still catch freestanding-only defects as their header says.
4. Orphan process during `verify` attempt 2: I killed a `verify` run (a shell-quoting error in my own `echo` text in the root `CMakeLists.txt`: parentheses and an apostrophe in a custom-command string) and its child `tests/verify_repository.sh` kept building into `build_verify/` while the next run reset it, producing two spurious `[FAIL]` lines (`logs/r0534_verify_attempt2_orphan.log`). Nothing was left running (checked by `pgrep`); the quoted run is a fresh one from the committed tree. `logs/r0534_verify_attempt1_shellsyntax.log` is the first, stopped by the same quoting error.

## Deviations from the specification, stated plainly

1. The plain-configuration waiver flag (Finding 1).
2. **Banner order.** Spec 2.4 places the append "beside `engine-profile=yes` ... above the freeze"; `disk=` is appended later, so the banner reads `... stages=off substrate-probe=on disk=Wb13_1.adf]`, not with `substrate-probe=on` last as the example of 3.2 shows. The spec's rule was followed over its example. The string is a prediction in 3.2 and a fact here.
3. **R2's `mrs` list gains `csselr_el1`.** Spec 2.3 enumerates the `mrs` names without it, but the enum has `SP_CSSELR` and the cache step saves CSSELR (T5, M12), which needs a read. `R2b` pairs it with `SP_CSSELR`.
4. **R4:** "the six of 2.3" is implemented as the eight `SP_GIC*` macros (the two bases and the six offsets) with the 2.3 values; exactly two `0xFF8...` literals.
5. **EL1 entry and skip tokens.** Spec 2.3 does not say what happens when a skip token covers a register the EL1 path does not read anyway. Implemented: the "not read (entry EL=1)" lines win (`el2`, `cptr_el2`, `cpu`); the skip lines are printed only where a read would have been made. The unit test's EL=1 golden covers it without skip tokens only.
6. **Skip-line names** are the marker names (`GICD`, `GICC`, `CPTR_EL2`, `CPACR_EL1`, `CBAR_EL1`, `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`); the spec gives `<NAME>` without listing them.
7. **Accessors with a skip token.** A skip token also removes the register's `case` from `sp_rd_sysreg` (R9d counts one `mrs` per un-skipped register, which needs it).
8. **M21 is two mutants** (big-endian bytes; FNV-1), so 24 runs for the spec's "twenty-three".
9. **M1, M3 and M3b** also crash the host unit test (the host is aarch64: an `msr hcr_el2` is SIGILL at EL0, the store to `0xE0` is a SIGSEGV); they are killed by the structural rules regardless. **M19 is not killed by T1** as the spec lists (the host test replaces the accessors that M19 changes); R2b kills it. The spec's own R2b paragraph says the host test cannot run the real accessors.
10. **T3 "every other line unchanged"** is realised as one golden per skip token, written by `gen_golden.py` (which reasons from the specification), compared whole; plus an explicit "that register's read event is absent" check per token.
11. **The host unit test is compiled `-std=gnu17`** (it uses `strdup`); the probe itself is checked `-std=c17` in `check_rpi4_driver_syntax.sh` and `gnu17` in the project's CMake.
12. **Root `CMakeLists.txt`:** two `add_test` lines and two `verify` command pairs (Spec: "one line").
13. **R9 without an argument compiles the unit itself** with the project's flags and `-fno-lto` (without `-Werror`: warnings are the build's business, and with it a mutant that triggers `-Warray-bounds` would have been "killed" by a compile error instead of by R9c); with the object argument it reads that object. `verify` uses the first form; the probe image's object was checked with the second.

## Draft for the freeze: the one-paragraph annotation of ADR-0008 (Francesco's "Q2 sì con nota ad ADR-0008"; NOT applied; `docs/adr/0008-...` is untouched)

> **Diagnostic EL2 fragments under OFF-default build options are permitted (R0534, SMP Substrate; Francesco, 2026-10-08).** R0534 added the first C that runs at EL2 on the Pi 4: a read-only probe (`src/hal/rpi4/substrate_probe.c`) called from a conditional fragment of `boot.S` that sets its own stack pointer and clears `.bss` before the first EL2 write. This ADR's boundary admits it on three conditions, each checked by the release: it lives in `src/hal/rpi4/` and includes no machine header; it exists only when `AMINDS_SUBSTRATE_PROBE` is ON, the option is OFF by default and OFF the shipped images are byte-identical to the previous release's (by hash for the plain and the Kickstart bench configuration, by the preprocessed `boot.S` and the generated build files for the others); and it writes no system state beyond one cache selector (`CSSELR_EL1`, restored) and no memory beyond its own stack, the driver's ring variables and the `.bss` that `boot.S` clears again. The fragment is a diagnostic path, **not the project's EL2 path and not a precedent for shipped EL2 code**: the real EL2 path for every core is R0535's ADR, whose Gate 2 decides whether the fragment is deleted or stays OFF (register row R-PROBE-FRAGMENT).

Also for the freeze (C9, spec 8 A8): record "no new ADR" with Q2's answer in `SMP_SUBSTRATE_MILESTONE_STATE.md`; the register rows of `docs/gate0_research.md` section 11 update there.

## What Gate 4 still owes (not done here)

The Italian run sheet and the board sitting (Francesco's alone); `tests/target/01-probe.log` passing `check_log_grammar.sh` before it is committed; the comparison tool's verdict on the capture (counts and the verdict word); the stub-hypothesis outcome of 5.1; A1's statement of which sitting benchmarked a tree equal to HEAD's source; the register rows; decision on Finding 1 before the image goes onto the card.
