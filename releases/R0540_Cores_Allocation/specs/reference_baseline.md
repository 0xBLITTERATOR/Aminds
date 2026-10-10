# R0540 - the Reference baseline: specification (Gate 1, revision 3)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11, 13). Gate 0's recorded escalation decision is Gates 2-3 on Opus and Gates 0, 1, 4, 5 on Sonnet (Francesco's Q11, "Opus"): **this Gate 1 stays on Sonnet by that decision, revisions 2 and 3 included; Gate 2 attempt 3 is on Opus, limited to BL-1 and C-A to C-E plus a check for new defects.** No fallback was observed.

**Revision 2 (2026-10-11), after Gate 2 attempt 1 (FAIL; `docs/gate2_review_attempt1.md`, cited G2-1).** Revision 1 is the text this started from (`3daa9c63`). What changed here, each marked `[rev 2: ...]` in place: **C7** the reading rule is by `late == fields` (sections 4.4, 4.5); **C8** the reason for `40be259d` and the run sheet's `config.txt` statement (sections 2, 5.1 RB1, 6); **C9** the layout lottery is disclosed in the rule script's last line (4.4, 8); **N3** the `TMPDIR` dependence (3); **N4** the 185-200 mean is not a denominator of D5 (4.4); **N5** V2 split (4.3). **No other section changed.** The ADR's revision log (`docs/adr_0079.md`) maps every finding.

**Revision 3 (2026-10-11), after Gate 2 attempt 2 (FAIL on BL-1; `docs/gate2_review_attempt2.md`, cited G2-2).** What changed here, each marked `[rev 3: ...]` in place: **N-8** section 4.5 case 1 builds its windows with `late == fields` on both arms; **C-C** the consequence of the reading rule for Q7 (a) is stated (a title whose Reference is paced in every common window has no speedup figure: section 4.4's summary, section 4.5 case 2b); the Reference-over-new naming of the speedup is corrected to new over Reference (`ratio_F / ratio_R`) wherever it is named. **BL-1, C-A, C-B and C-D concern the ADR's text, not this specification.** No other section changed.

The decisions are ADR-0079's (`docs/adr_0079.md`, PROPOSED revision 2, cited **D n**), chiefly **D7** and **D11 (a)**; this document is the implementable form of what **R0540's Gate 3 builds**: a recipe, a rule script, their checks and a run sheet. **No `src/`, `include/`, `tools/` or `reference/` file changes.** Where this document and the ADR disagree, the ADR wins. Evidence: `docs/gate0_research.md` (**G0**), `docs/prototype/` (**PROTO**: a scratch run of the recipe's first half, non-normative, deleted after the run; it is how the claims below were checked, not what Gate 3 commits). Base: `main` at `3ad8061d`. Grades: **[read]**, **[observed]** (PROTO), **[inferred]**, **[proposal]**.

## 0. What the prototype changed in Gate 0's plan

| # | Gate 0 said | the prototype showed | consequence here |
|---|---|---|---|
| 1 | "apply the two patches strictly (`git apply --check`, then `git apply`)" (G0 6.3 step 2, after `reference/README.md`) | in an extract that lives under an enclosing repository's ignored directory, `git apply` prints "ok" for both patches and **changes nothing**; `diff -r` then differs (`proto_ref_run1_git_apply_noop.txt`) | **`patch -p1 --fuzz=0` (dry run, then apply) in an extract outside every repository**; the identity proof is inside the recipe (section 3, stages 3-4) |
| 2 | "the Reference HAL prints `ratio` only" | confirmed from the HAL's own source and the image's string table: `[R0449 KS] t=`, ` ratio=`, ` max_step_cck=`, ` aw: fields=`, ` late=`, ` throttled=0x`, ` temp_mC=`; **no `pmu:` and no `smp` token** (`proto_ref_result.txt`, `proto_ref_run1_git_apply_noop.txt` section 5) [observed on the image's strings, read from source] | **the rule script reads `ratio` for the Reference arm** (and `late`, `fields`, `throttled`, `temp_mC`, `max_step_cck`); `pmu:` is read for F only and recorded (section 4.4) |
| 3 | the recipe builds "the Kickstart bench configuration" | at `40be259d` the options exist (`AMINDS_VSYNC_PROBE`, `AMINDS_VSYNC_ALIGN` both OFF by default, `AMINDS_IMAGE_NAME`, `AMINDS_DISK_IMAGE`, `AMINDS_KICKSTART_ROM`); **`AMINDS_SMP` does not exist** (R0535 is later), so passing it would be an unused-variable warning that silently does nothing | the Reference arm passes no `-DAMINDS_SMP`; rule RB6 forbids it on either arm |
| 4 | "built in a scratch worktree" | the Kickstart ROM placement rule accepts a build directory outside every work tree or one `git check-ignore` reports ignored (`CMakeLists.txt` at `40be259d:301-362`) | the build directories are `build-r0540-*` in the repository root (ignored by `.gitignore`, as R0539's), the sources are extracted into a `mktemp` directory outside every repository |
| 5 | not measured | the image builds (874,380 bytes for *State of the Art*), **two builds in two fresh directories are byte-identical**, the Reference-era boot-image check reads **40 PASS, 0 FAIL** when `tests/execution/frozen` is in the extract | the archive list includes `tests/execution/frozen`; each image gets the check; the recipe prints each image's sha256 |

## 1. What the Reference image prints [read from `40be259d`'s source; image strings observed]

The banner: `=== Aminds IMAGE: <name> [<config>] ===` (`main.c:2619-2623`), `<config>` = `layout=default kickstart=yes music=on stages=off disk=<diskette>` (`CMakeLists.txt:203-254`): **no `smp=` token**. The status line every 5 s of Amiga time, in this order (`guest.c:941-1013`, `main.c:1894-2025`): `[R0449 KS] t=<N>s frame=<N> pc=$<8 hex> dmacon=$<4 hex> bplcon0=$<4 hex> color00=$<4 hex> ratio=<N> max_step_cck=<N> dsk_overflows=<N>[+] dsk_underruns=<N>[+] dsk=m<N>c<N>s<N>d<N>a<N>l$<4 hex> chng=<N> gen=<N>`, then the HAL's `on_status` block (` fifo_empty_drains=`, ` max_drain_gap_us=`, the R0510-B `vs:` text, ` aw: fields=<N> fill_min=<N|none> rs_step=<N..N|none> lead_min_us=<-N|N|none> late=<N>`, the keyboard, writeback and UART counters), ending ` throttled=0x<8 hex> temp_mC=<N>` (or ` health=query-failed`). `ratio` is the integer percent `(d_cck * hz * 100 + den/2) / den` for the window (`guest.c:938-939`): **100 = real time, a point is about 1.0-1.3 % of a line.** **The status line itself was not observed on a capture** (no Reference-era capture of this HAL exists in the tree: R0510-A's is not committed): **R-REF-LINE**. If the first Reference capture disagrees with this reading on every line, that is a finding about the HAL, not capture damage (section 4.3, V1).

## 2. What Gate 3 creates (all under `releases/R0540_Cores_Allocation/`, except the registration)

| file | what |
|---|---|
| `tests/target/build_reference_images.sh` | the recipe (section 3): `bash build_reference_images.sh <F-commit> [out-dir] [--identity-only]` |
| `tests/target/reference_hal_commit.txt` | one line: `40be259d` (the recipe's constant, with its reason in a comment line: **"the last commit whose machine tree equals the named Reference's, and whose status line carries the ` vs:` token"** [rev 2: C8]; rev 1's reason, "R0510-A's 50 Hz configuration", was `config.txt`, a file of the card that is identical at `40be259d` and at HEAD, and is withdrawn) |
| `tests/target/reference_identity.out` | the committed output of the identity stage (stages 1-4), `IDENTITY: PASS` |
| `tests/target/bench_images.txt` | size and sha256 of the six images and the F commit (written by the recipe, committed at Gate 4 with the captures) |
| `tests/host/reference_sitting_rule.py` | the rule script (section 4), with `--selftest` |
| `tests/host/check_reference_grammar.sh` | the status-line grammar checker (section 4.3), used by V1 |
| `tests/host/check_reference_recipe.sh` | the recipe's structural checks RB1-RB12 (section 5) |
| `tests/host/mutate_refbaseline.sh` | the mutation runner for RB1-RB12 and the rule script's mutants (section 5.2) |
| `NEXT_BENCH_SITTING.md` (root, Italian, as the file is) | the run sheet (section 6) |
| root `CMakeLists.txt` | **registration only**: `add_test` for `check_reference_recipe.sh` and the selftest, and their `verify` lines (as R0535-R0539 did; the identity run is not part of `verify`, as R0535-R0539's identity scripts are not) |

New tests go in this release's own `tests/` (CLAUDE.md, 2026-09-22).

## 3. The recipe (`build_reference_images.sh`)

Header comment: the release, ADR-0079 D7, the named commit and its reason, the finding of section 0 row 1, usage. `set -u`; every stage prints `[PASS]`/`[FAIL]` lines; any `[FAIL]` stops with exit 2.

**Stage 0 - preconditions.** The Kickstart ROM exists (`AMINDS_KICKSTART_ROM`, default `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, **read in place, never copied**); the toolchain is on `PATH` (`RPI4_TOOLCHAIN_BIN`, default `${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`); `aarch64-none-elf-gcc` and **`patch` are found** (fail closed: a missing `patch` is `[FAIL]`, never a fallback to `git apply`); the HAL commit (`reference_hal_commit.txt`) and `<F-commit>` are commits of this repository; `git diff --quiet "$NAMED" "$REF_HAL" -- src/machine include/aminds` where `NAMED` is read from `reference/README.md` as `check_reference_frozen.sh` reads it (the machine tree of the HAL commit equals the named commit's) [observed empty at Gate 0].

**Stage 1 - the Reference is itself intact.** `bash tests/check_reference_frozen.sh` passes (the manifest, the README's correction list, the patches' paths, the named commit plus every patch equals `reference/`).

**Stage 2 - the patches.** The list is `reference/corrections/*.patch` in name order (`R0530_level_latch.patch`, `R0531_last_sector.patch`); each file's sha256 equals its line in `reference/MANIFEST.sha256` (`f2baed22...`, `aa855b40...`); the count equals the README's correction list.

**Stage 3 - extract and apply.** `X=$(mktemp -d "${TMPDIR:-/tmp}/r0540_ref.XXXXXX")` (outside every repository, removed on exit; **this depends on `TMPDIR` lying outside every repository** [rev 2: N3]: with `patch` the dependence is harmless, and RB9 can check the form only, not `TMPDIR`'s value on the day); `git archive "$REF_HAL" -- src include third_party tools firmware tests/execution/frozen | tar -x -C "$X/ref"`; then for each patch in order, **`( cd "$X/ref" && patch -p1 --fuzz=0 --dry-run < "$P" ) && ( cd "$X/ref" && patch -p1 --fuzz=0 < "$P" )`**. There is no `git apply` anywhere in the recipe (R-REF-APPLY; rule RB2).

**Stage 4 - the identity proof.** `diff -r "$X/ref/src/machine" reference/src/machine` and `diff -r "$X/ref/include/aminds" reference/include/aminds` are both empty; the file counts agree (**11 and 17** [observed]); and every file of the extract's two trees hashes to its line in `reference/MANIFEST.sha256`. It prints one line: `IDENTITY: PASS named=<NAMED> hal=<REF_HAL> patches=<sha256 prefix>,<sha256 prefix> machine_files=11 include_files=17 manifest=ok`. The stage's output is committed as `tests/target/reference_identity.out`. **`--identity-only` stops here** (exit 0 or 1), without a ROM or a toolchain.

**Stage 5 - the six images.** In the sitting's order (`R sota`, `F sota`, `F capricorn`, `R capricorn`, `R wb13`, `F wb13`):

```sh
# arm R: -S "$X/ref/src/hal/rpi4", toolchain file "$X/ref/tools/rpi4-baremetal.toolchain.cmake" (absolute)
# arm F: the same, from "$X/f" = git archive <F-commit> -- src include third_party tools firmware tests/execution/frozen reference
rm -rf "${OUT}/build-r0540-${arm}-${key}"
cmake -B "${OUT}/build-r0540-${arm}-${key}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" \
      "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_IMAGE_NAME=r0540-bench-${arm}" "-DAMINDS_DISK_IMAGE=${disk}" \
      -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
cmake --build "${OUT}/build-r0540-${arm}-${key}" -j4
```

`OUT` defaults to the repository root (where `build-*/` is ignored and the ROM placement rule accepts it). **Image names** `r0540-bench-r` and `r0540-bench-f` (13 characters each). **Diskettes** (configure-time names): `State of the Art (Spaceballs).adf` (key `sota`), `Capricorn One (Cydonia).adf` (key `capricorn`), `Wb13_1.adf` (key `wb13`, the diskette R0537's *Workbench 1.3* image named). **HAL options:** exactly the four above (the same on both arms; no `-DAMINDS_SMP`: the Reference arm has no such option, the F arm takes R0539's default ON). `-j4` as R0539's recipe.

**Per-image checks** (each `[PASS]`/`[FAIL]`): R: the image holds `r0540-bench-r`, `disk=<diskette>`, **no** ` smp=` and **no** `pmu: ` (`strings -a`); the configure printed no `R0535 secondary release` line. F: the configure printed `R0535 secondary release: ON`; the image holds ` smp=on` and none of `smp-fault-test=on`, `smp-bar=on`, `line-profile=on`. Both: `tools/check_rpi4_boot_image.sh <elf> <kernel8.img>` of **the arm's own extracted tree** passes (the tool paths in `RPI4_OBJDUMP`, `RPI4_NM`, `RPI4_READELF`; **40 PASS, 0 FAIL on the prototype's R image** [observed]).

**Output.** For each image one row, size and sha256, to stdout and to `${OUT}/bench_images.txt` (with the F commit hash and the date), for the run sheet's table. The prototype's *State of the Art* R image: 874,380 bytes, sha256 `a77e9aac219fdc2c26f7cb58830fb326850e5a38909f2880d630e5064cee15e5` [observed]; it differs per title.

## 4. The sitting and the rule script

### 4.1 The six boots (cold, 5 s with the power off between, the capture open before power-on)

| boot | arm | title | kernel as `kernel8.img` | capture | stop at |
|---|---|---|---|---|---|
| 1 | **R** | *State of the Art* | `build-r0540-r-sota/kernel8.img` | `logs/r0540_1_r_sota.log` | `t=180s` |
| 2 | **F** | *State of the Art* | `build-r0540-f-sota/kernel8.img` | `logs/r0540_2_f_sota.log` | `t=180s` |
| 3 | **F** | *Capricorn One* | `build-r0540-f-capricorn/kernel8.img` | `logs/r0540_3_f_capricorn.log` | **`t=205s`** |
| 4 | **R** | *Capricorn One* | `build-r0540-r-capricorn/kernel8.img` | `logs/r0540_4_r_capricorn.log` | **`t=205s`** |
| 5 | **R** | *Workbench 1.3* | `build-r0540-r-wb13/kernel8.img` | `logs/r0540_5_r_wb13.log` | `t=200s` |
| 6 | **F** | *Workbench 1.3* | `build-r0540-f-wb13/kernel8.img` | `logs/r0540_6_f_wb13.log` | `t=200s` |

Order **R F F R R F** (D7.4): each title sees both arms; a drift linear in time cancels between neighbours (R0539's ABBA argument); within a title the order is not balanced. One boot per (arm, title): the machine is deterministic (R0537: two *State of the Art* boots agreed to 5 cycles a line). Stop on the `t=` label of the status line. About 20 minutes of captures, about 40 with changeovers [estimate from R0537's stop times]. A hang, `FATAL` or `WARNING`: stop and tell the session; **do not power-cycle and try again** (D11).

### 4.2 The rule script: `reference_sitting_rule.py`

`python3 -I reference_sitting_rule.py [--identity-proof tests/target/reference_identity.out] [--out file] <six captures>`; `--selftest` runs section 4.5. Roles are read **from each capture's banner**, never from file names: `BANNER = ^=== Aminds IMAGE: (\S+) \[([^\]]*)\]`; the name `r0540-bench-r` is arm R, `r0540-bench-f` arm F, anything else is invalid; the title is read from `disk=` (`State of the Art` -> `sota`, stop 180; `Capricorn One` -> `capricorn`, 205; `Wb13_1.adf` -> `wb13`, 200). **Exit codes:** 0 valid and printed; 1 **an invalid boot** (to repeat: capture damage or a non-deterministic cause); 3 **a stop with a finding** (never repeated); 2 usage. **It judges nothing**: its last line says so (D7.4).

### 4.3 Validity, before any number is read (R0539's V1-V6 in this release's terms)

| # | rule | outcome on failure |
|---|---|---|
| **V1** | each capture is complete to its stop time (the last status line's `t` >= the stop); the status `t` values run in steps of 5 with no gap from the first to the last; every status line **in `30 <= t <= stop`** passes `check_reference_grammar.sh`: the fields of section 1 present, each once, **in order**, each with its value pattern, and `throttled=0x` followed by 8 hex digits; a status line the grammar rejects is a lost byte | **capture damage -> invalid boot, repeated, never repaired.** If the grammar rejects **every** status line of a capture (or every line of one arm) it is **not** damage: a stop with a finding (R-REF-LINE: the HAL prints something the source reading did not say) |
| **V2** | each capture has **exactly one banner**; its role and title are read from it; the two arms of a title carry the **same `disk=`**; the R config has no `smp` token; the F config has ` smp=on` and no `smp-fault-test`, `smp-bar` or `line-profile` token | a wrong image or wrong diskette is an **invalid boot, repeated** |
| **V2b** [rev 2: N5; rev 1's V2 read as self-contradictory] | a **second banner** in a capture (a reboot) | a **stop with a finding**, never repeated |
| **V3** | each **F** capture has exactly one G6 line (`^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$`) and ` smp=3/3` on every status line; each **R** capture has no `[SMP]` line and no ` smp=` token | a missing `core0-fp=ok` or a missing or doubled G6 on F is a **stop with a finding** (R-C0-EL3FP's two silent signatures: an empty capture, a capture that ends at marker 3, as ADR-0078 D3.4) |
| **V4** | `throttled=0x00000000` in **every** status line of all six | **invalid boot, repeated** (a non-deterministic cause) |
| **V5** | `start4.elf` and no `armstub*.bin`, **stated by Francesco** (the script takes `--firmware-note "<his words>"` and prints it; it cannot check it) | a missing note is printed as `V5 NOT STATED`, and the verdict line says so |
| **V6** | `--identity-proof` names a file that contains the `IDENTITY: PASS` line, the named commit read from `reference/README.md`, the HAL commit of `reference_hal_commit.txt` and the two patches' sha256 prefixes of `reference/MANIFEST.sha256` | missing, FAIL or a different line: **stop with a finding** |
| a `WARNING` or `FATAL` anywhere in any capture, a capture that hangs before the first status line, or an R boot that does not reach its title | | **stop with a finding** (a Reference boot that does not reach the title for a reason other than a HAL difference goes to `gate-deep-investigation`, G0 section 13) |

### 4.4 What is computed (no judgement)

A **valid window** of a capture: `30 <= t <= stop`, `aw: fields` > 0, `throttled` = 0, every field of the grammar present. Windows of the two arms of a title are **aligned by `t`** (the same Amiga time is the same machine state), common windows only. Per capture the fields read are `t`, `ratio`, `max_step_cck`, `aw: fields=N ... late=N` (the `late=` that follows `aw: fields=`, **not** a ` late=` of the `vs:` block), `throttled`, `temp_mC`; for F also `pmu: inst=<I> cyc=<C> brmis=<B> brpred=<P> l1d=<L>` (or ` pmu=void`).

Per title, per common window `t`, the script prints a table: `ratio_R`, `ratio_F`, `late/fields` of each, `temp_mC` of each, `max_step_cck` of each, the **class of each arm's window**, and [rev 2: C7; ADR-0079 D7.5]:
- **the class of a window**: **exact** if `late == fields` (every field of the window missed its deadline, so the machine was behind real time throughout and `ratio` is its capacity, whatever its value: the governor's deadline is cumulative from `gov_prime`, `main.c:1229-1238`, so `late == fields` with `ratio` >= 100 is a catch-up window and an exact reading); **paced** otherwise (`ratio` is a **lower bound** on capacity);
- **both exact:** `T = 100 x 96,450 / ratio` per arm (cycles a line, nearest integer) and the speedup **`ratio_F / ratio_R`** (three decimals, equal to `T_R / T_F`);
- **R exact, F paced:** the speedup is printed marked **`F paced: floor`** (a lower bound);
- **R paced:** **`R paced: no speedup`**, no `T_R`: `ratio_R` understates the Reference, so `ratio_F / ratio_R` would be an **upper** bound, the unsafe direction for a milestone denominator;
- **both paced:** nothing;
- for F, recorded and not judged: `cpf = C/fields`, `ipf`, `bpf`, `lpf = L/fields` (**`l1d` is event 0x03, `L1D_CACHE_REFILL`**, `am_pmu_rpi4.h:42`: R-FLIP-L1D's missing fact).

Per title a summary: the number of common windows, of windows exact for R, exact for F, and of floor windows; the median, minimum and maximum of `ratio_R` and `ratio_F`; the median speedup over the windows where both arms are exact (**new over Reference**, `ratio_F / ratio_R`; **a title whose R windows are all paced prints `no speedup figure: R paced in every common window`** [rev 3: C-C]); the five lowest `ratio_R` windows; for *Capricorn One* the mean `ratio_R` and `ratio_F` over the windows `t` = 185-200 (the tripwire's phase; **the speedup denominator of D7**; [rev 2: N4] **D5's stop is absolute, class P's T <= 96,450, and uses no Reference denominator**). The last line [rev 2: C9]: `NOT JUDGED: no pass bar (ADR-0079 D7.4, Q6, Q7 (a)); these are the milestone's denominators; R and F are two images, one build per arm per title, so each ratio and speedup carries the 6.3 % layout lottery of R0460 and it is not cancelled here (ADR-0079 D7.5); R0538 R7's context line is replaced, not judged.` **The Reference arm reads `ratio` only** (section 0 row 2): there is no `pmu:` to read, so no cycles a field exist for R, and `T_R` is the integer-percent `ratio` converted.

### 4.5 `--selftest` and its mutants

Cases (synthetic captures built in the script, in the Reference grammar of section 1 and R0539's F grammar):

1. a clean set of six gives exit 0 and the table's numbers (R 90, F 80 -> speedup 0.889, `T_R` 107,167; the speedup sign and the `T` constant are pinned by it) **[rev 3: N-8: every window of this set is built with `late == fields` on both arms; otherwise, under the rule of case 2, the speedup is not printed and the case would contradict itself]**;
2. **[rev 2: C7]** classification by `late == fields`, never by `ratio`: R with `late == fields` and `ratio` 105 is **exact** and prints its `T_R` and the speedup; R with `late < fields` and `ratio` 90 is **paced** and prints `R paced: no speedup` (and no `T_R`); R exact with F paced prints `F paced: floor`; both paced prints nothing; a `late` of `fields - 1` is paced, of `fields` exact;
2b. **[rev 3: C-C]** a title whose R windows are **all paced** (`late < fields` in every common window): the table prints `R paced: no speedup` for each window, the summary prints `no speedup figure: R paced in every common window` and no median speedup, and no `T_R`; a mix (some R windows exact) gets a median over the exact ones only;
3. **alignment by `t`, not index**: arms with a missing window in the middle align by `t`; windows `t` < 30 and `t` > stop are excluded;
4. the `late=` of a `vs:` block earlier in an F line is not read (the `aw:` one is);
5. one window with `throttled` non-zero: V4, exit 1; a capture that ends before its stop: V1; a gap in `t`: V1; **one status line with a lost byte**: V1 capture damage, exit 1; **every** status line rejected: a stop with a finding, exit 3;
6. roles from the banner: two captures with swapped file names read correctly; an image name other than `-r`/`-f`: V2; two arms with different `disk=`: V2; a second banner: stop;
7. F without a G6 line, with two, with ` smp=2/3`, or without `core0-fp=ok`: V3, stop with a finding; R with `[SMP]` or ` smp=`: V3;
8. a `WARNING` or `FATAL`: stop; an empty capture: stop;
9. `--identity-proof` missing, with `IDENTITY: FAIL`, or with other hashes: V6, stop;
10. medians over an odd and an even number of windows; a `pmu=void` F window is handled and its `cpf` is absent, not zero.

Mutants, each killed by a case: classification by `ratio` >= 100 instead of `late == fields`; a paced R given a speedup (the unsafe direction); a title with R paced throughout given a median speedup; a paced F not marked floor; the speedup inverted; the `T` constant changed; alignment by index; warm-up 0 instead of 30; the throttled check removed; the G6 count check removed; the role taken from the file name; the `F paced` flag removed; the gap check removed; the `late=` regex unanchored to `aw:`; the stop-versus-repeat exit codes swapped; the `NOT JUDGED` line removed, or its layout-lottery sentence removed (a case pins the last line). **The committed output of the real captures is re-run by a second reader** (as ADR-0077's and ADR-0078's were).

## 5. The checks

### 5.1 `check_reference_recipe.sh`: rules RB1-RB12 (`python3 -I`, `[PASS]/[FAIL]` per rule; a part that cannot run prints `[SKIP]` and never passes silently; Gate 4 accepts no SKIP)

| rule | asserts |
|---|---|
| **RB1** | `reference_hal_commit.txt` names `40be259d`, a commit that is an ancestor of `HEAD`; `git diff --quiet <named> 40be259d -- src/machine include/aminds`; **its reason line says "last commit whose machine tree equals" and does not say "50 Hz"** [rev 2: C8] |
| **RB2** | the recipe contains **no `git apply`** and applies each patch with `patch -p1 --fuzz=0` after a `--dry-run` (R-REF-APPLY) |
| **RB3** | the patch list is read from `reference/corrections/` in name order; each sha256 is checked against `reference/MANIFEST.sha256` |
| **RB4** | stage 4 contains both `diff -r` calls, the file-count comparison and the manifest hash comparison, **and `--identity-only` on the real repository exits 0** printing `IDENTITY: PASS` with 11 and 17 files |
| **RB5** | the committed `tests/target/reference_identity.out` has the `IDENTITY: PASS` line and its patch prefixes equal `reference/MANIFEST.sha256`'s |
| **RB6** | both arms' configure lines carry `-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF`, `-DAMINDS_IMAGE_NAME=r0540-bench-<arm>` (equal length), `-DAMINDS_DISK_IMAGE`, an absolute `CMAKE_TOOLCHAIN_FILE`; **neither names `-DAMINDS_SMP`** |
| **RB7** | the ROM is passed only as `-DAMINDS_KICKSTART_ROM=` (no `cp`, `cat`, `dd` or redirection of it into any tree) |
| **RB8** | each build directory is `rm -rf`'d first and named `build-r0540-<arm>-<key>`; `git check-ignore -q build-r0540-r-sota/` succeeds |
| **RB9** | the sources of both arms are extracted by `git archive` into a `mktemp -d` outside the repository; the archive list holds `tests/execution/frozen` |
| **RB10** | the per-image checks of section 3 are present (R: no ` smp=`, no `pmu: `; F: ` smp=on`, no research token, `R0535 secondary release: ON`) and the boot-image check is called on each image |
| **RB11** | the six images are built in the sitting's order `R F F R R F` with the stops 180/180/205/205/200/200 and the three diskette names of section 3 |
| **RB12** | no ROM, ADF or firmware file is tracked (`git ls-files` has no `*.rom`, `*.adf`, `kickstart_image.h`, `kernel8.img`, `*.elf` under `releases/R0540_Cores_Allocation/`) |

### 5.2 Mutants (`mutate_refbaseline.sh`; each run in a scratch copy, **a mutant counts as killed only by the rule it targets**, as ADR-0078 D7.5 (3), and the runner's baseline (the unmutated copy) must pass first)

`git apply` substituted for `patch` (RB2); `--fuzz=0` dropped (RB2); the dry run dropped (RB2); the sha256 check against the manifest removed (RB3); the patch order reversed (RB3); one patch skipped (**RB4**: the identity run fails, which is the proof the identity stage can fail); the identity `diff -r` pointed at the unpatched extract (RB4); the file-count comparison removed (RB4); `-DAMINDS_SMP=ON` added to the R arm (RB6); image names of unequal length (RB6); the ROM copied into the build directory (RB7); `rm -rf` removed (RB8); the extract made inside the repository (RB9); the `smp=` check removed (RB10); the order changed to `R R F F F R` (RB11); a `.adf` committed (RB12). The rule script's mutants are section 4.5's.

### 5.3 The validation list of Gates 3-4 (host)

`tests/check_reference_frozen.sh`; `check_reference_recipe.sh` (RB1-RB12) and `mutate_refbaseline.sh`; `build_reference_images.sh --identity-only` (its output is `reference_identity.out`); `reference_sitting_rule.py --selftest`; `docs/sources/verify_quotes.sh` and `verify_quotes_gate1.sh`; `tools/check_rpi4_boot_image.sh` on all six images (inside the recipe); `verify` (Release) unchanged except the two registrations; `git diff --quiet 3ad8061d -- src include tools third_party firmware reference` (no change outside the registration and the tests).

## 6. What the run sheet must say (`NEXT_BENCH_SITTING.md`, Italian, in the file's form)

1. **What and why in two lines**: the Reference's baseline on the board (D7), six boots, nothing is judged, the numbers become the denominators of the milestone's speedup; **about 40 minutes**.
2. **The images are ready** [rev 2: C8: **`config.txt` on the card stays unchanged across the six boots**; it is the card's file, the same for both arms, and the run sheet says so]: built by the session with the recipe (`build_reference_images.sh <F-commit>`), the F commit hash, six build directories, and the table: boot, arm (**R** = the Reference: `40be259d` (the last commit whose machine tree equals the named Reference's) plus the two corrections, proved equal to `reference/`; **F** = the shipped image), kernel path, bytes, sha256 prefix, diskette, capture name, stop (`t=180s`, `t=205s`, `t=200s`).
3. **Wiring and power** as R0539's sheet (RX of the adapter on GPIO14, pin 8; common grounds; Pi power supply; HDMI; the Pico, keyboard, mouse and joystick **not used**; **nothing touched during a boot**).
4. **The card**: for each boot only that title's diskette in `/aminds/disks/`, exactly named (`State of the Art (Spaceballs).adf`, `Capricorn One (Cydonia).adf`, `Wb13_1.adf`), the others in `parcheggio`; the firmware as in the last sittings: **no `armstub*.bin`, `start4.elf` of 2026-06-18; if updated, say so first** (V5; he is asked to confirm it again in his reply).
5. **The clock to watch**: the `t=...s` of the console, not the house clock; it runs slower than real time.
6. **The capture**: `stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee logs/<name>.log`, opened before power-on and closed after power-off, **with the table's name each time**.
7. **For each boot**: copy the right kernel as `kernel8.img` and the right diskette; **cold start** (unplug, wait 5 s, plug in, capture already open); stop at the table's `t`; power off.
8. **If something is wrong**: a `WARNING`, a `FATAL`, a silent hang, or a Reference boot that does not reach the title: **stop and tell the session; do not repeat the boot** (the machine is deterministic and a repeat would hide the evidence). A damaged capture (a lost byte) is repeated by the session's call, not repaired.
9. **What to send back**: that the test is done and the logs are in `logs/`; any change to the card or firmware; optionally, whether the picture or audio of an R boot looked different from its F neighbour (not asked for, not judged).
10. **What the session does next**: runs `reference_sitting_rule.py` on the six captures, a second reader repeats it, and the table is reported with "nothing is judged"; R-GNG-REFSTALE closes at Gate 4.

## 7. Acceptance criteria (Gate 4 closes them)

| # | criterion | evidence |
|---|---|---|
| A1 | the Reference tree equals `reference/` by `diff -r`, files and manifest hashes | `reference_identity.out`, RB4, RB5 |
| A2 | the recipe's rules and mutants hold; a skipped patch fails the identity | RB1-RB12, `mutate_refbaseline.sh` |
| A3 | the six images build with the stated options; each passes its per-image checks and the boot-image check | the recipe's output, `bench_images.txt` |
| A4 | the rule script's selftest passes and its mutants are killed | `reference_sitting_rule.py --selftest` |
| A5 | **the sitting (Francesco)**: V1-V6 hold for all six captures | `reference_sitting_rule.py` on `tests/target/`; `docs/gate4_board_sitting.md` |
| A6 | the per-window tables are committed; the second reader's run is identical; **nothing is judged** | `tests/target/sitting_rule.out` |
| A7 | R-GNG-REFSTALE closes; R-REF-LINE is observed (capture 1's status line against section 1) | `docs/gate4_board_sitting.md` |
| A8 | `verify` and `check_reference_frozen.sh` pass; no `src/`, `include/`, `tools/`, `reference/` change | section 5.3 |

## 8. What this specification does not verify (stated)

- **No board run.** The six images were not booted; **the first Reference boot of *Workbench 1.3* reaching the desktop is observed at Gate 4** (R0530 closed its hang on the Reference, R-WB1, on host and board), and the `ratio` figures of the Reference on the board are the sitting's.
- **Only one of the six images was built** (the Reference, *State of the Art*); the other five are the recipe's loop. The F arm was not built here (it is `main`'s ordinary Kickstart image, R0539's recipe).
- **The Reference's status line was read from source and the image's strings, not from a capture** (R-REF-LINE); the grammar of section 1 is the first thing Gate 4 observes.
- **`diff -r` equality is the identity claim and nothing else is**: it says the extracted machine tree equals `reference/`; it does not say the Reference-era HAL is unchanged by any later commit's rebuild options.
- **The layout lottery is not cancelled** [rev 2: C9]: one build per arm per title is one layout sample each, so every `ratio` and speedup carries R0460's 6.3 %.
- **The wall time** of the sitting is an estimate.
- **The F image's commit is not fixed here**: it is `main` at Gate 3 and is recorded with the hashes; if `main` changes before the sitting the run sheet says which commit.
