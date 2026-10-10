# R0536 - Gate 3 implementation notes (Barrier Instrument, specification revision 3)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`; Gate Model Policy rule 13: R0536 introduces new architecture, the first cross-core synchronisation primitive, and ADR-0075 assigns Gate 3 to Opus; run as the `gate-new-mechanism-implementation` subagent; no fallback observed). Gate 3, 2026-10-10. Authority: `docs/adr/0075-cross-core-barrier-instrument.md` (RATIFIED by Francesco 2026-10-10, "R0536: A-Q1 sì, A-Q2 a, A-Q3 sì") and `specs/barrier_instrument.md` revision 3 (`2ec3602f`). Base: **`3219d4fd`** (`tests/host/base_commit.txt`). Local commits only: nothing pushed, nothing tagged. **Nothing was done on the board**; Bare-Metal Target Validation is Francesco's (Gate 4). Logs: `logs/r0536_*` (git-ignored). Build directories (git-ignored, repository root): `build-r0536-id-plain`, `-id-ks`, `-id-k-smp`, `-id-k-smp-fault` (identity), `build-r0536-host-rel` (host `verify`, Release), **`build-r0536-k-bar-rpi4`** (the sitting's image).

Not applicable here (no 68000 instruction is touched): MASK/MATCH derivation, CCR formula, fallible-operation count, A7 aliasing, PC advancement. No file under `src/machine`, `include/aminds` or `reference` changed.

**One item stopped (Finding 1):** the spec's `guest.c` syntax pass (2.7) cannot run where `verify` runs, because under `AMINDS_KICKSTART` `guest.c` includes the ROM-generated `kickstart_image.h`. The pass was not added, and nothing was improvised in its place. Everything else was done as the specification says.

## Commits

| commit | what |
|---|---|
| `4e046f84` | the implementation and its tests (31 files, 4,860 insertions, 0 deletions); **K-BAR is built from it** (clean tree) |
| (this file's) | `docs/gate3_implementation_notes.md` only |

`git diff --stat 3219d4fd 4e046f84 -- src/machine include/aminds reference` is **empty**. `bash tests/check_reference_frozen.sh`: "reference/ equals commit 8aa205e5 plus 2 correction(s) (corrections/R0530_level_latch.patch corrections/R0531_last_sector.patch)". `untouched_set.sh` (base `3219d4fd`, 29 changed files): intersection **empty, PASS**. No model file changed, so the Perceptual Oracle was **not rerun** (spec 5.5), and no board-hash part was made (Q3 (a)).

## What changed, per file

The prototype patch `docs/prototype/gate1_scratch.patch` was checked before use. Its three new files equal the spec 2.2-2.4 listings **byte for byte**, extracted from the spec. Its added lines equal the spec 2.5/2.6 hunks' added lines as multisets (109 lines). It has no removed line, and it applies to `3219d4fd` (whose `src/` equals `51f6b665`'s) with `git apply`, with no fuzz. It was applied unchanged. **Gate 3 changed no line of the listings**: no comment, label, order, register, offset or value.

| file | change |
|---|---|
| `src/hal/rpi4/smp_bar.h` (new, 112 lines) | spec 2.2 verbatim |
| `src/hal/rpi4/smp_bar_worker.S` (new, 208 lines) | spec 2.3 verbatim; assembled `.text.smp_bar` **760 B** |
| `src/hal/rpi4/smp_bar.c` (new, 595 lines) | spec 2.4 verbatim; `-fno-lto` object: `.text` **24,856 B**, `.bss` **14,432 B**; undefined symbols exactly `am_pmu_rpi4_cycles_sync`, `smp_rpi4_usable_mask`, `uart0_puts`, `uart0_tx_flush` |
| `smp_entry.S`, `smp_rpi4.c`, `smp_rpi4.h`, `am_pmu_rpi4.c`, `am_pmu_rpi4.h`, `guest.c`, `main.c` | spec 2.5 hunks verbatim (4 + 15 + 3 + 12 + 6 + 11 + 23 lines), each under `#ifdef AMINDS_SMP_BARRIER` |
| `src/hal/rpi4/CMakeLists.txt` | spec 2.6 verbatim (+35 lines): the option (OFF), three refusals, ` smp-bar=on`, the sources, `-fno-lto` on `smp_bar.c` |
| `CMakeLists.txt` (root) | `add_test(smp_barrier_check ...)`, `add_test(smp_barrier_unit ...)`, and two echo + run pairs in `verify` after R0535's. The echo text has no parentheses or apostrophes |
| `tools/check_rpi4_driver_syntax.sh` | two `-fsyntax-only` passes: `main.c` with `-DAMINDS_KICKSTART=1 -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1`, and `smp_bar.c` with `-DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1`. The comment beside them says why `guest.c`'s pass is absent (Finding 1) |
| `tests/check_smp_barrier.sh` (new) | the structural check B1-B19 (below) |
| `releases/R0536_Barrier_Instrument/tests/host/` (new) | `test_smp_bar.c` (T1-T8, T12); `gen_golden.py` + `golden_t4..t8.txt`; `check_log_grammar.sh` (T9, the spec's regexes verbatim, R0535's G1-G5/ST/W1/W2 included, a token table); `live_bar.c` (T10); `live_pipelined.c` (T11); `run_unit_tests.sh`; `mutate_smp_bar.sh`; `offbuild_identity.sh` + `baseline_hashes.txt` + `base_commit.txt`; `untouched_set.sh`; `bar_sitting_rule.py` (Gate 4's P1-P6 and recorded tables) |

Not edited: `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt`, `smp_layout.h`, `substrate_probe.*`, `tests/check_smp_release.sh`, `tests/check_pmu_confinement.sh`, `tests/check_component_observation.sh`, `src/machine/`, `include/aminds/`, `reference/` (B12 checks each against the base).

**C9's `am_pmu_rpi4.h` header comment** (spec 8) was not reworded. The comment lies outside the gated region, so an edit there would break B11 (b) and the OFF identity. It stays with R-SMP-COMMENTS' owner, as the spec's own alternative says.

## Results

**J1, the OFF images are byte-identical** (`offbuild_identity.sh`; `logs/r0536_identity_record.log` was recorded on `3219d4fd` before the first source edit, with 0 modified paths under `src tools CMakeLists.txt`; `logs/r0536_identity_check.log` is the check on the edited tree). Image name `r0536-identity`, no waiver on either side. **All eight hashes equal; J1 OK.** No generated build file of the four OFF configurations names `smp_bar`.

| configuration | `kernel8.img` | `.elf` |
|---|---|---|
| plain | 609,028 B `e2f1a57c973f0b9c…` | 746,280 B `ebd3e5c177c958a0…` |
| Kickstart bench | 891,956 B `d60e3796ee7c23d3…` | 1,031,584 B `1a650861f8135ba5…` |
| K-SMP | 915,108 B `b4a0161c6b57ab2b…` | 1,056,072 B `c0452c2ea184cb1b…` |
| K-SMP-FAULT | 915,132 B `93fb45217e74d14f…` | 1,056,208 B `ca038384823b0f2d…` |

**Structural check** (`tests/check_smp_barrier.sh`):
- **on the real K-BAR build** (`SMP_BUILD_DIR=build-r0536-k-bar-rpi4 BAR_KSMP_BUILD_DIR=build-r0536-id-k-smp`, `logs/r0536_structural_k-bar.log`): **19 rules, 0 failed, no SKIP.** The four scratch configures of B13 all refused: without `AMINDS_SMP`, without the ROM, with the fault test, and with the board hash (R0535's refusal).
- **in `verify`** (no build directory; objects compiled by the check): 19/0, with one stated SKIP, B14's "none of the four in a K-SMP ELF".

The real objects match Gate 1's measurement exactly:

| fact | value |
|---|---|
| worker | 190 instructions, 5 stores (2 through `x26`, 3 through `x10`) |
| `x9` | named by exactly 8 instructions |
| `x8` | named by exactly 11 instructions (B19's new clause) |
| `g_bar_ctl` | `0x6a4900`, 384 B |
| `g_bar_ack` | `0x6a4a80`, 384 B |
| `g_bar_dat` | `0x6a5c80`, 384 B |
| `g_bar_ring` | `0x6a6e80`, 128 B |
| `bar_sev_publish` | one symbol, at `0x1116a0` |
| clones | `bar_a_variant` still has its two `.constprop` clones (why m1's `noclone` matters) |

**R0535's 30 rules, unedited** (`tests/check_smp_release.sh`): **30 checked, 0 failed, no SKIP** on the K-SMP build (`logs/r0536_r0535rules_k-smp.log`) and on the K-BAR build (`logs/r0536_r0535rules_k-bar.log`). As spec 0.11 says, on K-BAR they do not read `smp_idle`; B18 does, and passes (a)-(e) on the real `smp_entry.S.obj`.

**Unit and live tests** (`run_unit_tests.sh`, also in `verify`, `logs/r0536_verify.log`):

| test | result |
|---|---|
| seam test | **68 checks, 0 failed** (T1-T3, T12 and T4-T8's internal checks); 0.4 s, inside `timeout 20` |
| goldens | the committed goldens equal `gen_golden.py`'s output, and the C output equals them: **T4** 6 lines, **T5** 6, **T6** 23, **T7** 31, **T8** 3. T8's three strings are the spec's 5.3 goldens byte for byte. They matched on the first run of the independent Python model |
| T9 | K-BAR, K-SMP and OFF boots built from what the C printed pass; the five malformed captures all fail (lowercase hex in `isar0`, a `[BAR]` line after the first status line, a bar field before the W1s, a bar field in an OFF boot, a missing `dead=`) |
| T12, at-once runs | O8 monitor 0 violations in every run: T5 healthy 0 of 65,792 publishes; Part A to Part B 0 of 1,580,286; T7's six runs 0 each (39,936 publishes; 29,952 in the timeout run) |
| **T10** (this aarch64 host, 4 CPUs, 24 MHz counter) | 18 variant lines, 0 void, all `chk=0`/`chk=-` and `to=0`; window at field 64: `to=0/0`, `dead=0x0`, `ms/rd` 0/4,979 (class 1) and 0/14,931 (class 3), `rl` 206,587/19,910 |
| **T11** | learned 107 and 9 lines; (i) pipelined `x_d` = 0 in 0 of 199,939; (ii) 0 of 181,789; (iii) 0 of 194,239; (iv) U19 flagged 16 on the first try (30 in the `verify` run) |
| **T11 series** (10 more runs, committed sources) | (i) 0 of 1,999,417; (ii) 0 of 1,711,256; (iii) 0 of 1,896,172; **U19 flagged on the first try in 10 of 10 runs**, 6 to 64 per run, 185 of 1,441,057 sampled |

**Boot-image check** (`tools/check_rpi4_boot_image.sh`, with `RPI4_OBJDUMP`, `RPI4_READELF` and `RPI4_NM` from the Arm toolchain): **40 PASS, 0 FAIL** on each of K-BAR, K-OFF (`build-r0536-id-ks`) and K-SMP (`build-r0536-id-k-smp`) (`logs/r0536_bootcheck_*.log`).

**The existing checks, unedited, on the tree** (`logs/r0536_check_*.log`): every one exits 0 with no FAIL line:

| check | result |
|---|---|
| `check_pmu_confinement` | PASS, allow-list unchanged |
| `check_component_observation` | rc 0 |
| `check_substrate_probe` | 19 rules, 0 failed |
| `check_reference_frozen` | rc 0 (the line above) |
| 21 others | rc 0, no FAIL line: `check_kbd_reset`, `check_input_boundary`, `check_bus_discipline`, `check_board_hash`, `check_denise_process_structure`, `check_denise_structure`, `check_storage_confinement`, `check_uart_overrun`, `check_no_dynamic_allocation`, `check_input_integration`, `check_pointing_integration`, `check_fatfs_call_sites`, `check_hash_coverage`, `check_disk_sense_structure`, `check_blitter_structure`, `check_interlace_gating`, `check_display_window_spelling`, `check_disk_disclosure_spelling`, `check_drive_event_closure`, `check_fatfs_vendoring`, `check_vecmem_wraps` |

`tools/check_rpi4_driver_syntax.sh`, with the two new passes, passes.

**Host `verify`** (`cmake --build build-r0536-host-rel --target verify -j4`): a **Release** build from the committed clean tree `4e046f84`, `logs/r0536_verify.log`, 7 min 36 s. **rc 0, 31,307 `[PASS]`, 0 `[FAIL]`, 1 `[SKIP]`.** The SKIP is B14's K-SMP-ELF half, as above. R0535's figure was 31,272. R0534's and R0535's unit runners pass inside it. `ctest -R "smp_barrier|smp_release|substrate_probe"`: **6 of 6 passed** (`logs/r0536_ctest.log`).

**`bar_sitting_rule.py`** has been exercised only on synthetic captures: T10's live Part A lines plus hand-made status lines. It printed P1-P6 HOLDS on a good pair. It found P4 (ms 300 of 19,300) and P5 (7 of 12 windows valid) when those were broken, exit 1 each time. Its C_k arithmetic was checked by hand: 115,420 − (115,000 + 115,010)/2 − 400 = 15. It has never seen a board capture.

## K-BAR, the sitting's image

Built from the committed, clean tree **`4e046f84`** (`git status --short` empty) in `build-r0536-k-bar-rpi4`, which is git-ignored at the repository root and admitted by the board CMake's fail-closed placement rule. The command is spec 6.1's:
- toolchain `/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`
- `-DCMAKE_TOOLCHAIN_FILE=/home/francesco/projects/Aminds/tools/rpi4-baremetal.toolchain.cmake` (absolute)
- `-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`
- `-DAMINDS_IMAGE_NAME=r0536-k-bar` and `"-DAMINDS_DISK_IMAGE=State of the Art (Spaceballs).adf"`
- `-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON`

| item | value |
|---|---|
| `kernel8.img` | **941,220 bytes**, sha256 **`509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00`** |
| `aminds_rpi4_boot.elf` | 1,083,728 bytes, sha256 `ca9c257151c3a078493d9e6b726a86073d956862a661bc2485b8f80bf2222e53` |
| banner | `=== Aminds IMAGE: r0536-k-bar [layout=default kickstart=yes music=on stages=off smp=on smp-bar=on disk=State of the Art (Spaceballs).adf] ===` (it holds `kickstart=yes`, `smp=on`, `smp-bar=on` and the disk, as spec 6.1 requires) |
| size against K-SMP | 26,064 bytes more than K-SMP with the same disk name (Gate 1: 941,220 − 915,156) |
| checks | boot-image check 40/0; B1-B19 19/0 with no SKIP; R0535's 30/0 |

The same content built earlier in a scratch directory gave the same two hashes, so the directory does not enter the bytes. That scratch directory was removed.

## The mutants

`mutate_smp_bar.sh` ran on the committed tree, `logs/r0536_mutants.log`, 3 min 51 s. The unmutated copy passes first, structural rc 0 and host tests rc 0 with the live tests included. **79 mutants, 79 killed, 0 survived, 0 skipped**: 60 structural (M1-M59 and M60), 19 unit/live (U1-U19).

| mutant(s) | named | failed (actual) |
|---|---|---|
| M1 / M2 (a machine header) | B1 | B1, plus the object rules (the unit no longer compiles with `-I src/hal/rpi4` only) |
| M3-M7 (`bl`, `sev`, `msr daifclr`, `mrs pmccntr_el0`, `stxr`) | B2 | B2 (M6 also B8) |
| M8, M9, M10, M50 (stores through `x9`, `x14`, `x11`; `mov x10, x14`) | B3 | B3 (M8 also B19, M10 also B15) |
| M11-M14 | B4 | B4 (M11 also B2 and B19, M12 also B19) |
| M15, M16 | B5 | B5 |
| M17-M20, M51 | B6 | B6 |
| M21, M22 (outline atomics) | B7 | B7 |
| M23-M25 | B8 | B8 (M25 also B11) |
| M26-M29 | B9 | B9 |
| M30-M32 | B10 | B10 (M30 also B11, M31 also B17) |
| M33-M35 | B11 | B11 (M34 also B12) |
| M36, M37 | B12 | B12 |
| M38-M42 (M39 and M42 with the scratch configures run) | B13 | B13 (M41 also B11) |
| M43 (`aligned(64)`), M44 (`g_bar_ack[SMP_NSEC + 1]`) | B14 | B14 |
| M45-M47, M52, M53 | B15 | B15 |
| M48 | B16 | B16 |
| M49 | B17 | B17 |
| M54 (`bl`), M55 (`str x0, [x9]`) | B18 | B18 |
| M56-M59 | B19 | B19 |
| **M60** (R-BAR-X8COPY: `mov x20, x8` after the payload loads, `ldr x7, [x20, #BAR_P_TPUB]` in `bw_ack`) | B19 | **B19 only** (its `x8` clause) |
| U1, U9 | T1 | T1 (U1 also T5-T8) |
| U2 | T3 | T3, T5, T7 |
| U3, U4, U8, U10, U17 | T7 | T7 |
| U5 | T5, T7 | T5, T7, T12 |
| U6, U16 | T5 | T5 |
| U7 | T8, T9 | T7, T8, T9 |
| U15 | T4 | T4, T5-T7, T10, T11 (warm-up exit 4) |
| **U18** | T12 (`ack-after-3-polls` only) | T12 and T7's golden of the `after3` run |
| U11, U12 | T10 | T10 (U12 also T11) |
| U13 | T11 | T11: (ii) 142,740 and (iii) 6 inconsistent; also T4-T7 (its C half moves the payload offsets) |
| U14 | T11 | T11: `x_d` = 0 in 199,773 of 199,917; (ii) 175,180, (iii) 19; also T4-T7 |
| U19 | T11 | T11: (ii) 9 inconsistent, first try |

The runner's stated conventions:
- **Multi-site mutants.** M44 also changes `smp_bar.h`'s extern, so that it compiles and B14, not the compiler, decides it. U5 drops both the shadow's dead mask and Part A's dead test. U16 drops both MODE-switch `to++`.
- **U6** keeps `want` referenced, so `-Werror` does not decide it.
- **The structural runs** skip `B8run,B13fire` except for M39 and M42.
- **The seam mutants** skip the live tests, except U15.

**U18, as observed.** Under U18 the at-once runs show 0 violations, as the spec says. The `after3` run shows 39,930 of 39,936. **The `timeout5` run also shows 1**: its worker 1 stops acknowledging, which exposes a lagged wait just as a slow worker does. The spec's "killed only by the `ack-after-3-polls` run" is therefore narrower than what happens. The design is unaffected; this is recorded only.

## R-BAR-X8COPY: pinned

B19 gains one clause. `x8` (and `w8`) may be named only by these 11 instructions:
- the two `add`s of `bw_got`, `add x8, x9, #0x40` and `add x8, x8, x2, lsl #5`;
- the three payload loads, `ldr x24, [x8]`, `ldr x21, [x8, #8]` and `ldr x25, [x8, #16]`;
- the stream routine's three `ldp x8, x15, [x4, #48]` and three `eor x17, x17, x8`. Each `eor` must be preceded, among the `x8`-naming instructions, by an `ldp` that reloaded `x8`, so it folds stream data and never the buffer's address.

**Mutant M60** is the scratch probe ADR-0075 D8.2 discloses. B19 kills it, and only B19: the old `x9` pin passes it. The real K-BAR worker passes the clause.

**Counts after Gate 3:** 19 rules (B19 extended, no new rule); **60 structural mutants, 19 unit/live, 79 in all** (the spec's 59 and 78, plus M60), as the register allows: "pin it … with a mutant". The register row can close at Gate 5.

## Findings

1. **The `guest.c` syntax pass (spec 2.7) cannot run as specified. That one item was stopped.**
   - **Why.** Under `-DAMINDS_KICKSTART=1`, `guest.c` includes `kickstart_image.h` (`guest.c:747`). Configure generates that header from the ROM, with its 262,144 bytes, into a build directory only. `cc` stops with "kickstart_image.h: No such file or directory". Gate 1 never ran this pass ("Gate 3 confirms by running them").
   - **What was done.** The `main.c` and `smp_bar.c` passes were added and pass. `guest.c`'s two gated calls are compiled by every K-BAR build, including this Gate's.
   - **Proposed remedy, not applied, because it is a test-tooling decision beyond the text.** The syntax script would write a stand-in `kickstart_image.h` into a `mktemp -d` directory and add it with `-I`. The stand-in would define `KICKSTART_ROM_SIZE`, define `KICKSTART_ROM_SHA256` as `"syntax-check-only"`, and declare a zero `k_kickstart_rom[262144]`. It would hold no ROM byte, and the three-pass list would be complete.
   - **Whose decision.** Francesco's, or the orchestrator's.
2. **B10's wording, read literally, fails the spec's own `main.c` hunk.** "Each in its own `#ifdef AMINDS_SMP_BARRIER` block not nested in any other `#ifdef`" cannot hold for the status block: `ks_on_status`, and so the block, lives inside `main.c`'s `#ifdef AMINDS_KICKSTART` half, as R0535's own status call does. My first implementation took the words literally and FAILED on correct code (test-authoring bug (iii) below). The rule now requires each block's enclosing conditionals to be exactly those of the R0535 block it sits beside: none for the include and the ring, and `#ifdef AMINDS_KICKSTART` for the status field. That never allows an `AMINDS_SMP` or another barrier block around it. M30 is still killed.
3. **The observation on U18** above (the `timeout5` run flags it too).

**Test-authoring bugs found and fixed** (recorded, not silently corrected):
- (i) My first compile of `test_smp_bar.c` failed on `-Wformat-truncation` (a `snprintf` of the whole output buffer). It is now a bounded copy.
- (ii) T1 expected p99 = 5 for the samples {3, 5}. Both samples share bucket 0, so by the spec's definition (the lower edge held inside [min, max]) the answer is 3. The test was wrong, not the code.
- (iii) B10, as in Finding 2.
- (iv) The grammar checker's token self-check first failed on ` chk=-`, which is the `-` spelling of `chk=(?:N|-)`. The check now expands the templates' alternations.
- (v) The runner's first full run had 78 mutants: the spec's **M50** (`mov x10, x14`, B3) was missing from it. M50 was added and is killed by B3, and the final run has 79.
- (vi) The fake `isar0` (`0x0000000000011120`) had no hex letter, so T9's "lowercase hex in `isar0`" malformation would have changed nothing. It was changed to `0x0000000000A11120` before the goldens were committed, and `run_unit_tests.sh` now refuses any malformation that changes nothing.

## Deviations from the specification, stated plainly

1. **R-BAR-X8COPY pinned.** The counts are 60 structural and 79 in all, not 59 and 78 (above).
2. **The `guest.c` syntax pass is absent** (Finding 1).
3. **B10** is implemented as Finding 2 describes.
4. **B11 (d)'s "closed list"** is scanned over `src/`, `include/`, `reference/`, `tools/` and the root `CMakeLists.txt`. `tools/check_rpi4_driver_syntax.sh` is allowed, because spec 2.7 requires it to name the macro. Tests and documents are not scanned.
5. **B14** reads the K-BAR ELF when a build directory is given. Without one, it reads an object of `smp_bar.c` compiled here **with `-fdata-sections`**, so that each symbol's section alignment is its own. Without that, M43 could pass by luck and the runner could not decide B14's mutants. The "none of the four in a K-SMP ELF" half needs `BAR_KSMP_BUILD_DIR` and prints a stated SKIP without it; Gate 3 ran it.
6. **B16** also takes the literals passed to `bar_put_cls`, `bar_put_tri` and `bar_a_variant`. The spec named only `uart0_puts` and `bar_put_kv`, but M48's target ` bar: A=` reaches the UART through `bar_put_cls`.
7. **B15's "no numeric offset into a cell"** allows the data cell's four `ldp` at `[x11]`, `#16`, `#32` and `#48`, because the normative listing reads the eight words that way. Every control, acknowledgement, payload, ring and late-line offset must be a `BAR_*`/`SMP_*` macro.
8. **An object-compile failure is a FAIL of the rules that need the object**, never a SKIP. A SKIP is only printed when there is no toolchain at all.
9. **T10's bounds** are relaxed through the `bar_freq()` seam (× 100: 200 ms in Part A, 10 ms in the shadow at 24 MHz). The source is not edited; the printed `cntfrq` is the seam's value. T10 and T11 run under `timeout 120`, inside each harness's own 110 s watchdog. The spec's `timeout 20` applies to the seam test, and it runs under it.
10. **T9 builds its boots from what the C test printed**, not from the Python goldens. Otherwise U7 would be invisible to it, contrary to spec 5.3's table. Its K-BAR boot uses a synthetic, regex-conformant G1 line.
11. **The fake world's constants** live in both `gen_golden.py` and `test_smp_bar.c`, each with a comment.

## What Gate 4 still owes (not done here)

- **The Italian run sheet**, then the sitting of spec 6, which is Francesco's alone. One image, K-BAR, `build-r0536-k-bar-rpi4/kernel8.img` (941,220 B, `509263cd…`). The card's `/aminds/disks/` holds exactly `State of the Art (Spaceballs).adf`, with the firmware and `config.txt` unchanged. Two cold boots, hands off, each capture stopped at no more than 180 s from power-on, saved as `logs/r0536_B1.log` and `logs/r0536_B2.log`.
- **Before anything is committed**, `check_log_grammar.sh` on each original (P6). Then commit the captures with their provenance header, without repeating the banner's configuration in it. Then run `python3 -I -B releases/R0536_Barrier_Instrument/tests/host/bar_sitting_rule.py logs/r0536_B1.log logs/r0536_B2.log` for P1-P6, the recorded tables and Y1-Y6.
- **The register rows owed to the sitting:** R-BAR-ISAR (the `id` line read), R-BAR-LOSTWAKE (`to` and `dead`; `gate-deep-investigation` on Fable if either is non-zero), and **any `chk` ≠ 0 stops the sitting** (P3). R-BAR-X8COPY can be closed at Gate 5 as pinned (above).
- **Finding 1's decision**, which does not block the sitting: none of its options touches an image.
