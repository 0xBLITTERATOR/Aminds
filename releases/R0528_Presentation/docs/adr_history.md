# ADR-0072 — Gate 2 history (moved out of the ratified text)

The ratified text is `docs/adr/0072-presentation-detached.md`. This file keeps what the clean ADR does not carry: the review attempts and their dispositions, the model in force and the ratification. Written 2026-10-06 at ratification. The draft's last revision (4) is `b95c68e6`; the earlier revisions are in git (`git log -- releases/R0528_Presentation/docs/adr_0072_draft.md`).

## Model in force

Gate Model Policy (decided once at Gate 0, Release Document): **Gate 2 on Opus** — blind reviews by the `gate-architecture-review` subagent with `model: opus`, all three attempts below; **Gate 3 on Sonnet** with the recorded re-decision triggers; Gates 0, 1, 4, 5 on Sonnet. No rule-14 deviation: every Gate ran on the model Gate 0 decided.

## Attempt 1 — blind, Opus, FAIL (B1; conditions C1–C7)

Recorded in `docs/gate2_blind_review_1.md`, with each condition's disposition. **B1:** D8's real wiring (the field work inside `on_frame`) changes the board's presented picture on *State of the Art*, and the evidence presented (X4) ran a different wiring and could not show it. Applied as **revision 2**: D8 in two forms (**Form C**, the field work inside `on_frame`; **Form H**, the field work after the drain, once per step, reproducing HEAD's picture), measured (X10, X11: 1,029 of 12,800 flips differ under Form C), and a new Question 7.

| # | condition | where it landed |
|---|---|---|
| C1 | the citation check failed at the reviewed commit (a sweep count had grown) | the check counts by directory (SW7) |
| C2 | the governor's machine reads moved into a sink callback, unclassified | Form C carries the clock in the log (X12); Form H needs none |
| C3 | D9's definition contradicted its own list | D9's two classes |
| C4 | the parity plumbing was inconsistent across three texts | one shared body, `gov_field_at` |
| C5 | the sitting could not evaluate its own cost criterion | the *State of the Art* control on `r0530-bench` |
| C6 | some mutant claims were wrong | the mutant table |
| C7 | wording | applied |

## Attempt 2 — blind, Opus, FAIL (B1; conditions C1–C6)

Recorded in `docs/gate2_blind_review_2.md`. **B1:** D9 class (B) claimed a ratification that ADR-0068 did not give for the step length (`max_step_cck`; ADR-0068 `:417-422` says its placement is for the milestone's audit). Applied as **revision 3**: the three sites move to class (I), the counts are 31 / 8 / 1, Question 2 covers them, every other "ratified" claim in the three documents was re-opened against its cited text (two more overstatements repaired) and the citation check now verifies each claim's cited line.

| # | condition | where it landed |
|---|---|---|
| C1 | R-IP1 / C-IP2 row wrong for Form C; Question 7 left out Form C's benefit | the row per form |
| C2 | the sitting told him to look for the wrong artefact | the reviewer's census: 18 frames new-over-old, 1,011 with a top band lagging by two fields |
| C3 | R17's rule on the row's members could not pass on today's tree | R17 by object |
| C4 | R-PRES-FULL's Form H text was false | corrected |
| C5 | Form H silently depends on a coincidence (FIELD predicate = marker predicate) | stated (D8) and asserted (T-PICT) |
| C6 | Question 7 cited a criterion §28.3 does not contain | Question 7 rests on §6.5 |

## Attempt 3 — blind, Opus, PASS WITH CONDITIONS (C1–C6)

Recorded in `docs/gate2_blind_review_3.md`. Applied as **revision 4** (`b95c68e6`), the ratified revision.

| # | condition | where it landed |
|---|---|---|
| C1 | Form H's `on_frame` dependency was not pinned on the shipped board path (§16.3) | R16 (g) (i)–(ii), mutants P34, P35, T-PICT's assertion on `am_fb_rpi4_sink`'s return value |
| C2 | the two predicates were never compared where their formulations differ | T-PICT's assertions also run on T-CASEA's two ROMs |
| C3 | new register rows named a closed milestone as owner | live owners for C-PRES-MIX, C-PRES-PICT, R-IP1/C-IP2 |
| C4 | three ratified texts say "ADR-0072 is not owed" | Amend 12 (four sentences, found by sweep SW12) |
| C5 | the §14.2 reading was not put to Francesco as a decision | an explained item of the Decisions |
| C6 | Release Document Question 1 contradicted the ADR and the spec | repaired |

## Ratification

2026-10-06, Francesco: **"ratifico ADR-0072, 1–7 sì"**.

- Q1 yes: the log is opt-in; the in-clock schedule stays beside it.
- Q2 yes: the class of driver instruments (class (I), including the step length's three reads) is admitted.
- Q3 yes: the reset from `on_frame` is withdrawn for a logged machine.
- Q4 yes: a full log is drained inline (E-PRES-FULL, named, expiring at *Components on Cores*).
- Q5: decided at Gate 0 (no presentation digest, not now); within the range of his "sì" and not reversed.
- Q6 yes: C-0069-FLD accepted as restated (a Form C question). Q7 chose Form H, under which C-0069-FLD is not restated, so the row stands as ADR-0069 recorded it; the acceptance is recorded for the case that Form C is adopted later.
- Q7 yes: **Form H** — HEAD's picture (the field work at the HAL's FIELD hook with the last marker's parity). Form C stays in the ADR as Alternatives 13.
- The §14.2 reading accepted.

Applied the same day: the draft moved to `docs/adr/0072-presentation-detached.md` with this history removed and Form C taken out of D8 into Alternatives 13; the sentences of its Amends annotated inline in ADR-0044, ADR-0046, ADR-0058, ADR-0066, ADR-0067, ADR-0068 and ADR-0069 (including Amend 12's four "no ADR-0072 owed" sentences in ADR-0066 and ADR-0067); the release document's Gates row 2 set to RATIFIED and row 3 to running. The specification (`specs/presentation.md`, revision 4) keeps both forms' clauses, each marked; Gate 3 implements Form H.
