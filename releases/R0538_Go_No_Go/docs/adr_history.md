# ADR-0077 - Gate 2 history and the ratification of the method

The release-local draft is `docs/adr_0077.md` (revision 2, commit `cde820b3`). `docs/adr/0077-*.md` does **not** exist yet: it is created at Gate 5 with the decision (D6), together with the annotations of "Amends / Annotates". Precedents: `releases/R0537_Line_Profile/docs/adr_history.md`, `releases/R0536_Barrier_Instrument/docs/adr_history.md`.

**Rule-14 note (model).** Gate 0, Gate 1 (revisions 1 and 2), the blind Gate 2 attempt 1, the recording of the ratification and Gate 3 ran on **Sonnet 5.5** (`claude-sonnet-5-5`; Gate Model Policy rules 11 and 13; Francesco's Q4 of 2026-10-10, "Q4 sì": Gates 1-5 on Sonnet, one blind Gate 2 on Sonnet). No deviation from the policy is recorded and no fallback was observed.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Sonnet 5.5, 2026-10-10) | 1 (`2e5cffe8`) | **PASS WITH CONDITIONS** - no BLOCKING defect; C1-C5 and minor notes M1-M7; every number of the prototype recomputed independently and matching (G 1.6477, delta 0.14907, G - delta 1.4986 against the bar 1.3057); recorded at `cf54f747` (`docs/gate2_blind_review_1.md`) | revision 2 (`cde820b3`, Sonnet): **C1** citation to R0533 section 2.7; **C2** "20.8 % of the line (26.2 % of T)" and the departure from R0533 section 2.7 step 4 named; **C3** V5's digits and the 26-mutant table; **C4** A-Q1 lists all eleven additions (i)-(xi); **C5** DTP wording; M1-M7 as the change table of the draft |

No second blind attempt was asked for; revision 2 was put to Francesco as the text he ratifies directly (A-Q1).

## Francesco's decisions

- **Gate 0's questions Q1-Q7, 2026-10-10:** *"R0538: Q1 sì, Q2 no, Q3 sì, Q4 sì, Q5 sì, Q6 sì, Q7 sì"* (the basis of D1, D2, D4, D5 and the Model line; `R0538_Go_No_Go.md`, "Francesco's answers").
- **The ratification of the method, 2026-10-10:** *"A-Q1: sì"*.

## Ratification of the method

Ratified by Francesco on **2026-10-10** with the words **"A-Q1: sì"** (revision 2, commit `cde820b3`). They ratify **D1-D5 and D7** of ADR-0077 as written, **including the eleven points the draft added to what he approved at Q1**, (i)-(xi) of A-Q1: the within-`delta` flag; the selector disagreement reported not resolved, and the tie-break; the population sd and the window's own spans; the preconditions; the printed variants V0-V9 and break-evens; the OFF-implied bar against the literal ratio; the Q4-as-received verdict printed beside the rule; that `delta` includes a non-statistical allowance (65 % of its value); the per-title context selector; the D4 glosses (control, `throttled`); the departure from R0533 section 2.7 step 4. He named no exception.

**It is a ratification of the method, not of the decision.** D6 stays EMPTY; it is filled only at Gate 5 with his own words. Nothing is inferred from the ratification, from the prototype's numbers or from the computation to come.

**Where it was applied** (the commit is local, not pushed, not tagged): the Status line of `docs/adr_0077.md`; this file; the Gates table of `R0538_Go_No_Go.md` (Gate 2 accepted, method ratified, Gate 3 running); the R0538 ledger row of `SMP_SUBSTRATE_MILESTONE_STATE.md`. **Not done, by design (Gate 5's, with the decision):** the creation of `docs/adr/0077-*.md`; every annotation and every Amends row; any register change.
