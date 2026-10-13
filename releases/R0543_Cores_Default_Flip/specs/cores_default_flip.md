# R0543 - the cores default flip: specification (Gate 1), revision 1.1

**[rev 1.1, 2026-10-13: Gate 2 attempt 1 (`docs/gate2_review_attempt1.md`, PASS WITH CONDITIONS) applied; every change is marked `[rev 1.1: ...]`; the log is the ADR's "Revision log". The decisions are unchanged; the corrections are to claims, to the stale-runner diagnosis (C1), to the tests (C3, C4), to the sitting's script (C2, C5, N1, N2, N6) and to wording (C6).]**

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11, 13; Gate 0's recorded dependency analysis, "no escalation"; Francesco's Q12, "sì, Sonnet"). Settings read, not assumed: `.claude/settings.json` carries no model pin; the invoking brief names the model; no fallback was observed.

The decisions are ADR-0082's (`docs/adr_0082.md`, PROPOSED, cited **D n**); this document is their implementable form for Gate 3. Where this document and the ADR disagree, the ADR wins. Evidence: `docs/gate0_research.md` (**G0**), the answers of 2026-10-13 in `R0543_Cores_Default_Flip.md`, and the Gate 1 prototype `docs/prototype/` (**PROTO**: scratch clones of `63c582c9` outside the repository, built with `aarch64-none-elf-gcc 15.2.rel1`; **non-normative** - it is how the claims below were checked, not what Gate 3 commits). Base commit: `63c582c9` (`main`; `src/`, `include/`, `tests/`, `tools/` and `CMakeLists.txt` are those of `1ae48e01`, R0542 merged; the commits since are R0543's Gate 0 documents). Grades: **[read]** a passage opened; **[measured]** a command run, output in `docs/prototype/`; **[inferred]**; **[proposal]** a design choice offered for ratification.

## 0. What the prototype changed in Gate 0's plan (read this first)

| # | Gate 0 said | the prototype showed | consequence here |
|---|---|---|---|
| 1 | seven frozen checks are touched by a plain ON default; with the computed default exactly three things need amending: `check_smp_flip` F3, `check_smp_barrier` B11, and the boot-image check's `.bss` bound (G0 7.1) | with the declared-hunk chain in place **a fourth assertion fails: `check_smp_barrier.sh` B12** - it pins `tests/check_component_observation.sh` by sha256 (`R0541_CCO_PIN`, moved by R0542), so adding row (7d) to that file fails B12 until the pin is moved. Run: B12 alone fails, every other rule passes [measured] | SPEC 3 row 3: B12's pin is moved to R0543's text, annotated, with a mutant |
| 2 | "the mutation runners keep their mutants" (R0539's discipline) | **the four frozen mutation runners fail their own baseline at `63c582c9`**: `mutate_smp_bar.sh` and `mutate_flip.sh` stop with `ModuleNotFoundError: r0542_frozen_view` (their `fresh()` does not copy `tests/r0542_frozen_view.py`), `mutate_smp.sh` with "the unmutated tree must pass first", `mutate_lprof.sh` with a `shutil.copy` error (its subject, E-LPROF, was deleted at R0541) [measured, `docs/prototype/p1_stale_runners.out`]. They are stale since R0541/R0542, not because of R0543. **[rev 1.1: C1, the diagnosis was incomplete. Gate 2 [reproduced] it in scratch copies: the cause is that `fresh()` copies neither `tests/r0542_frozen_view.py` nor R0542's declared patch directory (from R0543 on also R0543's). With those two copies, `mutate_flip.sh` (R0539) passes its baseline (F1-F10 rc 0, unit test, filter test with 13 mutants, self-test) and then stops on a mutant whose anchor R0542 rewrote (`pattern not found ... AMINDS_BOARD_HASH=ON`); `mutate_smp_bar.sh` (R0536) passes its baseline, kills M1-M25 and stops on `anchor found 2 time(s), want 1` in `am_pmu_rpi4.c`; `mutate_smp.sh` (R0535) fails with the same `ModuleNotFoundError` and was not reported as run after the copies, so its revivability is [inferred]; `mutate_lprof.sh` (R0537) has no subject (E-LPROF deleted at R0541). So three of four are revivable by a baseline fix plus a bounded number of anchor updates.]** | SPEC 7.2: **A-Q2** (ADR-0082): (b) restricted, recommended - revive three, retire one - or (a) - leave them and re-include their B11, B12, F3 and R8 mutants in R0543's own runner; either way R0543 carries its own runner and R-MUT-RUNNERS-STALE is dispositioned as the ADR's Register says |
| 3 | the boot-image check's `.bss` bound "needs amending" | the fixed bound is the wrong shape: it is a sanity bound set when the machine was 1.4 MiB and `g_machine` is now 1,486,032 bytes (OFF) or 5,060,736 bytes (cores, ADR-0081 D6.5). `nm -S` gives `g_machine`'s size from the ELF itself (0x16acd0 and 0x4d3880 [measured]); the bound can be stated against it | SPEC 4: the upper bound is `8,388,608 + (sizeof g_machine - 1,486,032)`, the lower the larger of 1,400,000 and `sizeof g_machine`; **[rev 1.1: C6 (c): the upper bound is today's for every image whose machine is the OFF one; the lower bound is not - `max(1,400,000, 1,486,032)` = 1,486,032 for `ks`, tighter by 86,032]** |
| 4 | row (7d) "requires exactly the C part of ADR-0081 D17.4's list" | running row (17) in a view with `AM_CORES` alone gives, exactly: R17 x1, **R18 (a) x1 with two paths at three sites** (`bus.stall` at 2, `bus` at 1; D17.4's union has `bus.stall` at 3 because the class switch's drain stall is K's), R18 (b) x2; R16, R17 (e) and R19: none [measured, `docs/prototype/p1_co_c_view.out`] | SPEC 5 states that list; it is derived by running, and (7d)'s mutants kill each way it could drift |
| 5 | a C-kind grammar checker "for V1" (G0 4.2) | none is needed: `tests/check_cores_log_grammar.sh` (R0542) already knows image C ("no `cores:` field in image C") and `check_flip_grammar.sh` (R0539) accepts it as a DEFAULT boot; both pass a real S capture and a synthetic F capture made from it by editing the banner and `wk`; the first refuses a `cores:` block in a C banner [measured, `docs/prototype/p1_grammar.out`] | SPEC 8.4: V1 runs the two existing checkers, unmodified |
| 6 | `.bss` of C is 9,075,112 bytes (G0) | 9,075,160 with the bench image name (`r0543-bench-x`) and 9,075,112 with G0's: the image name and diskette name are strings in `.bss`. The rule needs no exact figure | SPEC 4 states ranges, not the figure |
| 7 | (not looked at) | `kernel8.img` of C is 919,784-919,832 bytes against the boot-image check's `< 1,048,576`: a margin of 128 KB (12 %) [measured] | ADR Consequences: stated; no change |
| 8 | (not looked at) | `cores_view` (the OFF view) resolves an `#elif` that follows an `AM_CORES*` conditional as "the else branch"; in `board_cores.c` (`#if defined(AM_CORES_SWITCH) ... #elif defined(AM_CORES_FORCE_WAIT)`) the OFF view therefore keeps the FORCE_WAIT branch's text. Harmless to rows (1)-(17) (no rule reads it); not edited. The new C view evaluates `#elif` properly | SPEC 5.1; stated |

## 1. Rules of the change (one line each; each is tested in sections 2-9)

1. `AMINDS_SMP_CORES` is an `option()` whose initial value is computed once, at the first configure of a build directory: ON only for the shipped configuration, OFF for every other (D1, D2).
2. The shipped configuration is: `AMINDS_SMP` and `AMINDS_KICKSTART_ROM` set, `AMINDS_LAYOUT` = `default`, and none of `AMINDS_SMP_BARRIER`, `AMINDS_SMP_FAULT_TEST`, `AMINDS_SUBSTRATE_PROBE`, `AMINDS_ENGINE_PROFILE`, `AMINDS_VSYNC_ALIGN`, `AMINDS_BOARD_HASH`, `AMINDS_CORES_K`, `AMINDS_CORES_FORCE_WAIT`, `AMINDS_NO_MUSIC`, `AMINDS_BRINGUP_STAGES`, `AMINDS_VSYNC_PROBE` (D1).
3. No refusal text changes; every configuration that configures today configures to the same image, except the shipped one, which becomes image C byte for byte (D1, D11).
4. `-DAMINDS_SMP_CORES=OFF` is today's shipped image, byte for byte (D1, D11).
5. Image C prints no `cores:` block; its witness is `wk=<rising>/2/1` against today's constant `3/2/1` (D4).
6. The flip lives on `r0543-gate3` and merges only on tier 1, or tier 2 accepted by Francesco (D3).
7. The sitting is eight boots (six benchmark, two write test) and two optional; its rule is one-sided, with the prediction declared beforehand (D5-D7).
8. Four frozen assertions and the boot-image check are amended where they live, each annotated and with a mutant (D11).
9. Row (7d) makes the shipped image's observation inventory exact (D10).
10. R-FQ-BOARD is argued closed on the board and re-homed trigger-only; the Reference speedup is not claimed (D9, D12).

## 2. The CMake change (`src/hal/rpi4/CMakeLists.txt`; declared hunk)

### 2.1 The hunk

The only edit of the file. It replaces the one line at `:274` of the base (`option(AMINDS_SMP_CORES ... OFF)`) with this block (the comment block above it, `:265-272`, is not edited; the new block carries its own comment). The text below is normative; **[N11 discipline, as R0539] the placeholder "RATIFIED by Francesco <date> (<his words>)" is replaced at Gate 3 by the real date and his own words, and rule CD1 pins a distinctive phrase so that a placeholder left in the source fails**.

```cmake
# R0543 (ADR-0082 D1, D2, RATIFIED by Francesco <date> ("<his words>")) - THE DEFAULT IS COMPUTED, ONCE, AT THE OPTION'S FIRST CONFIGURE:
# ON only for the shipped configuration (the Kickstart image with the substrate on and none of the research, instrument or bench options
# below), OFF for every other, so that every image but the shipped one, and every refusal, is what it was. -DAMINDS_SMP_CORES=OFF is the
# pre-flip image, byte for byte. A build directory keeps the value it first computed (CMake caches an option): use a fresh, named directory.
set(_aminds_cores_default OFF)
if(AMINDS_SMP AND AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL "default"
   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE
   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT
   AND NOT AMINDS_NO_MUSIC AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE)
    set(_aminds_cores_default ON)
endif()
option(AMINDS_SMP_CORES "R0542 (ADR-0081 D6), default ON for the shipped configuration since R0543 (ADR-0082 D1): Denise's replay on core 1 - the machine built with AM_CORES, core 1 running the worker (needs AMINDS_SMP and AMINDS_KICKSTART_ROM; -DAMINDS_SMP_CORES=OFF = the pre-R0543 image, byte for byte)" ${_aminds_cores_default})
```

PROTO built this block (`docs/prototype/p_flip_final.patch`, 12 added lines; its comment is shorter and carries no placeholder; the condition, the variable and the `option()` are the same) [measured]. Facts the block relies on, all [read] at the base: `AMINDS_SMP` (`:229`), `AMINDS_SMP_FAULT_TEST` (`:230`), `AMINDS_SMP_BARRIER` (`:254`), `AMINDS_VSYNC_ALIGN` (`:282`), `AMINDS_NO_MUSIC` (`:123`), `AMINDS_VSYNC_PROBE` (`:158`), `AMINDS_SUBSTRATE_PROBE` (`:181`), `AMINDS_ENGINE_PROFILE` (`:90`) and `AMINDS_LAYOUT` (`:120`) are declared above the option; `AMINDS_BRINGUP_STAGES` (`:296`), `AMINDS_BOARD_HASH` (`:570`), `AMINDS_CORES_K` (`:275`), `AMINDS_CORES_FORCE_WAIT` (`:276`) and `AMINDS_KICKSTART_ROM` (`set(... CACHE FILEPATH` at `:443`) are declared **below** it, so at this point they are read as cache entries given with `-D` (an unset one reads false, which is what `NOT` and `AND` need). That is the reason the block is correct only for `-D` options, which is the only way the project's recipes set them [measured: the matrix of 2.3 passes every row].

### 2.2 What is not edited

The thirteen refusals (ADR-0081 D6.2) and R0535's hash and probe refusals keep their text byte for byte (CD1 shows the file differs from its pre-R0543 blob by the declared hunk and nothing else). Their line numbers move by ten; no check pins a line number of this file [measured: F1-F10, B11-B13, R18, `check_cores_options.sh` pass]. `main.c`, `guest.c`, `board_cores.c`, `mmu.c`, `link.ld`, `src/machine`, `include/aminds`, `reference/`: no edit.

### 2.3 The matrix (configure only; 32 configurations; `tests/check_cores_default.sh` CD2 holds this table)

PROTO `p1_matrix.sh` on the base tree and on the flip tree (`docs/prototype/p1_matrix_head.out`, `p1_matrix_flip.out`) [measured]. **Every row not named here has the same result in both trees.**

| | base `63c582c9` | flip tree |
|---|---|---|
| configure refused (rc 1) | 7: `hash-default`, `probe-default`, `engprof-ks`, `K-nocores-flag`, `K-cores-off`, `W-nocores-flag`, `smpoff-cores-on` | **the same 7, the same messages** |
| `R0542 cores: ON` | 5: `ks-explicit-ON`, `C-explicit`, `H`, `K`, `W` | 9: those five and **four spellings of the shipped configuration**: `ks`, `vsyncprobe-off-vsyncalign-off` (`-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF`), `bench-recipe-F` (the same with the ROM and no cores option), `lineprofile-ignored` (`-DAMINDS_LINE_PROFILE=ON`, an option deleted at R0541 that CMake ignores) |
| `R0542 cores: OFF` (configures) | 20 | 16: `plain`, `ks-explicit-OFF`, `hash-SMPOFF`, `probe-SMPOFF`, `off-plain`, `off-ks`, `k-bar`, `k-fault`, `engprof`, `layout-pin`, `layout-align64`, `vsync-align`, `nomusic`, `bringup`, `vsyncprobe-on`, `bench-recipe-S` |
| the stale directory (first configure without the ROM, second with it, the same directory) | OFF | **OFF** (the trap exists; D2) |

### 2.4 Witnesses and the trap (D2)

CMake caches an option on its first configure; a directory first configured without the ROM stays OFF after `-DAMINDS_KICKSTART_ROM=...` is added later [measured, last row above]. Every recipe in this release uses a fresh, named directory (`rm -rf` then `cmake -B`), and the two witnesses are: the configure line `R0542 cores: ON` (`CMakeLists.txt:655`) and the banner token ` smp-cores=on` (`:352`). The build script (8.1) checks both for every F and wbtest image and `R0542 cores: OFF` and the absence of the token for every S image.

### 2.5 Rule CD1 (the hunk), CD2 (the matrix), CD3 (the witnesses)

`tests/check_cores_default.sh` (new, in the root `tests/`, registered in the root `CMakeLists.txt` beside `check_smp_flip.sh`; the root `CMakeLists.txt` gains nothing else, as R0539 D8):

| rule | asserts | mutants |
|---|---|---|
| **CD1** | the file differs from its pre-R0543 blob (the declared patch reverse-applied, SPEC 3) by that hunk and nothing else; the hunk is the block of 2.1 with its fourteen terms in that order (`AMINDS_SMP`, `AMINDS_KICKSTART_ROM`, `AMINDS_LAYOUT STREQUAL "default"`, then eleven `NOT` terms); `_aminds_cores_default` is OFF before the `if`; the `option()` takes `${_aminds_cores_default}`; a distinctive phrase of Francesco's real words and date is in the comment (a placeholder fails) | any one term dropped (fourteen mutants; **[rev 1.1: C3] eleven are killed by CD2 as well as by CD1's text pin; the three drops of `NOT AMINDS_SUBSTRATE_PROBE`, `NOT AMINDS_ENGINE_PROFILE` and `NOT AMINDS_CORES_FORCE_WAIT` leave the 32-configuration matrix identical row for row (their configurations are refused earlier, at `CMakeLists.txt:235`, the ROM refusal at `:466`, `:593`, or are already OFF through the `AMINDS_SMP` or `AMINDS_BOARD_HASH` term) and are killed by CD1 only; they are kept as defence in depth, equivalent mutants under CD2, and Gate 3 must not try to kill them there**); a term negated; the initial value `set(... ON)`; `option(... ON)` plain; the `if` weakened to `AMINDS_SMP` alone; the placeholder left |
| **CD2** | the 32 configurations of 2.3 configured in scratch directories outside every work tree (ROM read in place), each with its expected `rc`, `R0542 cores:` token and, for the seven refusals, the message prefix; the stale-directory row stays OFF | a condition term dropped (the row for that option flips ON); the default ON for `hash-SMPOFF`; a refusal message edited |
| **CD3** | (built part, skippable by `CD_SKIP_RUN=build` for the runner) a Kickstart configure with no cores option, built once: `CMakeCache.txt` holds `AMINDS_SMP_CORES:BOOL=ON`, `kernel8.img` holds ` smp-cores=on` and not ` cores-k=on`, ` cores-fw=on`, `board-hash=on`; the same tree with `-DAMINDS_SMP_CORES=OFF` holds none of them | the banner token removed from the CMake string; the option's definition (`AM_CORES`) not applied |
| **CD4** | `main.c` holds `_Static_assert(sizeof(am_machine_t) == 5060736u` and `== 1486032u`, and `tools/check_rpi4_boot_image.sh` uses exactly those two constants (`1486032` in the bound; no `5060736` literal is needed) | either constant changed in the script |
| **CD5** | `tests/check_cores_default.sh`, `default_identity.sh` and `check_cores_default`'s runner are registered in the root `CMakeLists.txt` (`add_test` and `verify`) | registration deleted |
| **CD7** **[rev 1.1: C4, the closed-world rule]** | every `AMINDS_*` configuration input of `src/hal/rpi4/CMakeLists.txt` is either one of the fourteen terms of the condition (`AMINDS_SMP`, `AMINDS_KICKSTART_ROM`, `AMINDS_LAYOUT`, `AMINDS_SMP_BARRIER`, `AMINDS_SMP_FAULT_TEST`, `AMINDS_SUBSTRATE_PROBE`, `AMINDS_ENGINE_PROFILE`, `AMINDS_VSYNC_ALIGN`, `AMINDS_BOARD_HASH`, `AMINDS_CORES_K`, `AMINDS_CORES_FORCE_WAIT`, `AMINDS_NO_MUSIC`, `AMINDS_BRINGUP_STAGES`, `AMINDS_VSYNC_PROBE`) or in the rule's named exemption list, each with its reason on the line: `AMINDS_SMP_CORES` (the option itself), `AMINDS_IMAGE_NAME` and `AMINDS_DISK_IMAGE` (name strings in the image), `AMINDS_VSYNC_LEAD_US` (a numeric parameter read only with the `AMINDS_VSYNC_ALIGN` term), `AMINDS_SUBSTRATE_PROBE_SKIP` (a parameter of the `AMINDS_SUBSTRATE_PROBE` term). A configuration input is: the first argument of `option(AMINDS_*`; of `set(AMINDS_* ... CACHE`; and a name defaulted by `if(NOT AMINDS_X) set(AMINDS_X ...)` (`AMINDS_DISK_IMAGE`, `:388-390`). Internal variables (`AMINDS_ROOT`, `AMINDS_KS_*`, `AMINDS_IMAGE_CONFIG`, `AMINDS_SRC`, `AMINDS_OUT`) are not inputs and are not scanned. The terms are read from the condition itself, so CD7 and CD1 cannot drift apart; a name in the exemption list that no longer exists in the file also fails (no stale exemptions). On the base file the rule passes (19 inputs: the 14 terms, the 4 exempt parameters and name strings, and the option itself) [read from `grep` of the file at revision 1.1; Gate 3 derives the set by running] | a new `option(AMINDS_NEWTHING ...)` added to a scratch copy (FAIL); the same name added to the exemption list (PASS - the list is the reviewed place); an exempt name deleted from the file (FAIL); a term deleted from the condition while its option stays (FAIL: the option is now unclassified); an `AMINDS_*` name defaulted by `if(NOT ...) set(...)` (FAIL) |

## 3. The declared-hunk chain and the amended assertions

### 3.1 The mechanism

R0539 and R0542 left two layers. `tests/r0542_frozen_view.py`'s `pre_r0542(root, rel, data)` returns a file as it was before R0542 (R0542's declared patch reverse-applied for `src/hal/rpi4/CMakeLists.txt` and `tests/check_smp_release.sh`; the `AM_CORES*` conditionals resolved OFF for C/header/assembly files); `check_smp_flip.sh` F3, `check_smp_release.sh` R8 and `check_smp_barrier.sh` B11, B12 call it, and R0539's own `unflip()` takes R0539's hunks off after. **R0543 adds a third layer in the same place**, so no caller changes (PROTO: `docs/prototype/p1_tree_flip.diff`):

- `releases/R0543_Cores_Default_Flip/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch`: `git diff` of the file from the base blob to the final one (cut at the end of Gate 3, after the real words are in the comment), the only file in that directory.
- `tests/r0542_frozen_view.py` gains `R0543_DECLARED = {"src/hal/rpi4/CMakeLists.txt": "<sha256 of that patch>"}`, `undo_r0543(root, rel, data)` (the same shape as `undo_declared`: the pin checked, then `patch -R -F 0 -s -f -o`, `None` on any failure) and, at the top of `pre_r0542`, `if rel in R0543_DECLARED: data = undo_r0543(...); if data is None: return None`. The module's header comment is annotated ("[Annotated by ADR-0082 (R0543), RATIFIED by Francesco <date> ...]"); the previous text is not removed.
- The chain for the one file is therefore: current -> R0543's patch off -> R0542's patch off (inside `pre_r0542`) -> R0539's hunks off (`unflip` / F3's own step) -> the R0537/R0538 base blob.

**PROTO result** [measured, `docs/prototype/p1_frozen_checks_flip.out`]: with the module change and the patch, `check_smp_flip.sh` 10 PASS (F3 included), `check_smp_release.sh` 30, `check_smp_barrier.sh` 19 PASS + 1 SKIP (B14, needs a K-SMP ELF: a SKIP at the base too), B11 passes; with B12's pin moved (row 3) `check_smp_barrier.sh` has no FAIL.

R-FLIP-DECL (carried "keep, OFF"; trigger: "the first release that would have to modify the declared hunks") **fires**: this is that edit; the register row records the third layer.

### 3.2 The assertions

| # | script / rule | asserted | amendment | mutant (in R0543's runner, 7.3) |
|---|---|---|---|---|
| 1 | `tests/check_smp_flip.sh` **F3** | the five R0539 patches are pinned and reverse-apply to the base blob, through `pre_r0542` | none in F3's text; its header comment is annotated (**[rev 1.1: C6 (e): this comment edit of a frozen test file is listed in A-Q1 (x)]**); the pin of R0543's patch lives in `r0542_frozen_view.py` and is judged by CD1; **[rev 1.1: N4: `pre_r0542` now also undoes a post-R0542 patch, so the module's header annotation and `pre_r0542`'s docstring name the third layer; the helper is pinned by nothing but the runner's "pin changed in the module only" mutant, which is kept]** | R0543's patch altered by one byte (F3 and CD1 fail); the patch missing; the pin changed in the module only |
| 2 | `tests/check_smp_barrier.sh` **B11** | the eight edited files have no removed line; the stripped text equals the base | none in B11's text (it reads `pre_r0542`, already) | a CMake line added outside the declared hunk and outside the barrier blocks; the declared hunk edited in the file but not re-cut |
| 3 | `tests/check_smp_barrier.sh` **B12** | `check_component_observation.sh` has the pinned sha256 (`R0541_CCO_PIN`) | the pin is moved to R0543's text of the file, the line annotated "[Amended by ADR-0082 (R0543), RATIFIED by Francesco <date> ...; was 0a7f852124c469a80ea223f3cf59444669a2c7080b74e98b1c4000e3beb2b0eb]" (the R0541 and R0542 history above it kept). PROTO value `0a3f666f...` is the prototype's own file and is **not** the final pin: Gate 3 cuts it from the committed text | the file edited by one byte (B12 fails); the pin left at R0542's value (B12 fails) |
| 4 | `tests/check_smp_release.sh` **R8** | `mmu.c mmu.h boot.S link.ld uart0.c uart0.h` equal the base through `pre_r0542` | none (passes unedited: 30 PASS) | - |
| 5 | `tools/check_rpi4_boot_image.sh`, the `.bss` rule | `.bss` in `[1,400,000, 8,388,608)` | SPEC 4 | the old rule restored (C fails); the bound's growth term dropped; the symbol lookup dropped |
| 6 | `releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh` `args_of ks` | the default Kickstart image equals R0541's recorded baseline | `ks)` gains `-DAMINDS_SMP_CORES=OFF` and a trailing comment; **the baseline file is not edited**; PROTO: `IDENTITY OK`, all 16 hashes equal, the eight `cmp`s identical [measured, `p1_identity_amended.out`] | the flag removed (the script fails on `ks`: 7 of 8) |
| 7 | `tests/check_component_observation.sh`, the prose at `:517-521` and `:2890` and row (7c)'s title | "every default image's configuration" (the OFF view), "the UNION ... which no image has" | the comments are reworded (SPEC 5.4); no rule's logic is edited; row (7c) is untouched | - |
| 8 | `tests/check_smp_flip.sh` **F6** | the strings of `check_rpi4_boot_image.sh` it requires are present | none; PROTO: F6 passes with the amended rule | a required string deleted from the script |

**Not amended** [measured, `p1_frozen_checks_flip.out`, the prototype tree]: `check_board_hash.sh` 13, `check_substrate_probe.sh` 19, `check_cores_structure.sh` 10 (CS1-CS10, including CS7 about the machine sources with `AM_CORES` undefined), `check_cores_options.sh` (R0542) 21, `check_smp_release.sh` 30. `check_den_worker.sh <elf> C` and `check_cores_board_structure.sh <elf>` pass on C's ELF (they are run by the build script, 8.1).

## 4. `tools/check_rpi4_boot_image.sh`: the `.bss` rule

The comment and rule at `:172-180` (from "am_machine_t is 1,311,416 bytes" to the closing `fi`) are replaced by this text (PROTO: `docs/prototype/p1_tree_flip.diff`), the surrounding lines (the `__bss_start`/`__bss_end` read, the alignment rule, `_stack_top`) untouched:

```sh
    GM_SIZE=$("${NM}" -S "${ELF}" 2>/dev/null | awk '$4 ~ /^g_machine(\.|$)/ { print $2; exit }')
    if [ -z "${GM_SIZE}" ]; then
        echo "  [FAIL] g_machine (or its LTO-renamed g_machine.*) not found with a size in the ELF - the .bss bound cannot be derived"
        FAIL=1
    else
        GM_SIZE=$(( 0x${GM_SIZE} ))
        BSS_MIN=1400000; [ "${GM_SIZE}" -gt "${BSS_MIN}" ] && BSS_MIN="${GM_SIZE}"
        BSS_MAX=$(( 8388608 + GM_SIZE - 1486032 ))
        if [ "${BSS_SIZE}" -ge "${BSS_MIN}" ] && [ "${BSS_SIZE}" -lt "${BSS_MAX}" ]; then
            echo "  [PASS] .bss is ${BSS_SIZE} bytes (g_machine ${GM_SIZE}; bound [${BSS_MIN}, ${BSS_MAX}) ) - the machine instance and the dispatch index are linked"
        else
            echo "  [FAIL] .bss is ${BSS_SIZE} bytes - expected [${BSS_MIN}, ${BSS_MAX}) for a g_machine of ${GM_SIZE} bytes; is g_machine actually linked?"
            FAIL=1
        fi
    fi
```

**The reason, derived** [measured]. The fixed pair `[1,400,000, 8,388,608)` was written when the machine was 1.3 MiB ("anything far outside that is a linking surprise"); 8 MiB is the sanity ceiling, 6.0 MiB above what the OFF image had then. Today's OFF image: `.bss` 5,498,824 bytes with `g_machine` 1,486,032 (`main.c`'s `_Static_assert`; `nm -S`: `0x16acd0`); C: `.bss` 9,075,160 bytes with `g_machine` 5,060,736 (ADR-0081 D6.5, `0x4d3880`). The non-machine `.bss` is 4,012,792 bytes in the OFF image and 4,014,424 in C: **it grew by 1,632 bytes, the cores units' own** (lock, descriptor, worker cells). The machine's growth, 3,574,704 bytes, is all of the total growth but the 1,632 just named (3,574,704 of 3,576,336). A ceiling that stays "6 MiB above the OFF image's non-machine part" is therefore `8,388,608 + (g_machine - 1,486,032)`: exactly 8,388,608 for every image whose machine is the OFF one (the OFF rule's ceiling, unchanged), 11,963,312 for C. The lower bound is the old 1,400,000 or the machine's own size if larger (**[rev 1.1: C6 (c) - so for the OFF image it is 1,486,032, tighter than today's rule by 86,032; the rule is not "exactly today's" for the OFF image]**), because `g_machine` lies in `.bss` and a `.bss` smaller than it is a linking surprise of the kind the rule exists to catch.

**PROTO results**: C's ELF 41 PASS, `[5060736, 11963312)`; today's `ks` 41 PASS, `[1486032, 8388608)`; the unamended script on C: the one FAIL of G0 [measured]. Doctored `nm` (the script's `RPI4_NM` hook, `docs/prototype/fake_nm_*.sh`): `ks` with `g_machine` claimed 8 MiB -> FAIL (`.bss` smaller than the machine); `g_machine` absent -> FAIL; C with `g_machine` claimed the OFF size -> FAIL (the ceiling falls back to 8 MiB) [measured, `p1_bootimg_mutants.out`]. **[rev 1.1: C6 (c): "derived" holds for the shift only. The 8 MiB ceiling is the old sanity number carried over, not a measurement: it still allows 6,902,576 bytes of non-machine `.bss` against 4.0 MB actual.]** These are the mutants Gate 3 turns into `tests/check_cores_default.sh`'s rule **CD6** (the script run on the two prototype-built ELFs and the three doctored `nm` cases; the ELFs are built by CD3's build).

## 5. Row (7d): image C's inventory

### 5.1 The view (`tests/check_component_observation.sh`; the file is a frozen check text, pinned by B12 - row 3 above)

`cores_view` today takes a boolean: every conditional whose directive names an `AM_CORES*` macro is resolved ON or OFF as one unit. Row (7d) needs a view in which `AM_CORES` is defined and the rest of the family is not (image C: `AM_CORES` alone; `AM_CORES_CHECK` is defined by no board image [read: `grep` of `src/hal/rpi4`]; `AM_CORES_FRAME_HASH` is H's and W's, `AM_CORES_FORCE_WAIT` is W's, `AM_CORES_SWITCH` is K's). The edit, in the prototype's form (normative in its logic):

- `our %VIEW_MACROS = ( C => { AM_CORES => 1 } );` and a new `cores_view_c($text, $view)` plus `cores_eval_c($kw, $rest, $view)`; `cores_view` begins `return cores_view_c($t, $on) if defined $on && $on !~ /^[01]$/;` and is otherwise **unchanged**: views 0 and 1 are read by the code that read them, so rows (1)-(17) and (7c) read exactly what they read (PROTO: 19 results identical, (7c) PASS, `mutate_observation_7c.sh` **8/8 killed** on the prototype tree [measured, `p1_mut7c_on_flip.out`]).
- `cores_eval_c` evaluates a conditional against the macro set: `#ifdef X`, `#ifndef X`, `#if` with `defined(X)`, `defined X`, `!`, `&&`, `||` and parentheses over `AM_CORES*` names; **anything else in such a conditional is a `die`** (fail closed), as is an `#elif` that names no `AM_CORES*` macro inside an `AM_CORES*` conditional, and an unbalanced conditional. `#else` and `#elif` are tracked with a taken-flag, so a later branch is active only if no earlier one was. Conditionals that name no `AM_CORES*` macro are kept as lines and unevaluated, as the others do. The cache key is `"$CORES_ON:$rel"`, so `'C'` is a third key.
- A `$CORES_ON` value of `'C'` makes the "empty unit" exception of `:1233` (am_cores.c read in the OFF view only) not apply, which is right: in the C view `am_cores.c` has content.

### 5.2 The row

Placed after row (7c); `local $CORES_ON = 'C'`; runs R17 (R0541's), R16, R18, R17 (e), R19 and requires the findings to be exactly:

| finding | decision | images |
|---|---|---|
| R17: "draining is named outside the listed functions: `am_machine_cores_start`, `am_machine_cores_stop`" | ADR-0080 D8.4 site 9, D3.4 (the cores entries are refused from inside a sink callback; the class switch is K's) | C H W K |
| R18 (a), one finding, **2 paths at 3 sites**, class (I): `bus.stall` in `am_cores_stall_t sr = m->bus.stall` x2 (the step's stall; the status drain's), `bus` in `if (am_bus_cores_quiesce(&m->bus) != AM_OK)` x1 | ADR-0080 D10.4 and ADR-0081 D7.4; ADR-0080 D3.5 (2) and D15.6 (Amends row 25) | C H W K |
| R18 (b): "`&m->` occurs 4 time(s), 3 as the argument of ..." | ADR-0080 D3.5 (2): the one more `&m->` is the quiesce's | C H W K |
| R18 (b): "`m` is passed bare to `am_machine_cores_start`" | ADR-0080 D15.6: the start after the window call | C H W K |

and **nothing else**: R16, R17 (e) and R19 have no finding; none of the H/W/K items (`bus.fqw`, `ww`, `mw`, `wait_spun`, `fqw_t`, `ww_t`, `mw_t`, `cores.P.pub`, `denise.replayed_serial`, the switch's stall copy, `am_machine_cores_set_class`, the skipped window call) is in the shipped inventory. PROTO: the row PASSes on `63c582c9` plus the edit [measured, `p1_co_c_view.out`]; the message reads "... R18 (a) x1 (2 paths at 3 sites, class (I) ...)" - **the figure is computed by the row, not typed**.

### 5.3 Mutants (`releases/R0543_Cores_Default_Flip/tests/host/mutate_observation_7d.sh`, the form of R0542's `mutate_observation_7c.sh`)

Each is an edit of a scratch copy placed under an `AM_CORES*` conditional, so the OFF view is the base's; killed when (7d) FAILs and rows (1)-(17) still PASS; the identity (no edit) passes every row. PROTO ran them [measured, `p1_mut7d.out`]:

| mutant | edit | (7c) | (7d) |
|---|---|---|---|
| m1 | the `cores:` block's guard widened from `defined(AM_CORES_FRAME_HASH) \|\| defined(AM_CORES_SWITCH)` to `#ifdef AM_CORES` (its H/W/K reads reach C) | **PASS** | FAIL |
| m2 | a new read `m->bus.den_serial` in the stage under `AM_CORES` | FAIL | FAIL |
| m3 | the quiesce's guard narrowed to `AM_CORES_SWITCH` (a declared C item gone) | PASS | FAIL |
| m4 | a new bare-`m` call under `AM_CORES` | FAIL | FAIL |
| m5 | `main.c`'s window skip widened to `#ifndef AM_CORES` (R17 (e) (2) appears in C) | PASS | FAIL |
| m6-m7 | the view defined with `AM_CORES_SWITCH`, or with `AM_CORES_FRAME_HASH` | PASS | FAIL |
| m8 | the view defined empty (every declared item gone) | PASS | FAIL |
| m9 | a declared R18 (a) key misspelt in the row's list | PASS | FAIL |

**m1 is the point of the row**: it is a regression the union view (7c) cannot see, because the union already declares those reads for H, W and K. **[rev 1.1: N5. Gate 3's runner also adds the reviewer's four: a K-only block widened to `AM_CORES` (7d FAIL); a third `m->bus.stall` copy (FAIL); a read under `defined(AM_CORES) && !defined(AM_CORES_FRAME_HASH)` (FAIL); and the negative case, a read under `defined(AM_CORES_FRAME_HASH)` only, which must stay (7d) PASS because it is not in C.]** Gate 3's runner adds: a `defined()` operator the evaluator does not know (the `die`); an `#elif` without an `AM_CORES*` name; an unbalanced `#endif`; `#if !defined(AM_CORES_SWITCH)` resolved correctly in the C view (a unit case of `cores_eval_c`).

### 5.4 The comments

`:517-521` ("OFF (none defined; $CORES_ON 0) is every default image's configuration ... rows (1)-(17) read it ... ON ... is read by row (7c)") and `:2887-2891` ("The cores view is the UNION ... which no image has (D17.7)") are annotated, not rewritten: "[Annotated by ADR-0082 (R0543), RATIFIED by Francesco <date> ...] Since R0543 the shipped image is image C; the OFF view describes the host machine and every OFF-built image, (7c) the union for H, W and K, and row (7d) image C's own inventory." The B12 pin covers all of it.

## 6. The default-image identity proofs (`releases/R0543_Cores_Default_Flip/tests/host/default_identity.sh`)

R0541's method (`offbuild_identity.sh`): every tree extracted **outside any repository** (`git archive` of the base commit; the working tree by `git ls-files`), image name **`r0541-identity`** (the name R0541's baseline was recorded with: the name is a string in the image), the Kickstart ROM read in place and required (missing = FAIL, not SKIP), `kernel8.img` and the ELF compared by sha256 and size. It reads R0541's `baseline_hashes.txt` (not edited) and `base_commit.txt` of R0543 (the commit `r0543-gate3` is cut from).

| label | arguments | expected |
|---|---|---|
| plain, hash, probe, off-plain, off-ks, k-bar, k-fault | as R0541's `args_of` | **equal to R0541's baseline** (seven of the eight) |
| ks-default | the ROM alone | **differs** from the baseline `ks`; equal (`cmp`, both files) to ks-explicit-ON built in the same tree |
| ks-off | `-DAMINDS_SMP_CORES=OFF` + ROM | **equal to the baseline `ks`** (913,140 bytes at the baseline name) |
| ks-base | the base commit's default Kickstart image, built now | equal to ks-off (kernel8.img and ELF): the pre-flip image is reproducible with one flag |
| ks-explicit-ON at the base | the base commit with `-DAMINDS_SMP_CORES=ON` | equal to ks-default of the flip tree: C is what R0542 built as C |

PROTO [measured, `p1_default_ks.out`, `p1_identity_amended.out`]: `ks-default` == `ks-explicit-ON` of the base tree (kernel8.img 919,784, sha256 `c484150af4eb0480...`, ELF `2875ac2e0446b1f8...`, `cmp` identical); `ks-off` == the base tree's default `ks` (913,140; `7345c88de65ae4d7...`); the unamended R0541 script gave 7 of 8 and `ks` differing (G0 `identity_computed_default.out`), the amended one `IDENTITY OK`. The hash and probe images keep their build identity ("unknown-dirty" from `git archive` extracts), as R0539 D2.4 explained.

Mutants: the baseline `ks` hash altered in a scratch copy of the file (the `ks-off` row fails); `-DAMINDS_SMP_CORES=OFF` dropped from `ks-off` (it then equals ks-default and the row "equal to the baseline" fails); the computed default's `AMINDS_BOARD_HASH` term dropped (the `hash`... this configuration is refused, so the mutant is killed by CD2; stated so).

## 7. The tests R0543 adds, and their runner

### 7.1 List

| file (all new) | what |
|---|---|
| `tests/check_cores_default.sh` | CD1-CD6 (2.5, 4) |
| `releases/R0543_Cores_Default_Flip/tests/host/default_identity.sh` | section 6 |
| `.../tests/host/mutate_observation_7d.sh` | 5.3 |
| `.../tests/host/default_flip_rule.py` and `default_flip_rule_2.sh` | section 8.4-8.6 |
| `.../tests/host/mutate_default_flip.sh` | the runner of 7.3 |
| `.../tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch` | 3.1 |
| `.../tests/host/base_commit.txt` | the commit the branch is cut from |
| `.../tests/target/build_bench_images.sh` | 8.1 |
| `NEXT_BENCH_SITTING.md` | the run sheet (section 12) |

Edits of existing files, all declared: `src/hal/rpi4/CMakeLists.txt` (2.1), `tests/r0542_frozen_view.py` (3.1), `tests/check_smp_barrier.sh` (B12's pin), `tests/check_smp_flip.sh` (a comment), `tools/check_rpi4_boot_image.sh` (4), `tests/check_component_observation.sh` (5), R0541's `offbuild_identity.sh` (one argument and a comment), the root `CMakeLists.txt` (registration only), `COMPONENTS_ON_CORES_MILESTONE_STATE.md`, `CLAUDE.md` item 1 and `NEXT_BENCH_SITTING.md` (housekeeping). `reference/`, `src/machine`, `include/aminds`, `main.c`, `guest.c`, `board_cores.c`, `mmu.c`, `link.ld`: none. **[rev 1.1: C1, only if A-Q2 = (b): the three revived runners `mutate_smp.sh` (R0535), `mutate_smp_bar.sh` (R0536), `mutate_flip.sh` (R0539) are edited where they live and `mutate_lprof.sh` (R0537) is annotated (7.2; Amends rows 23-24). C4: `tests/check_cores_default.sh` carries CD7 as well.]**

### 7.2 The stale runners (the finding of section 0, row 2; corrected at revision 1.1)

**[rev 1.1: C1.]** `mutate_smp.sh` (R0535), `mutate_smp_bar.sh` (R0536), `mutate_lprof.sh` (R0537) and `mutate_flip.sh` (R0539) fail their unmutated baseline at `63c582c9`; the corrected diagnosis is in section 0, row 2. What Gate 3 does depends on **A-Q2** (ADR-0082); until Francesco answers, Gate 3 does not start this item.

**Under A-Q2 = (b) restricted (the recommendation).** For `mutate_smp.sh`, `mutate_smp_bar.sh` and `mutate_flip.sh`, in this order of increasing doubt (R0539, R0536, R0535):
1. Add to each runner's `fresh()` the copy of `tests/r0542_frozen_view.py` and of the three declared directories (`releases/R0539_SMP_Flip/tests/host/declared`, R0542's, R0543's), as R0543's own runner (7.3) does; run the unmutated baseline; it must pass (every part the runner says it runs).
2. Run the mutants. When one stops on a stale anchor (`pattern not found`, `anchor found n time(s), want 1`), update **that anchor only**, to the text the file has today, and re-run; the update is recorded in the runner's header with the previous anchor kept.
3. Every mutant must be killed by **the rule it targets**; a mutant killed by an anchor error, or by a rule it does not target, is not killed. A mutant whose target no longer exists (a rule R0541/R0542 rewrote away) is listed by name as retired with its reason and is never dropped silently. The B11, B12, F3 and R8 mutants are the ones that matter and are never retired without Francesco being told.
4. **The bound.** Anchor updates only. If a runner cannot reach a clean full run without changing what a mutant means (a new mutant design), Gate 3 stops for that runner, records the finding, and that runner falls under the (a) procedure below (its B11, B12, F3 and R8 mutants are re-included by name in R0543's own runner).
5. Each edit is annotated where it lives, `[Amended by ADR-0082 (R0543), RATIFIED by Francesco <date> (<his words>)]`, the previous text kept (Amends rows 23-24). `mutate_lprof.sh` (R0537) gets a header annotation only: RETIRED, its subject E-LPROF deleted at R0541. Nothing else of it is edited.
6. Gate 3 records the baseline and mutant counts before and after (R0536 prints 85 mutants and R0539 93 at their headers; R0535's is read at that time). R-MUT-RUNNERS-STALE closes at the freeze.

**Under A-Q2 = (a) (leave them).**
1. Before writing R0543's runner, Gate 3 lists, from the mutant tables of the four old runners, every mutant that targets F3, B11, B12 or R8 (by id and name), and **re-includes each in `mutate_default_flip.sh`**, adapted to the three-layer chain, so the amended assertions keep their kill coverage; the list is committed in the runner's header.
2. Gate 3 runs each stale runner once at the start and once at the end of Gate 3 and records that the failure is identical (same line, same message): a runner that failed before and fails identically after is recorded, not a regression.
3. The R-MUT-RUNNERS-STALE row is rewritten (ADR-0082 Register): its trigger no longer names a condition R0543 itself meets, and its owner is the next release that edits F3, B11, B12, R8 or the declared-hunk helper.

### 7.3 The runner `mutate_default_flip.sh`

The form of R0539's `mutate_flip.sh` (scratch tree built by copying `src include third_party tools firmware reference` and the named `tests/` files **including `tests/r0542_frozen_view.py` and both declared directories**; the unmutated copy must pass first; a mutant counts as killed only by the rule it targets). Its mutants are those named in 2.5, 3.2 and 4; it runs `check_cores_default.sh`, `check_smp_flip.sh` (F3), `check_smp_barrier.sh` (B11, B12), `check_rpi4_boot_image.sh` on the prototype-built ELFs, and the rule script's `--selftest`. Its own baseline must pass before any mutant is run, as the rule of every runner says. **[rev 1.1: it adds the CD7 mutants (2.5), the N5 mutants of row (7d) are in `mutate_observation_7d.sh` (5.3), and under A-Q2 = (a) the re-included old mutants of 7.2.]**

## 8. The benchmark sitting

### 8.1 The images and the build script

Names of equal length (R0539's rule): **`r0543-bench-s`** and **`r0543-bench-f`** (13 characters each). The diskette is a configure-time name, so one image per (arm, title). All from **committed clean trees by `git clone` at the commit** outside every work tree (R0542's form; `tests/target/build_bench_images.sh <flip-commit> <base-commit> [out-dir]`), build directories fresh:

| image | tree | arguments | directory |
|---|---|---|---|
| S x3 (State of the Art, Capricorn One, Wb13_1) | `<base-commit>`: **`main` before the flip**, the commit `base_commit.txt` names | ROM, `-DAMINDS_IMAGE_NAME=r0543-bench-s -DAMINDS_DISK_IMAGE=<disk> -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF`; no cores option (the base default is OFF) | `build-r0543-s-{sota,capricorn,wb13}` |
| F x3 | `<flip-commit>` | the same with `r0543-bench-f`; **no cores option** (the computed default) | `build-r0543-f-{sota,capricorn,wb13}` |
| T (write test) | `<flip-commit>` | `-DAMINDS_IMAGE_NAME=r0543-bench-f -DAMINDS_DISK_IMAGE=wbtest.adf` | `build-r0543-f-wbtest` |
| O x2 (optional) | `<flip-commit>` | `r0543-bench-f`, `Bubble Bobble.adf` and `MonkIsla_orig.adf` [the second name is to be confirmed with Francesco at the run sheet: `~/Amiga_Floppy` holds `MonkIsla_orig.adf` and `card_MonkIsla.adf`] | `build-r0543-f-{bubble,monkisla}` |

Checks the script prints per image, each a PASS/FAIL line: the configure prints `R0542 cores: ON` (F, T, O) or `R0542 cores: OFF` (S); the banner holds ` smp-cores=on` (F, T, O) or does not (S); no ` cores-k=on`, ` cores-fw=on`, `board-hash=on`, `cores-depth=`, `smp-bar=on`, `smp-fault-test=on` in any; `disk=<name>`; `tools/check_rpi4_boot_image.sh` (the amended one) passes on every ELF; `tests/check_den_worker.sh <elf> C` and its `--selftest` on every F, T and O ELF (kind C: 9 rules [measured at G0]); `tests/check_cores_board_structure.sh <elf>` and its `--selftest` on every F ELF. **V6's identity, built in**: the script also builds the **flip commit with `-DAMINDS_SMP_CORES=OFF`** for one title and requires its `kernel8.img` and ELF to be `cmp`-identical to the S image of the same title ("S is the flip commit with one flag"): this is what lets the sitting say the S arm is today's image and the F arm is C (PROTO: C0 == D, A == B [measured]). It prints size and sha256 of every `kernel8.img` for the run sheet, writes them to `<out-dir>/build-r0543-f-sota/bench_images_r0543.txt` (inside a git-ignored `build-*/`), and exits non-zero on any failed check. The comparison tools (`refexport_new`, `oracle`) are **not** built: no `board_compare.sh` is run (D8).

### 8.2 Preconditions (the run sheet repeats them)

Firmware as in the last sittings (no `armstub*.bin`, `start4.elf` of 2026-06-18; Francesco states it in his own words afterwards: V5); HDMI as usual; RX of the adapter on GPIO14 (pin 8), common grounds; the Pico, keyboard, mouse and joystick not used (**hands off**); in `/aminds/disks/` only the boot's diskette, exactly named (the others in `parcheggio`); the card is the same for all boots.

### 8.3 The boots (cold, 5 s with the power off between, the capture open before power-on)

| # | arm | title | kernel | capture | stop at |
|---|---|---|---|---|---|
| 1 | S | State of the Art | `build-r0543-s-sota` | `logs/r0543_1_s_sota.log` | `t=180` |
| 2 | F | State of the Art | `build-r0543-f-sota` | `logs/r0543_2_f_sota.log` | `t=180` |
| 3 | F | Capricorn One | `build-r0543-f-capricorn` | `logs/r0543_3_f_capricorn.log` | `t=205` |
| 4 | S | Capricorn One | `build-r0543-s-capricorn` | `logs/r0543_4_s_capricorn.log` | `t=205` |
| 5 | S | Workbench 1.3 (`Wb13_1.adf`) | `build-r0543-s-wb13` | `logs/r0543_5_s_wb13.log` | `t=200` |
| 6 | F | Workbench 1.3 | `build-r0543-f-wb13` | `logs/r0543_6_f_wb13.log` | `t=200` |
| 7 | T | Workbench write test (`wbtest.adf` = a copy of `r0531_test.adf`) | `build-r0543-f-wbtest` | `logs/r0543_7_t_wbtest1.log` | `t=255`; then the card's `wbtest.adf` is copied to `~/Amiga_Floppy/card_r0543_1.adf` |
| 8 | T | the same kernel, the card as left | `build-r0543-f-wbtest` | `logs/r0543_8_t_wbtest2.log` | `t=60` (hands off); then `card_r0543_2.adf` |
| 9-10 | O (optional) | Bubble Bobble; MonkIsla | `build-r0543-f-{bubble,monkisla}` | `logs/r0543_9_o_bubble.log`, `r0543_10_o_monkisla.log` | `t=60` each |

Order S F F S S F: *State of the Art* S then F, *Capricorn One* F then S, *Workbench* S then F (Q5). The property is ABBA-like symmetry: a drift linear in time (the board's warm-up) cancels between the arms; within a title the order is not balanced and the order is Francesco's. The 5-s `t=` clock runs slower than real time while `ratio` < 100: about 3.5 to 4.5 minutes for the slowest boots, about 45 minutes in all with the write test and the two optional boots [estimate]. Stop on the `t=` label of the status line. Capture: `stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee logs/<name>.log`, **or picocom as he used it on 2026-10-12** (115200 baud, `/dev/ttyUSB0`): picocom's own header and closing block are removed by the tools (his D1, "R0542 seduta b: D1 a"), and an unterminated final line is the cut of the power-off, set aside and printed (his "R0542 riga tagliata: a."): both rules are the R0542 rule scripts', carried by this one (8.4, V1). R-UART-RX-DAMAGE (damage at 3.5-4 minutes on hash captures; none on non-hash captures) is respected by the stop times; a damaged capture is repeated. **[rev 1.1: N6. R0531's second boot ran to `t=130` (26 lines), not "1 minute"; the `t=60` stop of boot 8 and of the optional boots is declared in A-Q1 (vii). At `t=60` the status line is followed by ADR-0056 D8's run-end block, which the grammar checker already handles (its rule 1b); "complete to `t >= 60`" is judged on that line having been printed.]**

### 8.4 The rule (`default_flip_rule.py`)

`python3 -I -B default_flip_rule.py benchmark CAP1 ... CAP6` (any order; roles and titles read from each capture's **banner**, not its file name); `... w CAP7 CAP8 WALK1 WALK2 [SHA1]` (the write test); `... o CAP9 [CAP10]` (the optional boots); `... --selftest`. R0539's machinery (`flip_sitting_rule.py`) with the changes below. **Exact arithmetic** (`fractions.Fraction`): values on a threshold are inside it with no floating-point residue. Non-strict comparisons where written `<=`/`>=`.

**Validity, evaluated first** (the numbering is G0 4.2's; Francesco's Q6 "sì, con 99 e 1.000"):

- **V1** each capture is complete to its stop time (the last status line has `t >= stop`); it passes `tests/check_cores_log_grammar.sh` **and** `releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh`, both unmodified (PROTO: both accept a real S capture and a synthetic F capture; the first refuses a `cores:` block in a C banner [measured]); picocom's text is removed and a cut tail is set aside as in R0542's scripts.
- **V2** (each F capture): banner holds ` smp=on` and ` smp-cores=on`, and none of `smp-fault-test=on`, `smp-bar=on`, `board-hash=on`, `cores-k=on`, `cores-fw=on`, `cores-depth=`, `line-profile=on`; exactly one compact `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=a/b/c` line (R0539's G6); ` smp=3/3` on every status line; **no `cores:` block**; ` wk=<w1>/2/1` on every status line, with `w1(t) - w1(t - 5) >= 1,000` for every consecutive pair of status lines with `t - 5 >= 30` (K's lowest was 12,494 a window, today's image 0; the 1,000 is Francesco's); no `WARNING`, no `FATAL`, no `[FAIL]`.
- **V3** (each S capture): no ` smp-cores=on` and no `cores:` block; ` wk=3/2/1` on every status line; exactly one G6 line (today's image prints it); no `WARNING`/`FATAL`/`[FAIL]`.
- **V4** `throttled=0x00000000` on every status line of every capture.
- **V5** the firmware: Francesco's statement; printed as a reminder, not judged.
- **V6** the two images of a title have equal `disk=`, equal-length image names (`r0543-bench-s`/`-f`), and the S image is the flip commit with one flag: the build script's `cmp` (8.1) is a precondition of the run sheet, quoted in the output when `bench_images_r0543.txt` is given as an optional argument.
- **V7 (state equality)** at every `t` present in both captures of a title, the machine-state fields of the status line, `frame`, `pc`, `dmacon`, `bplcon0`, `color00`, `dsk`, `chng`, `gen`, are textually identical (G0 4.3: they are a function of the emulated machine, printed when the emulated clock crosses a 5-s multiple; Manifest 4.4: every scanline's published state is "identical between runs", "whatever cores executed the line's processes, in whatever order"). This is Francesco's Q7 ("basta il confronto delle righe di stato"). **[rev 1.1: C6 (a). The choice of these eight fields is the author's (A-Q1 (v)). V7 is exact only between images with the same step structure (ADR-0082 D8): S and F share it (the step loop, the status condition at `guest.c:1179` and the step's return points are not under `AM_CORES`); the Reference's loop does not, and the Reference-against-today pair on *State of the Art* reads 36/37 (G0 4.3). The script prints this sentence with its V7 line.]**
- **V8 (output counters)** `dsk_overflows`, `dsk_underruns`, `fifo_empty_drains`, `tx_stalls`, `uart_rx_overruns`, `wt_failures` in each F window are `<=` the same S window's. `max_drain_gap_us`, `lead_min_us`, `late`, `max_step_cck` are printed, not judged. **[rev 1.1: N2. F's status lines are longer than S's (`wk=77318/2/1` against `3/2/1`); `tx_stalls` is 0 in every capture read, but if it is non-zero in F alone the script prints "V8: tx_stalls differs; the line length of F may be the cause; the outcome is tier 2 at best".]**

**What a failed V means** (R0539 D6.6, with R0543's additions marked +): (a) **STOP with a finding, never repeated**: a hang, an empty capture or one ending at `[BOOT] 3`, a `FATAL`, `WARNING` or `[FAIL]` on any boot, a missing G6 or `core0-fp=ok` on an F boot, **+ a constant `wk` on an F boot (the worker did not run) or a `wk` that moves on an S boot, + a V7 difference** (the machine's published state differs between the images: §4.4). The machine is deterministic; a repeat would hide the evidence. `-DAMINDS_SMP_CORES=OFF` is the fallback (the default stays OFF on `main`) and `gate-deep-investigation` (Fable) takes the finding only. A `FATAL cores-stall` on a legal program also fires R-Q3-RETURN (it returns Q3 to Francesco). (b) **Invalid boot, repeated**: capture damage (a lost byte, an interruption), a wrong diskette or image name, a non-zero `throttled`. (c) **V8 violation, + not a stop and not a repeat**: the outcome cannot be tier 1; it is tier 2 at best, with the windows listed (D6). (d) `n(H) < 5` for a title: undetermined, not repeated, the numbers go to Francesco.

**The tier.** Windows aligned by `t`; a window is valid when `30 <= t <= stop`, `pmu:` present (`pmu=void` marks a window without counters), `fields > 0`, `throttled = 0`, present in both captures of the title. `cpf = cyc/fields`, `ipf = inst/fields`, `bpf = brmis/fields`, `lpf = l1d/fields`. **H = the valid windows with `ratio_S < 100`**, fixed by S alone. A **run** is a maximal sequence of H whose `t` rises by 5; a **block** is a run of 3 to 5 windows (the run itself) or each sliding set of 5 of a longer run; runs of 1-2 windows give no block (R0539 D6.4, ratified; *Workbench*'s one run of up to 35 windows gives sliding blocks). Per **unit** (H as a whole, and every block):

```
dR      = median_U (ratio_F - ratio_S)                                 [points]
eff     = median_U (ratio_F)                                           [the effect: present iff eff >= 99]
Hc      = the windows of U with ratio_F < 100                          [F not paced: only there can a cycle cost show]
dC, dI, dL = median_Hc (100 * (x_F / x_S - 1)) for cpf, ipf, lpf       [undefined if Hc is empty]
dcyc    = median_Hc (cpf_F - cpf_S)   dm = median_Hc (bpf_F - bpf_S)   tau = 0.005 * median_Hc (cpf_S)
adverse = (dR < -1.0) or (Hc non-empty and dC > 2.0)                    [R0539's numbers, one-sided]
covered = adverse via Hc and |dI| <= 0.5 and |dL| <= 1.0 and ( dm >= 0 ? 10 dm - tau <= dcyc <= 20 dm + tau : 20 dm - tau <= dcyc <= 10 dm + tau )
unit tier = 3 if adverse and not covered;  2 if (adverse and covered) or eff < 99;  1 otherwise
title tier = the worst of its units;   outcome = the worst of the three titles;   undetermined if n(H) < 5 for any title
```

(`median` of an even count is the mean of the two middle values.) **One-sided**: a favourable difference is never a reason for tier 2, which is the change from R0539's two-sided rule (that rule read `|dR| <= 1.0 and |dC| <= 2.0` as tier 1, so the expected gain would be tier 2). **A paced F window (`ratio_F = 100`) cannot show a cycle gain or cost** (the governor waits), so the cycle statistics are taken only on `Hc`, and `dR` and `eff` carry the effect. `dR < -1.0` with `Hc` empty is impossible (`ratio_F <= 98` is not paced).

**Tiers and exit codes**: tier 1 = every unit of every title is tier 1: **PASS, the flip ships** (exit 0); tier 2 (exit 10) = no unit is tier 3 and some unit is tier 2 (the effect short, an adverse unit covered by the misprediction band, or a V8 violation): **to Francesco, never accepted by the session** (printed "R0543's reading, not the decision"); tier 3 (exit 11) = some unit is tier 3: **STOP**; 12 undetermined; 20 STOP with a finding; 21 invalid boot; 2 usage. The script prints, per title: `n(H)`, every unit's statistics and tier, the worst block and its windows, a table of every window, the F-minus-S figures over **all** windows (recorded, not judged), the `l1d` per field of both arms (R-FLIP-L1D: read and recorded), and the verdict. **[rev 1.1: also printed, recorded and not judged: (1) N1 `min(ratio_F)` of every unit (a median `eff >= 99` can hide two windows far below 99 beside catch-up windows above 100, `ratio` being uncapped); (2) C6 (b) the windows where `ratio_S >= 100` (outside H, F not judged there), with the floor "F >= 99 where S >= 99" as a reading; (3) C5 for every F capture, including the two optional boots, the largest `max_step_cck` of the capture in cck and in lines (cck / 227), and the line "R-FQ-BOARD trigger 1 fired" if it reaches 57,885 (255 lines): a trigger of a register row, not a tier; (4) C2 the last line before the verdict: "PICTURE/SOUND: Francesco's statement outstanding - a tier 1 verdict is 'tier 1, pending his statement' (ADR-0082 D3)".]**

**The write test (`w`)**: boot 7: banner of an F image with `disk=wbtest.adf`; V1, V2, V4 as above; the last status line of the capture has `t >= 255`, `gen=26`, `wt_commits=26`, `wt_sectors=26`, `wt_failures=0`, `wt_long_stops=0` (R0531's readings [read: `releases/R0531_Lost_Sector/docs/gate4_board_sitting.md`]; `gen` equal to the host's 26 is "the strongest check"); the walker output of the card's file after boot 7 (`WALK1`, the text of `python3 -I -B releases/R0531_Lost_Sector/tests/host/adf_tools.py walk <file>`) is exactly `dirs=33 errors=0 unref=0 bmx=0`. Boot 8: `t >= 60`, `gen=0` and `wt_commits=0` on **every** status line, `WALK2` as `WALK1`, and Francesco's report that Workbench reached the desktop (his words, recorded, not a thing a capture shows). Recorded, not judged: `adf_tools.py sha` of each card file against `e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4` (R0531's first-boot file; the emulated writes are deterministic, so equality would be strong evidence and inequality is a finding to read, not a failure: G0 11.3 kept the rule to the walker and the counters). Verdict `WRITE TEST: PASS | FAIL | INVALID`. A FAIL is a STOP with a finding.

**The optional boots (`o`)**: judged only by: the capture is complete to `t >= 60` and passes V1; the banner is an F banner (V2's token rules); no `FATAL`, `WARNING` or `[FAIL]` line. `wk` is printed, not judged. Never part of the tier.

### 8.5 `--selftest` and its mutants

Synthetic captures built in the script. Cases: identical arms with F paced (`ratio_F = 100`, `ratio_S` 76-93) -> tier 1; a favourable difference is tier 1 (the one-sided change); `dR` exactly -1.0 -> tier 1 and -1.01 -> tier 3 (with F unpaced); `dC` exactly +2.0 -> tier 1 and +2.01 -> tier 3; `eff` exactly 99 -> tier 1 and 98.5 (even count) -> tier 2; a unit where F is paced everywhere has no `dC` and cannot be adverse by it; the same adverse window set covered by the mispredict band -> tier 2; the R0539 cases that stay (`n(H) = 4` undetermined; a window with `throttled` non-zero excluded and V4 failed; a lost byte fails V1; odd and even medians; alignment by `t`; the 30-s warm-up); **the block cases**: a +8 % cycle cost confined to the heaviest 6 windows of a *Capricorn One*-shaped H (3 + 4 + 6) with F unpaced there is tier 3; confined to 10 consecutive windows of a 31-window run is tier 3; in 2 windows it is not seen (the stated limit); an effect short in one block only (median `ratio_F` 98 in 5 windows, 100 elsewhere) is tier 2 while H as a whole reads 100; V2: an F capture with `wk` constant, with two G6 lines, with a `cores:` block, with a research token, with `wk` rising by 999; V3: an S capture with `smp-cores`; V7: one `pc` or `gen` differing at one `t`; V8: one counter higher in one F window (tier 2 at best); STOP versus repeat for each failure kind; the write test (`gen=25`, `wt_failures=1`, `dirs=32`, a `gen` other than 0 on a boot-8 line, a boot 8 shorter than `t=60`); the optional boot with a `WARNING`; **[rev 1.1] the `max_step_cck` printing (a capture with a window at 57,884 prints no trigger line and at 57,885 prints it; an optional boot is read the same way), `min(ratio_F)` printed, the S >= 99 floor printed, the "pending his statement" line present on every tier 1 verdict, and an optional boot that stops before the run-end block at `t=60` is judged incomplete**. **Mutants** (each killed by a case): the one-sided clause made two-sided; `eff` threshold 99 -> 100 or 98; blocks of 7 or 9, cut at run boundaries only, or removed; the worst block replaced by the best or the first; `Hc` dropped (cycle statistics over all windows); `H` defined with `<= 100`; mean for median; the `tau` term dropped; the 10 and 20 swapped; favourable treated as tier 3; alignment by index; the warm-up skipped; V7 reading three fields instead of eight (one field dropped, per field: eight mutants); V8 reversed; `wk` bound 1,000 -> 0 or 100,000; the S/F roles read from the file name; the cut-tail rule off; the picocom strip off.

### 8.6 The second reader

`default_flip_rule_2.sh`: a shell wrapper around a **Perl** program (`Math::BigRat`, a core module) sharing no code with the Python script but the two grammar checkers it calls; it implements the same rule and must give the same verdict on every `--selftest` case (the script feeds each synthetic set through both) and on the real captures. Run by the run sheet's host command beside the first. At Gate 4 a blind re-run in a fresh clone (R0539's form: the committed tool and the copied captures, nothing else read) repeats it; the stated limit of R0539 (the session cannot commit) applies.

### 8.7 What each outcome means (pre-declared)

- **Tier 1:** the shipped image runs the cores and nothing is worse; **[rev 1.1: C2 - and Francesco has stated that picture and sound were as usual; until then it is "tier 1, pending his statement"]**; R-CORES-DEFAULT closes at the freeze; `r0543-gate3` merges to `main` (D3).
- **An adverse report of picture or sound** **[rev 1.1: C2]**: in his words, after the sitting, that the picture or the sound of an F boot (or of the write test) differed from usual: **a STOP with a finding**, not a tier and not a repeat; nothing merges, the default stays OFF on `main`, the previous image stays on the card, `gate-deep-investigation` (Fable) takes the finding only, R0543 does not freeze. It is not computed by the script, because no board check compares pixels or sound (R-C-OUTPUT).
- **Tier 2:** the numbers, the attribution and the layout-lottery reading go to Francesco; the session never accepts it. If he accepts, R0543 freezes with his words recorded and merges; if he refuses, the default stays OFF on `main` (nothing was merged) and the branch is evidence.
- **Tier 3 / STOP:** the session stops; `gate-deep-investigation` (Fable) for the finding only; the default stays OFF on `main`; the previous image stays on the card; R0543 does not freeze.
- **Undetermined:** not repeated; to Francesco.

### 8.8 Hazards (named)

1. **The CMake cache** (2.4): fresh directories; two witnesses per image.
2. **The layout lottery** (R0460: about 6.3 % between images of one source): it stays inside every cross-image figure; the prediction's margin (D7) is 11.6 points of a 34.8 % saving, against about 4 points a 6.3 % lottery moves it.
3. **No in-image control** on a shipped image: the benchmark bounds the total effect; K was the control (R0542).
4. **Windows with `ratio` above 100** are outside H by construction. For *Capricorn One* H is the 12 windows below 100 of R0540's capture of today's image (28 for *State of the Art*, 35 for *Workbench*; before the `pmu:`/`throttled` filter) [measured on R0540's captures].
5. **V7 samples every 5 s** and is far weaker than the hash stream; it is not a replacement for sitting (b), which read equal on C's code (H) over 12,610 lines. *Workbench* has never been compared S-against-cores (G0 4.3: Reference against today's image only); a V7 difference there would be a finding.
6. **No board check compares C's pixels or sound** (R-C-OUTPUT, Register): what Francesco sees and hears is recorded as his words **[rev 1.1: C2: and an adverse statement is a STOP with a finding, 8.7; the merge waits for the statement]**.
7. The write test exercises FatFs sector copies and `am_storage_writeback` on core 0 **while core 1 runs the worker**; no capture shows these together today.
8. **The tripwire is closed** (R-GNG-TRIPWIRE met at R0542); this sitting does not re-open it; the C image has no PMU bracket.

## 9. Acceptance criteria (Gate 4 closes them)

| # | criterion | evidence |
|---|---|---|
| A1 | the computed default: the 32-configuration matrix, the seven unchanged refusals, the witnesses, **[rev 1.1: C4]** the closed-world rule | `check_cores_default.sh` CD1-CD3, CD7 |
| A2 | seven of R0541's eight images equal the baseline; `ks` = C byte for byte; `-DAMINDS_SMP_CORES=OFF` = today's `ks` | `default_identity.sh`; R0541's amended script |
| A3 | the declared chain: F3, B11, B12, R8 pass; the pins | the checks, the runner |
| A4 | the boot-image check passes on C and `ks` and fails the doctored cases | CD6 |
| A5 | row (7d) passes, its mutants are killed, (7c) and rows (1)-(17) unchanged, R0542's `mutate_observation_7c.sh` still 8/8 | the check, `mutate_observation_7d.sh` |
| A6 | `verify` (Release), `check_reference_frozen.sh`, the frozen checks of 3.2 "not amended" | the commands |
| A7 | the Oracle at epsilon = 0 with cores ON on the three titles on the flip commit | `oracle_cores.sh` (R0541; Manifest 17.8) |
| A8 | the rule script's `--selftest`, its mutants, the second reader | the scripts |
| A9 | **the sitting (Francesco)**: V1-V8 hold; the tier (the worst of H and every block of the three titles) is 1, or 2 accepted by him; the write test PASS; **[rev 1.1: C2] and his statement that picture and sound were as usual** | `default_flip_rule.py` on `tests/target/`; `docs/gate4_board_sitting.md` (his words) |
| A10 | ADR-0082 ratified; the annotations applied; the register as decided | the ratification commit; Gate 5 |

## 10. The Gate 4 host validation list

`verify` (Release); `check_reference_frozen.sh`; `tests/check_cores_default.sh`, `check_smp_flip.sh`, `check_smp_release.sh`, `check_smp_barrier.sh`, `check_board_hash.sh`, `check_substrate_probe.sh`, `check_cores_structure.sh`, `check_component_observation.sh`, `check_cores_options.sh`; `default_identity.sh`; `mutate_default_flip.sh`, `mutate_observation_7c.sh` (8/8) and `mutate_observation_7d.sh`; `tools/check_rpi4_boot_image.sh` and `tools/check_rpi4_driver_syntax.sh` on the real images; `check_den_worker.sh` and `check_cores_board_structure.sh` on C's ELF; `default_flip_rule.py --selftest` and the second reader; **the Oracle with cores** (`releases/R0541_Denise_Core1/tests/host/oracle_cores.sh <build-dir> <work-dir>` on the flip commit, epsilon = 0 on *State of the Art*, *Capricorn One* and *Workbench 1.3*); **[rev 1.1: C1]** under A-Q2 = (b) the revived runners (`mutate_flip.sh`, `mutate_smp_bar.sh`, `mutate_smp.sh`) with their baselines and mutants, and R0537's annotation; under (a) the four stale runners once at the start and once at the end (7.2); and `check_cores_default.sh` CD7.

## 11. What this specification does not verify (stated)

- **Image C has not booted on the board** (hard rule: the board is Francesco's alone). The coverage argument is G0 3.2: C's cores code is instruction-identical to H's (lock, worker step and run, spin, hand-over, the assembly entry, the neutral wrapper) and, but for K's own wrapper, to K's; what is new is C's link and its combination with the real window. [measured at G0]
- **[rev 1.1: C1] The revivability of R0535's runner** (A-Q2 (b)) is [inferred]: Gate 2 reproduced the two-copy repair for R0539's and R0536's runners only.
- **[rev 1.1: C6 (a)] That the step returns of S and F are identical** is [inferred] from the code and from the measured equalities (41/41, 41/41, 37/37, 12/12), not proved by a separate test.
- **The prediction** (D7) rests on K's control being C's cost model and on the layout lottery being smaller than the margin; *Workbench* has no K measurement (R0537's 40.4 % Denise share against 35.7 % on *Capricorn One*, `NEXT_BENCH_SITTING.md`, is the inference).
- **`verify`, `check_reference_frozen.sh` and the Oracle were not run on the prototype** (a scratch tree; nothing under `src/machine`, `include/aminds` or `reference/` is touched by construction); Gate 3 runs them.
- **The run sheet** is Gate 3's (Italian); its wall times are estimates.
- **The exact line numbers** of the amended scripts are the prototype's; Gate 3 re-cuts them.
- **Pixels and sound** with cores: Francesco's eyes only. **[rev 1.1: C2: his statement is a condition of the merge, and an adverse one is a STOP with a finding.]**
- **MonkIsla's diskette name** for the optional boot, and whether he wants both optional boots on the card at once, are the run sheet's questions.

## 12. The run sheet (Gate 3; Italian; a section of `NEXT_BENCH_SITTING.md`, newest on top, as R0542's)

Content, not text (Gate 3 writes it, in plain Italian for a non-developer, as the earlier sheets): the title and date; "FATTA il ..." line after the sitting; the one-paragraph purpose (does the shipped image, now with the cores on, run as fast as the prediction and nothing worse); the wiring as always (Pico GP0 -> GPIO15, common grounds, RX of the adapter on GPIO14, tastiera sul Pico); the card (`/aminds/disks/` with only the boot's diskette, the others in `parcheggio`; `wbtest.adf` = a copy of `~/Amiga_Floppy/r0531_test.adf`, sha256 `a450c571...`); **the table of nine kernels** (path, bytes, sha256, banner) filled from `bench_images_r0543.txt`; the capture commands (`cat | tee`, or picocom as on 2026-10-12, both allowed; D1 and the cut-tail rule restated in two sentences); the cold-boot procedure (power off, 5 s, on); the order of boots 1-8 and the two optional, each with its **stop at the `t=` label** (180, 205, 200, 255, 60, 60, 60) and the copy of the card's file after boots 7 and 8; "non toccare niente" (mouse, keyboard); **what is normal** (banner with ` smp-cores=on`, one `[SMP]` line, `wk=<number rising>/2/1` against `3/2/1` on the S images, no `cores:` block, the F boots run in real time); **what stops the sitting** (a `FATAL`, `WARNING` or `[FAIL]`, a hang, an empty capture or one ending after `[BOOT] 3`, a missing `[SMP]` line, a `wk` that does not move on an F boot: stop and tell, do not repeat); **what is repeated** (only on the session's indication: capture damage, wrong disk or kernel, `throttled` non-zero); what Francesco tells afterwards (the captures are in `logs/`, `cat` or picocom, the firmware in his own words, whether Workbench reached the desktop in boot 8, and **[rev 1.1: C2] whether picture and sound were as usual: this answer is asked in so many words and the merge waits for it; an answer that something differed is a STOP with a finding**); a standing sentence **[rev 1.1: N3]** "cartella nuova con un nome nuovo; leggere i due segni (`R0542 cores: ON` e ` smp-cores=on`)" in the sheet and in the build notes; the host commands the session then runs (the grammar checkers, `default_flip_rule.py` and `default_flip_rule_2.sh`, `adf_tools.py walk` on the two card copies); the pass rule restated in words with the prediction (D7); about 45 minutes.
