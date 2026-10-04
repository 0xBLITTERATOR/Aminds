# ADR-0068 Amendment A1 (R0524) — Gate 2 history

Kept here, not in the ratified amendment (Francesco's rule: the ratified text is decisions, alternatives, consequences and register only). The review is recorded verbatim with its dispositions in `gate2_blind_review_1.md`.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 | 1 (tree `9f23ae84`) | **PASS WITH CONDITIONS** — 7 conditions (C1-C7), no blocking finding, no changed observation or timing (so an amendment, not a new ADR) | revision 2: C1 `rx_parse_event` range repaired (`refexport.c:209-239`); C2 rules R6 (bare globals) and R7 (function-local state) added, the Denise profile instrument named as exception E-PROF (owner R0526); C3 rule R8 and row (9) for the port's access outside the translation unit, exception E-REFUSED (owner R0528); C4 the spec's parsing rewritten (column-0 statements, one-line functions, the stripper-failure path); C5 the mutation plan extended to 59 mutants of the check and 17 of the two amended assertions; C6 register rows R-0524-BOARD, A-0068-AUDIT restated, R-IC-PORTCORE and R-IC-OBS-X; C7 the Release Document aligned with A1 (two tags, wiring as a class of functions) |

Ratified by Francesco on 2026-10-04 ("Ratifico Aq e Adr-0068"; "Aq" is Amendment A1), **revision 2** (tree `5ce41295`, the commit that records the review's dispositions). The ratification was applied in R0524's Gate 3 session: the amendment's clean text appended to ADR-0068, the inline annotations at the sentences of §Amends in ADR-0068 and at D3 and D9 of ADR-0070, and the release document's Gates table.
