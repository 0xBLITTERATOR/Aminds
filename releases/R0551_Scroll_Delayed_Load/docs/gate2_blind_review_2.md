# R0551: Gate 2 Architecture Review, attempt 2 (blind), of ADR-0037 Amendment A1 (revision 2), `specs/scroll_delayed_load.md` (revision 2) and the Gate 1 revision's evidence

**Recommended verdict: PASS WITH CONDITIONS.** Two kinds of condition. One finding is BLOCKING for the ratification sheet only (B5, text, §6.4): it must be fixed before `docs/domande_ratifica.md` goes to Francesco. Gate 3 design is not blocked. The other conditions are bounded and non-blocking (C13-C20). Gate 3 must carry them.

- **What holds.**
  - I reproduced the revision's discharge of C1-C4 with my own builds and runs.
  - The model is unchanged and its shape is confirmed by the thirty photographs.
  - The rule of removal and "lost" is now one rule, the same everywhere, and the instrument implements it.
  - The three titles read exactly as claimed.
  - The layout figures are the compiler's own.
- **What must be fixed before ratification (B5).** How the offset evidence is summarised for D1 and D5-A1 does not match the numbers. One citation does not carry its claim.
  - *"hilo fits better with each step of offset up to 6"* is contradicted by the cited scores, which do not rise step by step.
  - I ran the "6 + 2 periods" knob on hilo myself, and the OCS photograph rejects it. The overscan residual is therefore **not** "the offset's excess over 6" that C-DN10 would have to answer. It is a relative timing, a half colour clock, between the BPLCON1 write and the load compare.
  - The sheet tells Francesco the opposite: *"più offset, meglio"*, *"chiederebbero circa 8"*, *"spostare di un colour clock"*.
  - None of this changes D1's recommendation, which my runs strengthen. It changes what he is told and what is registered.
- **No third Gate 2 attempt is needed** if B5 and C12 are discharged as written. They are text-only, and the orchestrating session can check them by diff.
- The approval is Francesco's. This is a recommendation.

**Model and effort.** This review ran on **Opus 5.5** (`claude-opus-5-5`), the `gate-architecture-review` subagent, by Francesco's decision "R0551: ... Q5 a ..." (Gates 2 and 3 on Opus; `R0551_Scroll_Delayed_Load.md:8`). That decision was made once at Gate 0; this is not a deviation. The effort is **high, not Max**. I read the settings actually in force: `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`; the worktree's `.claude/settings.json` holds `permissions` and `additionalDirectories` only (no model, no effort). The Machine Timing override does not apply. No fallback was observed. Gate 0's escalation finding is not re-litigated.

**Tree and posture.** Worktree `/home/francesco/projects/r0551-wt`, branch `r0551-gate0`, HEAD `bbdd1308`. Nothing in `src/`, `include/`, `reference/`, `tests/`, `tools/` or `docs/adr/` differs from `da528858` (the commit's own statement, consistent with its stat). I edited nothing except this file and committed nothing. All my work is in `/home/francesco/aminds-build/r0551-gate2b/` (TMPDIR there), with -j3.
- **Builds of my own:**
  - `tree/`: a local clone of the repository at `da528858`, plus the Gate 1 revision's hooks (the diff of `r0551-gate1rev/tree`, two files, 16 lines) and the committed `docs/gate1_scratch/dl.inc`, copied into both trees.
  - `basetree/`: a clean clone at `da528858`.
  - Both are Release builds of `refexport_new`, `refexport` and `aminds_machine`. My `scen` and `scen_base` are compiled from the committed `scen.c`.
- **Disclosed side effects:**
  - I extracted the pinned vAmigaTS files from Gate 0's partial clone with `git show` under `GIT_NO_LAZY_FETCH=1`, so nothing was fetched and the clone is unchanged. The files: `hilo_A500_OCS.JPG`, `hilo.adf`, and `overscan1-4.adf` with their `_A500_ECS.JPG`. They sit in my scratch (`ph/`, `vadf/`), are AGPL, are read only and are outside the tree. The JPEG's sha256 equals the one Gate 1 read: `3d4f3d0a…c885`.
  - After my title runs had finished, I added two env-gated mutants (`DL_MUT=20`, `21`) to **my scratch copy** of `dl.inc`. The defaults are unchanged: the 29-case table was re-run after the edit and is identical.
- The ROM and the title ADFs were read in place.

**Sequence.** As attempt 1 did, this review runs before Francesco's answers to `docs/domande_ratifica.md`. That order is what lets B5 reach him with the sheet.

## 1. What is genuinely new (unchanged from attempt 1, plus what the revision adds)

Attempt 1's section 1 stands: a queue of pending loads in Denise; BPLCON1 moving load timing instead of an output tap; independent parities; no delay line after the load (and the HIRES-switch consequence); the first Reference correction resting on third-party photographs; a correction carried in three struct layouts. The revision adds:
1. **One rule of loss:** a load for parity P drops every older entry still pending for P. This rule is new state behaviour, outside the photographed region.
2. **A derived stale cut at 68**, replacing 128.
3. **A layout decision:** the machine's `den_hist[6]` is replaced in place by a 48-byte member. This is the first time a ratified Denise field is retired from the machine while kept dead in the Reference (`R-DNHIST-REF`).

## 2. The Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4), and §28.5/§31.4 for the Reference: held.**
  - The rule is evaluated per period at a fixed point of the step and reads only Denise's state and the recorded registers.
  - Reference == machine on all 12,000 *Capricorn One* fields in my re-run.
  - The new state replaces a field that the barrier hash already excludes, because the Denise struct is excluded whole.
- **Historical Fidelity: favours A1, and now on the OCS photograph too.** My reproduction confirms that the overscan series show the model's moving, fading anomaly and not the tap's fixed repeat, and that hilo prefers offset 6 to offset 0. A systematic residual of two periods remains on overscan1-4. B5 is about where that residual is placed, not about whether A1 is right.
- **Architectural Correctness: one mechanism.** The declared inventions are the overflow rule, the stale cut and the depth. Missing from that list: the new drop-older rule (N14).
- **Performance:** the estimate is now in A1.6, and its citations check (`R0542 .../gate4_board_sittings.md:12, 96-97, 114`). It remains an estimate; Gate 4 measures it.
- **Maintainability:** no dead state in the machine. The fate of `den_sr_left` is not stated (N18).
- **Reproducibility:** the instrument and the scripts reproduce every number I re-ran (section 5).

## 3. Boundaries

| boundary | touched? | how (revision 2) |
|---|---|---|
| Layer Responsibility §14.2 | no | Denise's pixel engine only. |
| No Leakage §14.3 | no | Inputs are the existing landings and BPLCON1/BPLCON0 writes, through the record. |
| HAL §14.4 | **no (was: yes, unplanned)** | Layout (a): `sizeof(am_denise_t)` and `sizeof(am_machine_t)` are unchanged OFF and ON (my compile, section 5), so `src/hal/rpi4/main.c:239,242`, `mmu.h`, CD4 and the recipe's list stay. **Verified for D1 (a) only** (N15). |
| State Ownership §15.6 | yes, new state, owner named | The queue and per-parity counts are written by `den_load_words` and the step. **Both run on core 1 in the cores layout:** `den_load_words` is reached only from the replay (`src/machine/am_denise.c:2074`, `:2109`), and core 0 writes only at init and reset. The ON offset is 152, inside the private image, before cell D at 8,192 (ADR-0080 D3.3 (2)). |
| Component Isolation §16.2 | no | |
| No Hidden Coupling §16.3 | named | Both couplings attempt 1 found are declared: the quiet predicate gains "no word pending"; BPLCON0's HIRES now acts at the output (Class 1, M11). |
| Barrier contract §17.3 | no | A pending entry crosses hpos 0 as state (T-ACROSS-HPOS0, measured; a state test owed at Gate 3). |
| ADR-0080 / -0066 / -0053 / -0042 / -0054 | text | The Amends table now carries ADR-0080 D3.1/D3.3 with layout (a) (`adr_0037_a1.md:103`). Adequate. |

## 4. A new ADR, or an amendment?

**No new ADR; Amendment A1 to ADR-0037 remains the right instrument.** Attempt 1's reasons stand (§4 there). The revision's additions (one rule, the stale cut, the layout decision) re-decide D3 and D10 content that ADR-0037 owns, and ADR-0080's layout only by the in-place replacement its own D3.3 allows. No new component, interface, process or cell appears. The Reference correction follows ADR-0023 A1's procedure without an ADR of its own (the R0531 and R0549 precedent).

## 5. What I checked, and how

| check | result |
|---|---|
| `docs/sources/verify_quotes_gate1.sh` | **157 checks, ALL PASS**, exit 0. |
| My `tree/` against Gate 1's scratch | All committed `gate1_scratch/` scripts equal Gate 1's working copies except `lay.c`, which has no working copy at that path; I compiled my own probe instead. The hook diff is the 16 lines Gate 1 states. |
| **The three titles, re-run with my own build of the revised instrument** (`DL_PHI=6`) against `golden/` | *Capricorn One*: **804 of 12,000 differ, first 3,673, last 4,689, 16 stretches, column 0 (frame hash) only**. END `26f31b66fe4dd40a`, machine and Reference alike. **Reference == machine on 12,000 of 12,000.** *State of the Art*: **0 of 12,800**, END `a24f1cbf52f4a301`. *Workbench 1.3*: **0 of 6,000**, END `e1ce9bfd845c532c`. All as claimed (`gate1_evidence/titles_rev.txt`). |
| The 29-case table (`mutrun2.py cases`, my `scen` and `scen_base`) | **Byte-identical to `gate1_evidence/cases_rev.txt`**, including model == Python on all 29 and the 20/9 split of M10. |
| The mutant table (`mutrun2.py mutants`) | **Byte-identical to `mutants_rev.txt`.** |
| T-SWEEP (`fuzz2.py`, seed 551) | general **0/400**, two writers **0/400**; with M13 (draft 1's reading): **77/400** and **17/400**. As claimed (`sweep_rev.txt`). |
| **My own mutants** (cases and both sweeps) | (i) **stale cut 67** (an entry may not load at age 68): **not killed** by any of the 29 cases or by the 800 sweep cases (N13). (ii) Stale cut 69: not killed, and **equivalent**, because loads fall only at even ages. (iii) "A load drops older entries for both parities": killed by T-OVERFLOW (sweeps 40/139). (iv) "A load drops only the next-older entry": **not killed by any case**, killed by the sweeps (1/400, 24/400) (N14). |
| Head-only removal against removal anywhere | **Equivalent under the rule, by argument, not only by the sweep.** A dead entry j had each parity cleared by a load of j or of a younger k, and that load cleared every older entry's same parity. So no dead entry stands behind a pending one. Ages are monotone along the queue, so the stale set is a prefix. |
| "A single writer never needs more than three" (`adr_0037_a1.md:33, 41`) | `dlmodel.py` with depth 3 against depth 12, 3,000 random single-Copper lines (events at least 4 colour clocks apart) and 3,000 CPU-like lines (at least 8): **0 differ**. The claim holds where tested. |
| **Layout, my own probe** (my header copy with `uint64_t den_hist[6]` replaced by a 48-byte `am_den_dl_t`) | Today and (a) alike: OFF `sizeof(am_denise_t)` **15,744**, `sizeof(am_machine_t)` **1,486,032**, field at 152, size 48, last own field ending at 15,740. ON: **1,892,992** and **5,060,736**, field at 152, cell D at 8,192, R at 8,320, A at 8,448, ring at 8,832. **Equals `layout_figures.txt`.** `main.c:239/242` assert exactly these. |
| **hilo (OCS), photograph decoded myself** (`jpgy.py` on the pinned JPEG: PGM byte-identical to Gate 1's) **and six machines run by me** | Photograph top gaps **(343.0, 352.4) = 9.4** and **(346.6, 352.4) = 5.8**. Today = offset 0: (345, 352) = 7, row 2 below the detector. Offset 4: 9 and 5. **Offset 6: 10 and 6.** End/gap error sums (top; bottom): today 14.5/8.2; 19.5/10.8. Offset 4: 6.5/1.2; 11.5/10.8. **Offset 6: 3.5/0.8; 8.5/10.8.** All equal `hilo_features.txt`. **New: "6 + 2 periods" (`DL_EXTRA=2`, Gate 1's own knob) on hilo gives gaps 11 and 7, a gap error of 2.8 against offset 6's 0.8. After recalibrating its pure rows, its end errors equal offset 6's** (its ends are offset 6's plus 2). `DL_EXTRA=4`: gaps 12 and 8. **hilo's gap widths, which need no calibration, are best between offsets 4 and 6 and worse at +2** (B5). |
| **overscan1-4, photographs decoded myself** (PGMs byte-identical to Gate 1's) **and base / model / e2 run by me** | Machine anomaly sequences **identical to `overscan_counts_rev.txt`**. Counts: base 15/15/15/15, model **12/8/4/0**, e2 **13/9/5/1**. Photograph bands by `osc.band_clusters`: overscan1 14 (12 in line and 2 wrapped at the edge). **The 13th in-line band (k = 14, column 962.0) is a one-row detection** (row 326, `minrows=1`): real but weak. overscan2 9 D (plus one L at row 350, not counted). overscan3 5 in line (plus 1 wrapped and 1 L). overscan4 1. **The readings carry the claims.** The robust observable is the **wrap index** (which step k first falls in line), not the "x <= 447" criterion, which the photograph count applies by wrap and not by position (N19). |
| hilo's bottom group, per row (from `hilo_features.txt`'s numbers) | End errors, model: **0, 0, 0, 3.8, 3.9, 0.6, 0.1, 0.1**. Today: **0, 0, 4.0, 9.8, 4.9, 0.6, 0.1, 0.1**. Top group, model within 1.0 everywhere, today up to 4.0. The bottom-group gap of 10.8 hires px is drawn by no offset (B5). |
| ON placement against ADR-0080 D3.3 | See section 3: the field stays at 152, in the private image, written on core 1. |
| R0541's field-count check | At `tests/check_denise_process_structure.sh:155-204` (OFF) and its ON block ending at `:395`, as D7-A1 says. |
| Prefix-pin citations for the Reference's `den_hist` | `tests/machine/test_denise_collisions.c:1296-1297` pins `offsetof(am_chipset_t, den_hist)`. **`test_timing_master_clock.c` does not:** it links `aminds_machine` (`CMakeLists.txt:1129`) and pins up to `offsetof(am_chipset_t, clxdat)` (`:920-921`) (B5 (c)). |
| Cost-estimate citations (C8) | `R0542 .../gate4_board_sittings.md:12` (T_P 77,609-80,625), `:96-97, :114` (46,724-47,194), `:13/:136` (R-GNG-TRIPWIRE MET, CLOSED). `am_denise.c:1090-1094` (R0484, -5.7 % / -5.0 %). **All carry their claims.** |
| `docs/q_domande.md` "Q2 estesa" | Present, with his "a" verbatim and the OCS-over-ECS weighting in the option text he accepted. |

## 6. Findings

### The discharge of C1-C11, condition by condition

| # | verdict | notes |
|---|---|---|
| C1 | **Discharged in substance.** All thirty photographs were read. Every reading I re-ran reproduces. "The model held" is honest for the model's **shape**: the increase series' moving, fading anomaly and the decrease staircase are the model's, and the tap is wrong in kind. | The interpretation of the residual is wrong (B5). The robustness wording needs a fix (N19). |
| C2 | **Discharged**, except in one place. | C-DN7's annotated text keeps an unnarrowed "The displayed picture is the same for a constant delay" (N16). D1's text has defects (B5). |
| C3 | **Discharged.** One rule, word for word, in R2 (`specs:30, 37, 40`), D2-A1 (`adr:39`), C-DN11 (`adr:63`), the register text (`adr:109`) and both instruments (`dl.inc` drop loop, `dlmodel.py`). The loop does not stop at the first match. T-LOST, T-REMOVE and M13 are present; T-SWEEP has a two-writer generator. **The titles do not move: re-run by me.** | Stale boundary unpinned (N13). The rule's grade is undeclared (N14). |
| C4 | **Discharged: (a).** My compile equals the figures. The ON placement is correct and core 1 is the only writer. The R0541 check location is right. | A citation does not carry its claim (B5 (c)). D1 (b) is unverified (N15). `den_sr_left` (N18). |
| C5 | Discharged, except D5-A1's account of the photographs (B5). The WinUAE wording and the three-word reason are fixed. | Units (N20). |
| C6 | **Discharged.** 68 = 36 + 32. The ADR and the spec are equal. T-STALE and M12 are present. | The boundary is unpinned, and the "missed twice" wording holds in lores only (N13). |
| C7 | Discharged (`R-DNHIST-REF`, owner and trigger). | Its trigger text repeats the wrong citation (B5 (c)). |
| C8 | **Discharged**; citations verified. | |
| C9 | Discharged in spec 8.1/8.2 (R4 `t=205`, at least 4,700 `[BH]`, compared range covering 3,673-4,689, else NOT READ). | The Italian draft contradicts it in one line (N17). |
| C10 | Discharged as stated: measured where the instrument can show it; T-QUIET/M-QUIET, T-RESET-MID/M-RESET and M-HIST owed by Gate 3. | |
| C11 | Discharged: sha256 values recorded, the instrument caveat in the spec header, OCS triggers, the node0088 reading as a reading, the threshold. | |

### B5 - BLOCKING for the ratification sheet (text; §6.4; no decision changes). The offset evidence is summarised in a way its numbers do not support, and one citation does not carry its claim.

**(a) The overscan residual is placed in the wrong convention, and the "more offset is better" narrative is contradicted by the OCS photograph.**

- **What the documents say:**
  - D5-A1: *"hilo (OCS) fits better with each step of offset up to 6 ... So: the photographs would take a little more than 6; the model keeps 6; the residual is declared (it is a question about C-DN10's 6 ...)"* (`adr_0037_a1.md:48`).
  - C-DN10's note: *"the thirty-photograph readings would take an offset a little above 6 ...; that is this convention's own trigger"* (`:62`).
  - C-DN11's trigger: *"of the offset's excess over 6"* (`:63`, `:109`).
  - A1.4: *"A load offset above 6 (about 8 ...)"* (`:76`).
  - `gate1_photographs.md` §5 item 2: *"`hilo` fits better with each step up to 6"*.
  - The extended record, §4.1 item 2 and §5 item 1.
  - Spec §9 (`:286`, `:290`): *"the offset's excess over 6 (the overscan increase series fit about 8)"*.
  - The sheet: *"le foto della lineetta chiederebbero un ritardo di carico un po' maggiore di 6 periodi (circa 8 ...): non lo adotto, perché 6 è il massimo compatibile con la latenza già ratificata"* (`domande_ratifica.md:15`) and, on hilo, *"Più offset, meglio."* (`:32`).
- **What the numbers say:**
  1. **"Each step" is false in the cited table.** Top end errors for offsets 0, 2, 3, 4, 5, 6 are 14.5, 10.5, 12.5, 6.5, 8.5, 3.5 (`hilo_features.txt`). The extended record itself says "not strictly step by step" (§4.4). The ADR, `gate1_photographs.md` and the sheet drop that qualification.
  2. **hilo rejects the "+2" hypothesis.** I ran Gate 1's own knob (`DL_EXTRA=2`) on the OCS disk.
     - Gap widths, which need no calibration: 11 and 7 against the photograph's 9.4 and 5.8; error 2.8 against offset 6's 0.8. `DL_EXTRA=4` is worse still: 12 and 8.
     - The end errors, once recalibrated on e2's own pure rows, equal offset 6's: e2 is offset 6 shifted by 2.
     - So the OCS photograph, which his own "a" weighs above the ECS ones, places the load and pixel relative to the BPLCON0 write **at 4-6, not above 6**.
     - "The photographs would take a little more than 6" generalises from the ECS overscan series and is contradicted by the one OCS photograph that discriminates.
  3. **What the overscan residual is, then.**
     - The overscan wrap index measures when the BPLCON1 write lands **relative to** the load compare. Placing the decision 2 periods later relative to the write (e2) is algebraically the same, for which word takes which delay, as **the BPLCON1 write acting 2 periods (half a colour clock) earlier** with the data unmoved. Both select words by t <= L + 8 + 2d.
     - The second form leaves hilo exactly at the model's fit, because hilo writes no BPLCON1, and reproduces 13/9/5/1. I derived this from e2's measured sequences; I did not build it separately.
     - It is also the scale of Gate 1's own unexplained residuals: timing1's partial gap at N = 6 and the half-colour-clock alternation between lines.
     - So the residual belongs to **when a BPLCON1 write takes effect against the compare**. C-DN1's BPLCON1 clause governs that, and this amendment rewrites it. It does not belong to C-DN10's latency.
     - This is a reading consistent with three measurements, not a finding of mechanism, and it should be registered as such.
  4. **"Un colour clock" is wrong by a factor of two.** "8 instead of 6" is 2 periods, and a colour clock is 4 periods (the sheet itself says "6 periodi = un colour clock e mezzo", `:35`). See A1.4's *"moves ... by a colour clock"* (`adr:76`) and the sheet's *"spostare di un colour clock tutta l'immagine"* (`:29`).

**(b) hilo is summarised for D1 by its top group only, and its unexplained part is left out.**

- D1-A1 (`adr:32`) and the sheet (`:32`) say *"the staircase's ends within one hires pixel against up to four"* / *"La fine dei gradini è entro 1 punto hires ... fino a 4 col codice di oggi"*. That is true of the top group (lores to hires) only.
- In the bottom group the model is off by up to **3.9** hires pixels and today's code by up to **9.8**. That still favours (a).
- The photograph's **bottom-group gap of 10.8 hires pixels, which no offset draws**, appears in the extended record (§4.4) and in spec §9, but not in D1-A1 and not in the sheet.
- The sheet also says *"La foto OCS dice che è giusto così"* (`:35`). One hypothesis-grade photograph, with a declared part neither choice draws, says that (a) is **closer**, not that it is right.

**(c) A citation that does not carry its claim.** D7-A1 (`adr:54`), `R-DNHIST-REF`'s owner and trigger (`adr:107`) and `layout_figures.txt:27` cite `test_timing_master_clock.c` as pinning the Reference's prefix up to `offsetof(am_chipset_t, den_hist)`.
- It does not: it links `aminds_machine` and pins up to `clxdat` (`tests/machine/test_timing_master_clock.c:920-921`, `CMakeLists.txt:1129`).
- The claim stands on `test_denise_collisions.c:1297` alone.

**Why this blocks the sheet and not the architecture.** Every decision survives:
- D1 (a) is supported by both hilo and overscan against (b).
- The model's numbers, tests and titles do not move.

But Francesco would ratify a C-DN10 note and a C-DN11 trigger that point the next investigation at the wrong convention, after being told that every photograph pushes beyond 6. Under §6.4, a ratified text must not say what its evidence does not.

**Required (C12):**
1. **D5-A1, `gate1_photographs.md` §5 item 2, extended §4.1 item 2 and §5 item 1, spec §9.** Replace "fits better with each step" with the scores. State that hilo's gap widths are best at 4-6 and worse at +2 (this review's run, or Gate 1 re-running `DL_EXTRA=2` on hilo and recording it in `hilo_features.txt`).
2. **The residual's wording and register home.** Replace "the offset's excess over 6" with "**the BPLCON1 write against the load compare: about 2 periods (half a colour clock) on overscan1-4 (ECS); not a global load offset, which hilo (OCS) rejects; consistent with timing1's partial N = 6 and the line alternation**". Register it under C-DN11 (with C-DN1's BPLCON1 clause), not as C-DN10's note. Drop or recast A1.4's "load offset above 6" alternative accordingly.
3. **"A colour clock" becomes "half a colour clock"** (`adr:76`, sheet `:29`).
4. **D1-A1 and sheet D1: give both hilo groups.** Top: within 1 against up to 4. Bottom: up to 3.9 against up to 9.8. Add the bottom-group gap that no choice draws. Replace "dice che è giusto così" with "è più vicina a (a) che a oggi" (or equivalent). Replace "Più offset, meglio" with the actual finding: best around 6, worse beyond.
5. **Remove the `test_timing_master_clock.c` citation** in the three places.

### Non-blocking findings (N13-N20)

- **N13. The stale cut's boundary is not pinned, and one wording is ambiguous.**
  - A mutant that drops an entry before it can load at age 68 (`DL_STALE=67`) survives all 29 cases and all 800 sweep cases.
  - A load at exactly 68 is reachable: lores, d = 15 at age 68 after a miss at 36, for example by a write of 14 landing at age 36 and of 15 soon after.
  - R2 (`specs:37`) and C-DN11 (`adr:63`) are precise ("at the end of the period in which its age is 68"). The register text (`adr:109`) says "dropped at age 68", which two implementers can read differently.
  - The derivation's "has missed twice" is true in lores. In hires (W = 16) an entry can get up to four chances before 68.
  - **Required:** add **T-STALE-EDGE** (a word that loads at exactly 68 shows), and add mutant **M12b** (a cut at 67). Align the register text. Qualify the derivation by resolution.
- **N14. The drop-older rule is not declared among C-DN11's inventions, and one variant escapes the cases.**
  - C-DN11 lists "the overflow rule, the stale cut at 68, the queue depth". The rule that a load drops older pending entries of its parity rests on no photograph. The extended record says only that the photographs do not speak against it.
  - It bites only for landings that are not exactly one word apart while BPLCON1 changes, that is Copper or CPU-written BPL1DAT. DMA cadence lands W apart, where both readings coincide.
  - Attempt 1 offered it as "the one-holding-register reading both emulators share". If that is its ground, Gate 1 should cite the emulator lines it actually read. Otherwise, list it as an invention with C-DN11's trigger.
  - The variant "a load drops only the next-older entry" is killed only by T-SWEEP. List it in the mutant table, or add a three-entry case.
- **N15. D1 (b)'s state and layout were not computed.**
  - Under (b) the word loads at the landing and **a 6-period delay line after the load stays**: the instrument's `hist >> (6 - phi)`. The state is therefore the queue **plus** a delay line.
  - The 48-byte member (3 bytes of padding) and the OFF struct's 4 bytes of slack were verified for (a) only.
  - The sheet calls (b) *"Il cambio più piccolo"* (`:37`), which is true for the goldens and not for the state, and asks him to ratify *"nessun file HAL"* (`:67`) without saying the claim is (a)'s.
  - **Required with the sheet:** one sentence under (b) saying that its state and layout would be recomputed and that Gate 1 re-drafts, as attempt 1 already said.
- **N16. C-DN7's annotation keeps the unnarrowed identity.** *"The displayed picture is the same for a constant delay"* (`adr:61`). Add "under D1-A1's conditions". T-MIDWORD's two landings 3 colour clocks apart show that condition (iii) is sufficient, not necessary, which is worth one clause.
- **N17. The Italian Parte R draft contradicts R4's stop.** The kernel list says *"R4 ... t=205 (almeno 4.700 righe [BH])"*, but "Che cosa guardare" says, for R4 and R5 alike, *"Lasciali andare fino a 3.100 righe [BH] oppure a t=205"* (`specs/scroll_delayed_load.md:265`). Following that line, he would produce an R4 capture that row 3 declares NOT READ. Fix the draft now. Gate 3's run sheet must carry the split: R4 to `t=205`, R5 to 3,100 lines or `t=205`.
- **N18. `den_sr_left`'s fate in the machine is not stated.** The state now has `left[2]` inside the new member, while the field count "stays 53". So either `den_sr_left` stays and is written (as the instrument does: `max(left[0], left[1])`), or it becomes dead. That matters for check (16)'s writer sets and `check_denise_structure.sh:814-822`. D7-A1 should say which. If dead, it needs a register row like `R-DNHIST-REF`, or it should be retired in place inside the 48 bytes.
- **N19. The overscan count's stated criterion is not the one applied to the photograph.**
  - The table says "lores x at most 447". The photograph's wrapped k = 1, 2 sit at calibrated 444.0 and 444.9, inside that limit, and are excluded as "at the edge".
  - The comparison actually made is **in-line (unwrapped) anomalies**, that is the wrap index, which needs no absolute calibration and is the robust observable. Say so.
  - The 13th in-line overscan1 band is a one-row detection; say so.
- **N20. Units.** *"a 68000 `MOVE.W Dn,(An)` takes 8"* (`adr:33`, `specs:17`) should be 8 CPU clocks = 4 colour clocks. Also, the Reference's equality on the thirty photographed frames is inferred (extended §2), not compared. That is fine, but A1.7's "both trees change identically" should cite the titles and the five timing frames as the measured basis.

## 7. Conditions, in one place

| # | condition | blocking | goes to Francesco |
|---|---|---|---|
| C12 | B5: the offset evidence re-stated (hilo's scores, +2 rejected by hilo, the residual registered as BPLCON1-write timing under C-DN11 not C-DN10, "half a colour clock"); hilo's two groups and its unexplained gap in D1-A1 and the sheet; the wrong citation removed | **yes, before the sheet goes to him** (text only; checkable by diff; no third Gate 2 attempt) | **yes**: the corrected D1 text |
| C13 | N13: T-STALE-EDGE, M12b (cut at 67), the register text aligned, the lores-only wording | no (Gate 3's tests) | no |
| C14 | N14: the drop-older rule's grade declared in C-DN11 (invention, or a cited emulator reading); the next-older variant listed or a case added | no | with the sheet (C-DN11's text) |
| C15 | N15: one sentence under D1 (b) on its state and layout | no | **yes**, with the sheet |
| C16 | N16: C-DN7 narrowed | no | no |
| C17 | N17: the Parte R draft's R4/R5 stop line fixed; Gate 3's run sheet carries it | no (must be in the run sheet) | with the run sheet |
| C18 | N18: `den_sr_left`'s fate in D7-A1 | no (Gate 3 must not decide it silently) | no |
| C19 | N19: the overscan comparison described as the wrap index; the one-row band disclosed | no | no |
| C20 | N20: units; A1.7's measured basis | no | no |

Attempt 1's C10 items owed by Gate 3 still stand: T-QUIET/M-QUIET, T-RESET-MID/M-RESET, M-HIST, the state test across hpos 0, the structure checks and the kills on the real code. So do C8's Gate 4 measurement and C9's R4 range.

## 8. Effect on Francesco's decisions

| decision | effect of this review |
|---|---|
| **Q2 (a), extended "a"** | No change. The readings were made and reproduce. The OCS weighting he accepted is what B5 applies. |
| **D1** | **Recommendation (a) holds, and my runs strengthen it**: hilo (OCS) is best at 4-6 and worst at 0; overscan prefers more than 0. **The text must change before he reads it** (C12, C15): no "più offset, meglio", no "circa 8 ... C-DN10", "mezzo colour clock", both hilo groups, the unexplained bottom gap, and (b)'s state caveat. |
| **D2 (a)** | No change. 8 of 8 `simple` photographs; simple0's measured restart (16 of 16 within 1.5 against 8 of 16) is consistent with the numbers. |
| **D3 (a)** | No change. |
| **Ratification line** | Wait for C12 (and C14, C15 in the same sheet). After that, no further Gate 2 attempt is needed. The orchestrating session checks C12 by diff before presenting the sheet. |
| **Q6-Q8** | No change. C17 fixes one line of the Italian draft. |

## 9. Verdict

**PASS WITH CONDITIONS, recommended for Francesco's approval. C12 must be discharged before the ratification sheet is presented to him; C13-C20 are carried by Gate 3 and the sheet.**
- **The discharge of attempt 1's blocking conditions holds**, verified rather than read:
  - the readings (C1) reproduce from the pinned photographs;
  - the identity is narrowed and both classes are declared, with measured cases and M11 (C2);
  - the rule is one rule in every text and in the instrument; its two forms are equivalent by argument; the titles read 0 / 0 / 804 again on my build, with Reference == machine (C3);
  - the layout figures are the compiler's, no HAL file moves, and the ON placement is core 1's own region (C4).
- **The architecture stands as in attempt 1.** The amendment route, base-plus-patch and the tests-first plan are unchanged.
- **What does not yet stand is one paragraph of evidence and its register home.** The overscan residual is a half-colour-clock question about the BPLCON1 write. The documents call it C-DN10's offset, and the one OCS photograph, which I tested at +2, says otherwise. The sheet tells Francesco the opposite of what that photograph shows. Fix the text (C12). The model, the decisions and Gate 3's bounds do not move.
