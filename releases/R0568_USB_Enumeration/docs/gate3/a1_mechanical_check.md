# R0568: mechanical check of A1 draft 3, ADR-0088 A2 draft 2 and the spec delta draft 3, after Gate 2 attempt 2

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5). It is the same reviewer as in attempts 1 and 2.
- **Input:** `r0568-gate0` at `1aeed184`, read as the diff `dd12eb20..1aeed184`, plus the precedent lines in ADR-0089, ADR-0088 and ADR-0090, and `fake_xhc.h`/`.c`.
- **Nothing written, built or run.**
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: PASS WITH CONDITIONS** (one condition, C-6). This is a recommendation for Francesco's approval, not a gate pass. B-3, C-1..C-5 and N-1..N-7 are applied as specified.

## C-6. The N-9 question's option (b) also had a defect, and his sheet did not let him revisit N-9

- **The defect:** option (b) carried the cost "legge un indirizzo che la specifica non indica per quel dato". Context 4 of draft 3 now says the text is contested: Figure 7-1's last row and p.481 point to 14h. This defect is not recorded; only the question's own misstatement is.
- **The sheet:** `ratifica_a1.txt:96-97` closes N-9, and D1 (b) offers changes to (A1-i)..(A1-vii) only.
- **The fix:**
  - record option (b)'s cost as a third N-9 defect;
  - let him confirm or change N-9 when he ratifies.

  No design change is needed.

*(Done by the coordinating session at the ratification, 2026-11-24. N-9 was put to him again with the corrected premise, beside D1. His answer is recorded in `risposte_a1_impact.md`.)*

## N-8

T-BOOT's "no firmware evidence" scenario relies on `S.w50_still` (`fake_xhc.h:40`), which gives evidence 0 only if `w50_pre` is below 0x0138C0 (`fake_xhc.c:476`). State the value in the scenario.

## Checks that passed

- **B-3:** the Italian texts are on disk at `80c8f687`, and A1 `:16-20` and the sheet `:16-18` are truthful.
- **C-1:** one grading is used throughout.
- **C-2:** 88A2 quotes S2's term exactly (`0088:65`). The precedents hold at their lines: ADR-0089 `:521` (H1), `:523` (H3), and `adr_0090_draft.md:920` (H27).
- **C-3:** the new N33 literals decode as claimed (`0x00050034`, `0x000A0035`, `0x01E00024`), and K57 is killed.
- **C-4, C-5, N-1..N-7:** applied. N-6 has one mechanism per scenario. N-7's [CONV] for 10h is graded consistently.
- **Nothing new is wrong.** Apart from C-6, his sheet is neutral.

## Not verified

- Whether the Italian texts at `80c8f687` are the ones shown to him. They are the coordinating session's own record.
- Any code.
- The board.

## The N-9 change, checked (input `af99d56d..6ef6d5a6`), 2026-11-24

**Recommendation: PASS WITH CONDITIONS (C-7, C-8).**

**C-7.** "DEAD at once" goes beyond his words when the 10h set has no 480 Mb/s dword but trips guard (ii) or (iii). Its stated reason also contradicts N33 (a).
- His words: "Se a 10h non c'è ma a 14h c'è l'alta velocità a 480 Mb/s, si va avanti con quella".
- Fix (a): try 14h whenever the 10h set has no symmetric 480 dword, so that guards (ii) and (iii) judge only the reading that is used. This is literal to his words.
- In either case, add an N33 case and a mutant.
- *(The coordinating session chose fix (a), which is literal to his words, 2026-11-24. "More than one 480 at 10h → DEAD" stays, because there his condition is not met.)*

**C-8.** His sheet misstates the trigger ("una sola" includes "more than one"). It also omits the session's readings of his rule:
- the whole PSI set from 14h, with the guards applied to it;
- only with Next ≠ 0 and PSIC ≤ 3;
- C-7's DEAD at once.

Fix: reword the trigger to "nessuna parola simmetrica a 480 Mb/s", list the readings as the session's, and obtain his acknowledgement.
- *(Done 2026-11-24: C-7's reading is withdrawn by fix (a); the two remaining readings were put to him, see `risposte_a1_impact.md`.)*

**N-9.** K73 removes both guards, but N33 (m) exercises only (ii), so a mutant removing (iii) alone would survive. Add a case: PSIC 2, 10h = 0, 14h = `0x01E00023`, 18h = `0x000C0026`, expecting DEAD psic.

**N-10.** "Written BEFORE W5's checks" is wrong. Reword to "after the selection, before DEAD is declared".

**Passed:**
- his answer is recorded verbatim;
- no MMIO read is added;
- the N33 cases (a), (b), (c), (k), (l) and (m) hold;
- K71-K74 are killed, and K58's restated kill holds;
- H30's two signatures and the sheet's new row are consistent;
- N-8's value is correct;
- the bookkeeping is consistent.
