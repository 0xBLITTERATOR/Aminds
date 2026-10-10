# R0537 - Gate 3 implementation notes (Line Profile, specification revision 2)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Francesco's Q2 of 2026-10-10: Gates 1-5 of R0537 on Sonnet; no fallback observed). Gate 3, 2026-10-10. Authority: `docs/adr/0076-line-profile-and-e-lprof.md` (RATIFIED, "R0537: A-Q1 sì, A-Q2 no") and `specs/line_profile.md` revision 2. Base: **`343e639f`** (`tests/host/base_commit.txt`). Local commits only: nothing pushed, nothing tagged. Nothing was run on the board.

## Commits

| commit | what |
|---|---|
| `88848b33` | the implementation and its tests (25 files, 4,284 insertions, 11 deletions - the deletions are the amended assertions of the two ratified checks, below); **the three kernels are built from it** (clean tree) |
| (this file's) | `docs/gate3_implementation_notes.md` only |

`git diff --stat 343e639f 88848b33 -- src/machine include reference`: `include/aminds/am_line_profile.h` (51 lines, new) and `src/machine/am_bus.c` (+7, -0). Nothing else under those trees. `reference/` untouched; `tests/check_reference_frozen.sh` rc 0 ("reference/ equals commit 8aa205e5 plus 2 correction(s)").

## What changed, per file

The prototype patch `docs/prototype/gate1_scratch.patch` applied with `git apply` unchanged. Its three new files equal the spec's 2.2, 2.4 and 2.5 listings **byte for byte** (compared by script), and its added lines equal the multiset of the spec's 2.3, 2.6 and 2.7 hunks' added lines (77 lines). **Gate 3 changed no line of the listings.**

| file | change |
|---|---|
| `include/aminds/am_line_profile.h` (new, 51) | spec 2.2 |
| `src/machine/am_bus.c` | +7 lines, none removed (E-LPROF) |
| `src/hal/rpi4/smp_lprof.h` (new, 41), `smp_lprof.c` (new, 385) | spec 2.4, 2.5; `-fno-lto` object `.text` 9,381 B, `.bss` 8,136 B; undefined symbols exactly `am_pmu_rpi4_cycles_sync`, `memset`, `uart0_puts`, `uart0_tx_flush` |
| `src/hal/rpi4/smp_bar.c` (+28), `guest.c` (+15), `src/hal/rpi4/CMakeLists.txt` (+27) | spec 2.6, 2.7; all under `#ifdef AMINDS_LINE_PROFILE` / `if(AMINDS_LINE_PROFILE)`, none removed |
| `CMakeLists.txt` (root) | `add_test(line_profile_check ...)`, `add_test(line_profile_unit ...)`, two echo + run pairs in `verify` after R0536's (no parentheses or apostrophes in the echo text) |
| `tools/check_rpi4_driver_syntax.sh` | two passes: `smp_bar.c` and `smp_lprof.c` with the profile defines |
| `tests/check_line_profile.sh` (new) | LP1-LP13 |
| `tests/check_smp_barrier.sh` | **amended**, comments cite ADR-0076: B1 (`smp_lprof.h` only inside a lone `#ifdef AMINDS_LINE_PROFILE`), B7 (three more undefined symbols, only when the real build's `flags.make` defines the profile), B11 (the profile's gate is stripped as R0536's is; CMake additions inside `if(AMINDS_LINE_PROFILE)`, the option and the `R0537` status message accepted; the closed list of files naming `AMINDS_SMP_BARRIER` gains `smp_lprof.h` and `am_line_profile.h`, whose comments say the profile "needs AMINDS_SMP_BARRIER"), B12 (the two model files are the declared exceptions; `check_component_observation.sh` must equal the base except R16 (a)'s closed list, pinned by its removed and added lines) |
| `tests/check_component_observation.sh` | **amended**: R16 (a)'s closed list gains `src/hal/rpi4/smp_lprof.c:lp_on_line:on_line` and `:lp_on_frame:on_frame` |
| `releases/R0537_Line_Profile/tests/host/` (new) | `test_lprof.c` (LT1-LT8, LT10), `gen_golden.py` + `golden_lt6.txt`, `golden_lt7.txt`, `lt7_data.h`, `check_log_grammar.sh` (LT9), `live_det.c` (LT11), `run_unit_tests.sh`, `mutate_lprof.sh`, `offbuild_identity.sh` + `baseline_hashes.txt` + `base_commit.txt`, `untouched_set.sh` |

## Results

**J1, OFF identity** (`offbuild_identity.sh`; record on `343e639f` before any source edit, `logs/r0537_identity_record.log`; check on the edited tree, `logs/r0537_identity_check.log`): **J1 OK.** All ten image hashes equal (name `r0537-identity`): plain `e5954579d2006f1b` 609,028 B; Kickstart bench `e234e160b5a05276` 891,956; K-SMP `9662fce326429553` 915,108; K-SMP-FAULT `559f1dca274aea06` 915,132; K-BAR `b5b1c967fde6d1b7` 941,196 (and the `.elf`s). **K-BAR rebuilt with R0536's sitting recipe is `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00`**, 941,220 B, R0536's frozen image. `am_bus.c` compiled with the project's flags and `-fno-lto`: the object is byte-identical to the base's (`84be3d253700d576...`); the preprocessed token streams are equal **after collapsing whitespace** (see deviation 1). No generated build file of the six OFF configurations names `smp_lprof`.

**Structural check** (`tests/check_line_profile.sh`): on the real K-LP build (`LP_BUILD_DIR=build-r0537-k-lp-sota-rpi4`, `logs/r0537_lp_k-lp.log`): **13 rules, 0 failed, no SKIP**, the six scratch configures of LP4 all refused (R0537's own, and without `AMINDS_SMP`, without the ROM, with the fault test, with the board hash, with `AMINDS_ENGINE_PROFILE`). Inside `verify` (no build dir): 13 rules, 0 failed, one stated SKIP (LP13 needs the linked ELF).

**Unit and live tests** (`run_unit_tests.sh`, in `verify` and ctest; this aarch64 host): **83 checks, 0 failed** (LT1-LT8, LT10); LT1: 3,130 lines, 3,129 pairs, cadence np/n 4.498, nr/n 1.000, nh/n 1.437, **0 mismatching bins**; LT6 and LT7 equal their goldens (4 and 21 lines, produced by an independent Python formatter); the longest `[LP]` line is 1,363 characters (limit 2,100); LT9: the K-LP boot and the void K-LP boot built from what the C printed pass, R0536's own script rejects the K-LP boot on its status-tail rule (control), two truncated captures pass, six malformed ones fail; **LT11**: OFF `barriers=46800 fold=a14edff66dd515c2`, ON the same, the profile counted n = 46,800, ro = 1, pr = 46,799, bad = 0, the positive control `d5002fc09074f4fe` differs.

**Mutants** (`mutate_lprof.sh`, `logs/r0537_mutants.log`, 1 min 39 s): the unmutated copy passes first (structural on its own real K-LP build with LP4 fired and no SKIP; host tests with live). **61 mutants, 61 killed, 0 survived**; every one killed by the check or test the specification names (MS3, MS27, MS30 and MS38 are also caught by LP8 or the compiler, as stated in the runner):

| group | mutants | killed | by |
|---|---|---|---|
| LP1 | MS1-MS5 | 5 | LP1 |
| LP2 | MS6-MS10 | 5 | LP2 |
| LP3 | MS11-MS12 | 2 | LP3 |
| LP4 | MS13-MS17 | 5 | LP4 |
| LP5 | MS18-MS21 | 4 | LP5 |
| LP6 | MS22-MS24 | 3 | LP6 |
| LP7 | MS25-MS28 | 4 | LP7 |
| LP8 | MS29-MS32 | 4 | LP8 |
| LP9 | MS33-MS35 | 3 | LP9 |
| LP10 | MS36-MS39 | 4 | LP10 |
| LP11 | MS40-MS44 | 5 | LP11 |
| LP12 | MS45-MS46 | 2 | LP12 |
| LP13 | MS47, MS48 | 2 | LP13 (each builds the mutated tree as a K-LP image and runs the check on that build) |
| unit | LU1-LU12 | 12 | LT1 (LU1-4), LT2 (LU5, LU6), LT3 (LU7, LU8), LT4 (LU9, LU10), LT5 (LU11), LT8 (LU12) |
| live | LU13 | 1 | LT11 |

**R0535's 30 rules, unedited**, on the K-LP build: **30 checked, 0 failed, no SKIP**. **B1-B19 as amended** on the K-LP build (`BAR_KSMP_BUILD_DIR` a K-SMP build): **19 checked, 0 failed, no SKIP**. Before the amendments, B1, B7, B11 and B12 failed on the K-LP tree and nothing else (as Gate 1 predicted); R16 (a) failed on its own. The amended B-check also passes on an OFF K-BAR build. Every other `tests/check_*.sh` (23 files, including `check_pmu_confinement`, `check_substrate_probe`, `check_component_observation`, `check_reference_frozen`) exits 0 with no FAIL line (`logs/r0537_check_*.log`). `tools/check_rpi4_driver_syntax.sh` passes.

**Boot-image check** (`tools/check_rpi4_boot_image.sh`, Arm `objdump`/`readelf`/`nm`): **40 PASS, 0 FAIL** on each of the three kernels.

**Host `verify`**, Release, from the clean committed tree `88848b33` (`build-r0537-host-rel`, `logs/r0537_verify.log`): **rc 0, 31,336 `[PASS]`, 0 `[FAIL]`, 2 `[SKIP]`** (B14's K-SMP-ELF half and LP13's ELF half, both stated; neither has a build directory in `verify`). R0536's figure was 31,307. ctest `line_profile|smp_barrier|smp_release|substrate_probe`: 8 of 8 passed.

**The Oracle was not rerun.** No OFF image changes (J1) and the host build defines no `AM_LINE_PROFILE` (checked in the generated `flags.make` files: none), so `am_bus.c` compiles to the OFF form: with the host compiler (`cc -O3`), the base's and the tree's `am_bus.c` give byte-identical objects (`e3943cb09e5fd3a6...`), and LT11 shows the ON machine's barrier-hash stream equals the OFF one's.

**`untouched_set.sh`**: the intersection with `src/machine`, `src/hal/*.c`, `include/aminds`, `reference` and `tests/` is the five declared files and nothing else.

## The three kernels (built from the committed, clean tree `88848b33`)

Each in a git-ignored `build-r0537-k-lp-<title>-rpi4` at the repository root; the command is spec 6.1's with the absolute toolchain file, the Arm toolchain on `PATH` and the ROM read in place. The disk names are exactly the ADFs' names under `/home/francesco/Amiga_Floppy/` (not copied). Boot-image check 40/0 each. `.text` 633,592 bytes in all three; `g_lp` at `0x6a9f60` in all three; the disassembly with every numeric operand and symbol masked is equal across the three (`9b101fafa14bd71d`, 161,045 lines), so the bytes differ only in address operands (spec 0.9).

| kernel | `kernel8.img` | bytes | sha256 | `.elf` bytes | banner configuration |
|---|---|---|---|---|---|
| `build-r0537-k-lp-sota-rpi4` (`r0537-k-lp-sota`) | `.../kernel8.img` | 949,724 | `645c7fdda8c7b5c1000bb2f59e28c6213ecb4b519c0372ce74b091cf362292f8` | 1,093,056 | `layout=default kickstart=yes music=on stages=off smp=on smp-bar=on line-profile=on disk=State of the Art (Spaceballs).adf` |
| `build-r0537-k-lp-capricorn-rpi4` (`r0537-k-lp-capricorn`) | `.../kernel8.img` | 949,724 | `3ec14d2d4b8f62afad09da969a1548369f3cb4bbdc964bb0474a289d6d296529` | 1,093,056 | `... line-profile=on disk=Capricorn One (Cydonia).adf` |
| `build-r0537-k-lp-wb13-rpi4` (`r0537-k-lp-wb13`) | `.../kernel8.img` | 949,700 | `1224a43e519d4ff21aee7797ac9620c3ac94a46492acb736cd89d1cddddd458e` | 1,093,032 | `... line-profile=on disk=Wb13_1.adf` |

(The banner line is assembled by the image at boot from the image name and this configuration string; the strings are in the ELFs.)

## Deviations, stated plainly

1. **The preprocessed token-stream comparison collapses whitespace.** Spec 5.1 (b) says the `-E -P` streams are equal. They are equal as tokens; the raw `-E -P` outputs differ by four lines of indentation left where the four macros expand to nothing. `offbuild_identity.sh` hashes the stream with all whitespace collapsed. The object comparison, which is the strong proof, is byte-exact.
2. **`check_log_grammar.sh` writes `t=(?:N)s` for `LE` and `LM`** where the spec writes `t=Ns`: the placeholder `N` is substituted as a whole word, and `Ns` would not be. Same language.
3. **LP13 SKIPs inside `verify`** (no linked ELF there); it runs, with no SKIP, on the real K-LP build, as the B14 half does for R0536. MS48 changes `LP_NSPAN` as well as the two `SPAN_PAULA` constants (stated in the runner): kind 3 with `LP_NSPAN` 3 does not compile under `-Warray-bounds -Werror`.
4. **`lprof_sitting_rule.py` (the Gate 4 reading tables) is not written.** The task for Gate 3 listed the implementation, the checks, the tests and the kernels; the sitting rule and the Italian run sheet are Gate 4's (A7). Not done, not hidden.
5. B12 now also pins `tests/check_component_observation.sh` (it is a changed file the old B12 required equal to the base); the spec's 2.8 names the two model files only. The pin is the narrowest that lets R16 (a)'s amendment through.
6. Warnings in the board builds (`freestanding.c`, `am_sha256.c`, `-Wstringop-overflow`) are the base's, present before this release.
