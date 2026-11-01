# R0549 — specification: an idle blitter slot leaves the bus open (ADR-0036 A3, Gate 1)

**Model in force: Opus 5.5** (`claude-opus-5-5`), a delegated fork of the orchestrating session. Rule 11 puts Gate 1 on Sonnet, so this is a recorded deviation under rule 14. **Normative above this file:** Manifest v2.1, ADR-0036 with Amendment A3 (revision 2, decisions taken by Francesco on 2026-11-01: "R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì"), and ADR-0023 A1 (base plus patch). **Amended after the blind Gate 2 (2026-11-01)** by Francesco's "R0549: B2 i; B3 sì; B4 ristretta; C5 sì": R2 cites C-BL23, R5 is restated, R6 admits the header comments, R7 (C-BL25) and the tests T-REL and T-CONT and mutant M6 are added (conditions C2, C7, C8, C11 of `docs/gate2_blind_review_1.md`). A3 is now RATIFIED, revision 3.

## 1. The rule, as code reads it

`blt_tick`'s tail (`src/machine/am_chipset.c`; and `reference/src/machine/am_chipset.c` by the patch). Every test that comes before it is unchanged: the head clears, the BLS* monitor, PAUSED, D6's open test, A2's release and the bench posture.

```
line_d = LINE mode and blt_seq_pos == 3   (read BEFORE blt_step: the entry being executed)
blt_step(...)
blt_claimed = (blt_step_kind != IDLE) or line_d
```

The parts of the rule:

- **R1. A slot claims only if a word moves in it.** `blt_step_kind` records the transfer, not the template entry (the existing comment in `blt_step`). A slot claims exactly when the step moved a word. That covers A, B and C fetches, a D write with a pending word, the flush D, and LINE's C fetch.
- **R2. A slot in which no word moves claims nothing.** It still needs an open slot, and it still executes, so the blit advances one entry. Three kinds of slot fall here:
  - a template IDLE entry;
  - the D entry of a sourced blit's word 0, where nothing is pending (Table 6-2 draws it "-");
  - in AREA mode, a D entry that finds nothing pending.
  
  In LINE mode a step that moves no word is IDLE too (a C entry with USEC = 0, a D entry with USED = 0 or suppressed by SING: C-BL23), but the fourth slot claims anyway (R3).
  
  In all three, the 68000 may take the slot under D6's order. Since R0506 it is granted the first open slot at either parity (`cpu_slot_is_eligible`), so the slot is the 68000's whatever its parity.
- **R3. C-BL24: in LINE mode a pixel's fourth slot always claims.** This holds whether the D write happens, SING (ONEDOT) suppresses it, or USED = 0 makes the entry IDLE. The condition reads the template position, not the transfer. It is R0507's experiment and R0547's measured form, chosen by D3 (a).
- **R4. Both BLTPRI settings.**
  - With BLTPRI = 1 (D1 (a)), the blitter never yields a slot it uses (R1), and leaves every R2 slot open.
  - With BLTPRI = 0, A2's monitor and release are unchanged. An R2 slot the 68000 takes satisfies its request, so it is not a refusal and the count resets as for any satisfied access.
- **R5. At BLTPRI = 1 a blit's duration does not depend on the 68000** (D5-A3.3 as restated). A no-move step waits for an open slot and executes there whether or not the 68000 then uses the same slot. The 68000 does not delay the blit, because the blitter executes first in the tick and the bus reads the claim afterwards. **At BLTPRI = 0 it does, through A2's release (R7).** *(Revision of 2026-11-01, Gate 2 B2: R5 said "does not depend on the 68000" without the BLTPRI qualifier, which was false at BLTPRI = 0, as it already was under A2.)*
- **R6. Nothing else changes.**
  - Unchanged: the template (`blt_build_sequence`), every datapath, BBUSY/BZERO/BLIT, C-BL19 (no extra fill idle: rule 2 is not adopted), C-BL2/C-BL22, the bus, the HAL and the tools. `include/aminds/am_chipset.h` (machine tree) changes in **comments only**: the annotations that keep its description of `blt_step_kind` true (§7.2; Gate 2 N2). The Reference's header keeps the old wording, disclosed in A3.6.
  - `blt_released` stays as it is: an R2 slot is not a release.

- **R7. C-BL25: at BLTPRI = 0 the release can fall on a no-move entry** (D5-A3.4, Francesco "B2 i"). A2's release decision comes before the step, unchanged; when the count reaches 3 at a no-move entry, that slot is released and the entry does not execute there, so the blit loses the colour clock. The alternative B2 (ii) is mutant M6.

**Order claim, confirmed by test T-ORDER:** `blt_seq_pos` names the entry being executed before `blt_step` runs. In LINE mode, `blt_step` either increments it (positions 0–2) or rebuilds the sequence at position 3 (`blt_build_sequence` resets it to 0). Read after the call, it would never be 3.

## 2. The tests

### New tests: `releases/R0549_Blitter_Idle_Correction/tests/host/`

`test_idle_claim.c` is one source built twice: against `aminds_machine` (`test_idle_claim`) and against `aminds_reference` (`test_idle_claim_ref`), as R0530 and R0531 did. It is registered in ctest and `verify`.

| case | what it asserts |
|---|---|
| **T-IDLE1** | A 3-word A+D blit started at the odd clock $3F, with BLTPRI = 1. The 68000 stands on $40, is refused at $40 (A0), and is **granted $41**: word 0's D slot, nothing pending, R2. 1 colour clock and 1 theft. In $41 `blt_step_kind` is IDLE, `blt_claimed` is 0 and `blt_released` is 0, and the blit is still busy. |
| **T-IDLE0** | The same blit with BLTPRI = 0: the same grant at $41. A2's count did not reach 3, so `blt_released` stays 0. |
| **T-DUR** | The same blit runs to completion three times: alone, with a 68000 access that takes $41, and with BLTPRI = 1 and the same access. All three finish in the **same colour clock** (R5). |
| **T-DONLY** | A D-only blit, whose template is [D][IDLE] (N = 2). On every executed step, `blt_claimed` equals (`blt_step_kind` != IDLE). The template's IDLE entries are observed and claim 0. |
| **T-ABCD** | A USEA\|USEB\|USEC\|USED blit (N = 4, flush included). Every executed step with a moving word claims, which kills a mutant that releases moving entries. Word 0's D is IDLE and claims 0. The flush claims. |
| **T-LINE** | A LINE blit with USEC\|USED and SING over a shallow line, so several pixels share a row and SING suppresses all but the first. Executed steps are counted k = 0, 1, 2, …: every k mod 4 = 3 slot claims (R3), k mod 4 ∈ {1, 2} claims 0, and k mod 4 = 0 claims (C). At least one k mod 4 = 3 slot has `blt_step_kind` IDLE (SING-suppressed), so the C-BL24 case is exercised and not vacuous. |
| **T-ORDER** | Inside T-LINE: the suppressed pixel's slot is claimed. A form that read `blt_seq_pos` after the call would release it, and mutant M3 shows this. |
| **T-REL** *(Gate 2 C2)* | A B+C+D blit, 4 words × 8 rows, BLTPRI = 0: 132 colour clocks alone, **152** with the 68000 contending (one access, then 4 CCK without). R7's measured form is pinned by the exact figure; form (ii) gives 137 (M6). T-DUR's single access never brings A2's count to 3, so T-DUR does not reach R7. |
| **T-CONT** *(Gate 2 C11)* | A D-only blit, 4 words × 8 rows, BLTPRI = 1, the 68000 reading back to back: the blit ends in the same colour clock as alone (67), and the 68000 is served at least 30 times inside it (32 IDLE entries). |

**`mutate_idle_claim.sh`** builds each variant from a scratch copy of `src/`, `include/` and `reference/` (R0531's `build_variant.sh` pattern). Every mutant must die in both trees, and M0 must pass.

| mutant | edit | killed by |
|---|---|---|
| M0 | none (the control) | nothing may fail |
| M1 | C-BL1 restored: always claim | T-IDLE1, T-IDLE0, T-DONLY, T-ABCD (word 0's D), T-LINE (k mod 4 ∈ {1, 2}) |
| M2 | claim only D transfers (`blt_step_kind == D`) | T-ABCD (A, B, C claim 0) |
| M3 | `line_d` read after `blt_step` | T-LINE / T-ORDER |
| M4 | `line_d` dropped (C-BL24 off: the D3 (b) form) | T-LINE |
| M5 | the claim made before `blt_step` from the template entry (`blt_seq[pos] != IDLE`) | T-IDLE1, T-IDLE0 (word 0's D, a template D with nothing pending, claims and refuses the 68000) |
| M6 *(Gate 2 C2)* | form (ii): when A2's count reaches 3 at a template IDLE entry, the count resets and the idle step runs instead of a release | T-REL (137 instead of 152) |

### Re-derived where they live (§6.5; each change annotated "R0549 / ADR-0036 A3")

- **`tests/machine/test_blitter.c`, group 6 (a) and (b).** The 68000 now stands on **$42**, word 1's A slot, instead of $40, so that the old assertions about the blit's moving span still say what they said. Everything from $42 onward is a moving word: A1 $42, D0 $43, A2 $44, D1 $45, flush $46.
  - (a) BLTPRI = 1: refused $42–$46 for the whole remaining span, granted $47. 5 colour clocks, 5 thefts, blit over.
  - (b) BLTPRI = 0: refused $42, waited $43, refused $44, released $45. 3 colour clocks, 3 thefts, blit still running.
  - What happens at $40/$41 moves to T-IDLE1/T-IDLE0.
- **`releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`, cases 1, 2, 4 and 5.** These move two clocks later for the same reason: $41 is now word 0's open idle D. A2's rule is then exercised from word 1, where every slot moves a word.
  - Case 1: stand $42, granted the released odd $45.
  - Case 2: stand $43, granted the even $46.
  - Case 4: the first access granted at $45; the second pays two clocks of debt, waits $47–$49, and is granted $4A.
  - Case 5: BLTPRI = 1 from $42, the whole span, no release.
  - Cases 3, 6 and 7 pass unchanged and are not edited.
- **Not expected to move, and run to confirm** (a movement is named and re-derived):
  - Table 6-2's step-kind sequences against node0127 (`test_blitter`): they assert the template, not the claim;
  - the Denise golden traces (`test_denise_trace`, `test_denise_quiescence`);
  - the bus-trace sequences.

### Gate 4

- `verify` green on a clean clone.
- The Oracle at ε = 0 on the three titles (R0541's `oracle_cores.sh`), the shipped machine against the corrected Reference.
- `check_reference_frozen.sh` with three patches.
- T-CUT and the R0546 checks.
- The board sitting (Francesco alone).

## 3. `golden/`, stages and pins

- **`golden/<title>/manifest.txt`.** Regenerated with the corrected `refexport` and compared (README step 6). The F, S and END lines move on all three titles (R0547). The release names each title's first differing field and its END line.
- **`golden/<title>/stages.txt`: re-anchored by a recorded recipe.**
  - First, if the old S line's frame hash still occurs in the new F lines, the anchor moves to its occurrence nearest the old field minus the measured offset.
  - Otherwise the anchor is placed at the same offset into the same main-loop code region, using R0547's segment table (`evidence/where_late_loads.txt`, base | rule 1).
  - Each stage's old field, new field and the rule used are recorded in `docs/gate3_implementation_notes.md`.
- **`profile_host.txt`** is regenerated with the manifests (host time per stage at the new anchors). It is not compared.
- **Pins that hold the machine tree, re-cut, each previous value recorded where it moves:**
  - `check_reference_frozen.sh` (RB4/RB5);
  - `check_smp_barrier.sh` B12;
  - the OFF-preprocessing pin of `am_chipset.c` (`cores_off_preprocessed_identity`, `cores_structure_check`);
  - any further hit of the blast-radius sweep (`09558f1d`, the B12 hash, the three old END totals, `frozen-reference-r0531`), each given a disposition.

## 4. The Workbench 1.3 free-memory text (D5)

Gate 3 traces why the title bar reads 887200 instead of 887144 (56 bytes) and records the cause. It is accepted as a consequence by D5 whatever the cause is, unless the cause shows a defect of the rule itself, which would go back to Francesco.
