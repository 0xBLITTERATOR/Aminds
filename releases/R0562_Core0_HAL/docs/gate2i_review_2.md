# R0562 instrument (core 0 probe), Gate 2 review, attempt 2

Model: Sonnet 5.5 (`claude-sonnet-5-5`). Worktree `/home/francesco/aminds-build/r0562-wt`, branch `r0562-gate0`, head 053067cb. Read-only; nothing committed. Run (nice 19, scratch in `/home/francesco/aminds-build/r0562-g2i2-scratch/`, deleted after): `r0562_map.py --selftest` (ALL PASS), `check_r0562_instrument.sh` (ALL RULES HOLD, P1-P9, P3c-P3e), `check_component_observation.sh` (rows pass, unedited), the declared patch's pin and reverse-apply.

**Verdict: PASS** (0 BLOCKING, 7 non-blocking). The board run still waits for his ratification of A4, as the draft says.

## 1. Attempt 1's findings, checked against the tree

| # | attempt-1 finding | status | evidence |
|---|---|---|---|
| 1 | BLOCKING, no vehicle | **Resolved.** Amendment A4 is drafted (`docs/adr_0085_a4_probe_draft.md`), mirrors A3, asks his ratification, board run waits. The B12 edit and both `src/machine` hooks are gone: `git diff origin/main...HEAD -- src/machine include reference tests/check_smp_barrier.sh` is empty. | draft:5-11, 44-53; `core0_probe.c` has no digest hooks |
| 2 | BLOCKING, clean nests in `bound` | **Resolved.** Code confirms: `ks_boundary` publishes under `g_fc_active` (`main.c:2928-2938`), bracketed as `bound` at `guest.c:1093-1098`; the field hook's publication returns at `am_fb_rpi4.c:1422` when `nclosing == 0`. Reader default is `bound`, with `bf_x` and `[PLACEMENT]`. | spec:43, `r0562_map.py:101-110,171-173` |
| 3 | identity; `check_component_observation.sh` | **Resolved.** Passes unedited. Identity re-proved (below, item 3). | |
| 4a | inline `am_bus_present` | Resolved: `inl` column, bias stated. | reader:113-115, 170 |
| 4b | stale line numbers | Resolved: I checked `guest.c` 965-970, 1074-1079, 1093-1098, 1190-1195, `main.c` 1536/1569, `CMakeLists.txt:1082`; all match. | |
| 4c | `cck` band | Resolved as a `work` vs S1 `O_P` check at 5 %, labelled a proposal; S1 values 98,841 / 100,088 / 91,151 re-read in `s1_map_reading.txt`. | spec:85 |
| 5 | N6 fallback | Resolved, pre-declared, with selftest cases. | spec:105, reader:182-188 |
| 6 | drop hooks | Resolved (see 1). | |
| 7 | proposals unlabelled; band overriding far median | Resolved in the main (see N3 for the residue). Selftest has the median 3,000 / p25 1,999 case. | spec:88, reader:122-132 |
| 8a/8b | garbled line; late UART | Resolved: one garbled line voids its window, more than 3 make the capture null; late banner prints the table, NOT DECISIVE, exit 1. | reader:86, 141, 181 |
| 9 | wrong file for `[CK]` figures | Resolved. `r0558_s1_spooky.log` line 91 holds `[CK] 40 P ... cyc=6839044472 ticks=246205602` (the file has binary bytes, so `grep -a`); ratio 27.78 re-computed. | |
| 10 | selftest blind to nesting | Resolved: model nests the clean in either hook, wrong-reading case requires `bound_x` about -clean with `bf_x`, clean, `loop_glue`, `cck` unmoved. | reader:195-217, selftest output |

## 2. The ADR-0057 annotation: the reviser is right

ADR-0057 D2 item 1 is "Cycles come from `PMCCNTR_EL0`" (`docs/adr/0057-image-layout-policy.md:117`), and ADR-0075 already annotated that very item for `am_pmu_rpi4_cycles_sync` (`isb; mrs pmccntr_el0; isb`). D2 item 3 is the six-event pairing, and A3 touched it because it reassigned counter 1. The probe reads no event counter. So the annotation belongs on **D2.1**, with D2.3 and D2.4 stated unchanged (A4.2). My attempt-1 wording "D2.3" copied A3's; it was the wrong anchor for this probe.

## 3. The decision (P3e, `core0_probe.c` unguarded, `check_component_observation.sh` unedited): sound

- `core0_probe.c` is a source only in the `if(AMINDS_CORE0_PROBE)` block (`CMakeLists.txt:1078-1083`); no `GLOB` exists in the HAL or root CMake; `core0_probe.h` is whole-file guarded, so a stray compile fails loudly. P3e checks both and has a mutant.
- Row (8) R15 of `check_component_observation.sh` needs a non-empty unit in the OFF view; leaving the file unguarded satisfies it without a pin move (`R0541_CCO_PIN` untouched, so no conflict with A's pin move). I ran the check: it passes. Its INFO line lists `g_c0p`, `g_c0p_inner`, `g_c0p_lines` among the non-const externs; informational only.
- Identity, verified: `r0562_images.txt` D0 (base 262c242c) = D1 (head 168effb8): `kernel8.img` 939,764 bytes, `31c04a01...db1c`, ELF `805f0418...8af7`. I re-computed both `kernel8.img` files on disk (equal, matching the manifest) and the probe image against `SHA256SUMS` (OK). Since 168effb8, `git diff 168effb8..053067cb` touches no `src`, `include`, `reference`, `tools`, `CMakeLists.txt` or `tests` file (docs and the manifest only). `origin/main` is still 262c242c, and `git diff merge-base..262c242c` over code paths is empty, so the base measured is the code base. The identity is a measurement of the build recipe, not a proof of equal ELF for any other recipe or after A merges; the draft does not claim otherwise (the A merge changes the default image, so the identity run must be repeated then).
- The declared patch: sha256 equals the pin `c18c9a4f...9456`; it reverse-applies to the head CMake with `-F 0` and the result is byte-equal to `origin/main`'s `src/hal/rpi4/CMakeLists.txt`.

## 4. A4.4's list: closed and exact

Frozen files changed in `git diff origin/main...HEAD`, outside `src/hal`, `docs/research` and R0562's own tree: `tests/r0542_frozen_view.py` (R0562_DECLARED, `undo_r0562`, eighth layer), `tests/check_cores_default.sh` (CD1 layer, CD7 EXEMPT), `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh` (one directory added, 3 lines), and the declared patch itself. These are A4.4 items 1-4 exactly; item 5's negatives hold (`check_smp_barrier.sh`, `check_component_observation.sh`, `check_pmu_confinement.sh` have no diff). The edited files carry "PROPOSED, authorised only by his ratification" comments. Nothing outside the list is edited.

## 5. The decision rule

Faithful. Median strictly under 2,000 gives WITHDRAWN; exactly 2,000 gives KEPT (reader:129). CONTESTED needs the median in [1,800, 2,200] and p25 < 2,000 <= p75 (reader:125-128); otherwise the median decides and a note says the quartiles straddle. The N6 clean-only fallback is pre-declared, labelled "his call", and only runs with at least 20 windows (reader:182-188). The garbled-line rule and the late-UART rule are as written. The CONTESTED band can turn a median in [1,800, 2,000) into CONTESTED instead of WITHDRAWN; that departs from the literal rule, but it is labelled a proposal for his ratification (draft A4.5, spec:88). Every threshold named in spec section 8 and in A4.5's table is labelled a proposal; see N3 for the ones not named.

## 6. Nesting

Verified in the code (section 1, row 2) and in the tests: the selftest model places the clean in either hook by an independent accounting; reading a field-nested capture as bound-nested gives `bound_x` = -5,900 with `bf_x` = 130 and the clean, `loop_glue` and `cck` unmoved; `[PLACEMENT]` fires in both directions. A capture that mixes placements (the field hook publishing in some windows) would bias both `bound_x` and `field_x`; `bf_x` is placement-independent and is printed, so this is covered.

## 7. §6.4

Every citation I followed carries its claim: ADR-0057:117; ADR-0075 annotation (`0075-*.md:198`); `uart0.c:113` (4,096-byte ring); `am_pmu_rpi4.h:144-147` (the `cycles_sync` comment); `pmu_instrument.md:35` (PMCCNTR is a condition of the advancing probe); `[CK] 40 P`; `s1_map_reading.txt` O_P at t = 35/40/45; `gate0_findings.md:33` (100,088 / 3,638); `main.c:2535` (`pres_inline` on the status line); `guest.c:1244/1371` (the same `t` expression). The A72 `isb` cost is rightly `[unsourced]`.

## Non-blocking findings

**N1.** `specs/core0_probe.md:18` says "the sixteen deny terms". `TERMS` in `tests/check_cores_default.sh` has **15**; the draft (A4.3, A4.3 alternative "sixteenth") and the Italian question (15 to 16) are right. Fix the spec.

**N2.** `specs/core0_probe.md:88` says A4 asks him to ratify the proposals "(A4.3)"; they are in **A4.5**. The spec's own section 2 item 4 is fine.

**N3.** Constants not labelled as proposals, although `r0562_map.py:16` says every other threshold is one and A4.5's table is "the list": N2's `n < 1,024`, N4's `L` in [39,000, 80,000], N7's 80 % (`clean.n` vs `field.n`), the `[PLACEMENT]` trigger (a median `bound_x` or `field_x` below -0.5 x the median clean, reader:172), and the quartile indexes (the spec states only the median's floor(n/2); the reader uses `int(q*n)` for p25 and p75). Add one row to A4.5 and one sentence to spec section 8 (No Magic §7.2). They do not move B's decision except through N7 and N4, which only decide whether a window is read.

**N4.** Attribution. "se risulta sotto 2 mila a riga, lo ritiro" is the **session's** recommendation text under Q2 (`docs/domande_ratifica.md:35`, "Consiglio: (a)"), which he adopted by answering "a"; his own words are "R0562: Q1 a; Q2 a; Q3 a". The reader docstring (`r0562_map.py:9`, "his Q2 a: ..."), the spec (line 5, "his Q2 text ... his answer a") and the draft (line 5) call it his. The substance is fine (he accepted it); the wording should say "the rule in Q2's recommendation, accepted by his 'a'". The same Q2 text also said `CNTPCT` and digests, which A4 departs from; the A4 question does disclose both, so this is a wording point, not a concealment.

**N5.** The Italian A4 question (`docs/domande_ratifica.md`, last section): accurate on each point I checked (BLOCKED review; the four things A3 also did; the changes from Q2: PMCCNTR not CNTPCT, no digests, clean in `bound`; the eighth layer and the files; B12 and `check_component_observation.sh` untouched; 15 to 16 terms; the thresholds as the session's; the unknowns). It argues only against option (b), not against his words. Two points: (a) it is not short (about 14 dense lines before the options); it could drop the unknowns paragraph's detail and the list of thresholds (they are in A4.5). (b) It still says the Gate 2 is BLOCKED; once this attempt passes, that sentence should say attempt 2 PASSED, or be dropped. Also, it paraphrases "Tua resta una sola..." rather than quoting him, which is right since the rule is not his verbatim (N4).

**N6.** `docs/gate1_instrument_notes.md` still describes revision 1 (eleven brackets, two `src/machine` hooks, B12 exception, "tens of thousands" cross-check) with a revision-2 footer saying the specification wins. Acceptable as kept-as-written; a reader who skips the footer would be misled. Consider a one-line banner at the top.

**N7.** The A4 text's ADR-side edits on ratification (the ADR-0085 amendment section, the ADR-0057 D2.1 annotation line, the ADR-0082 D1.6/CD7 annotation) are not listed anywhere as work to apply; A4.4 is closed over the frozen checks only. Say in A4 where those three notes land (A3 did this in its Amends line).

## Summary

No blocking finding. Both attempt-1 blockers are resolved on the tree. The default image is byte-identical (measured, source unchanged since the measured head), the frozen-check edit list equals the diff, the decision rule is faithful with the extras labelled, and the nesting is right and tested. Apply N1-N5 and N7 as text edits (no image change) before or with his ratification.
