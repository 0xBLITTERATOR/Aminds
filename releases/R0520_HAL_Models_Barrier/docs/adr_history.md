# ADR-0068 — Gate 2 history

Kept here, not in the ratified ADR (Francesco's rule: the ratified text is
decisions, alternatives and consequences only). Each review is recorded
verbatim with its dispositions in `gate2_blind_review_N.md`.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 | 1 (`e956ae5c`) | FAIL — 3 blocking, 9 conditions, 9 notes | the deferred schedule kept at the line loop (R0519's frozen checks); four citations repaired; the exporter's input between two phases of the line call instead of a callback; per-machine attachment; the refusal recovers |
| 2 | 2 (`aa72355b`) | FAIL — 3 blocking, 8 conditions, 11 notes | the recovery computed from what the port accepted (a refused BREAK was otherwise stuck); the smoke stage's reach restated; capacity derived from R0463's load and the swap's stop (4,096); the exporter's barriers at the next loop top; no FIFO retention without a line |
| 3 | 3 (`bd113472`) | FAIL — 2 blocking, 8 conditions, 9 notes | the exporter attaches before its reset (its reset record otherwise lost from the first barrier); §14.2 and ADR-0063 D1's opening cited; the type-ahead limit stated (R-0068-TA); the halt on a failed reset; three decisions named |
| 4 | 4 (`ef1f2219`) | **PASS WITH CONDITIONS** — 7 conditions, 8 notes, no blocking | capacity bounds restated (DETACH bursts; packet-only figure); the attach mirror in `am_bus_t` and the mask in `am_chipset_t`; attach empties the FIFO; the halt's mechanism; the exporter's error paths detach; three textual repairs; attempt 3's record restored |

Ratified by Francesco on 2026-10-03 ("Ratifico ADR-0068"), revision 5
(`fb40ede0` plus the ratification commit).

One defect of the record itself: `gate2_blind_review_3.md`'s first commit
carried a regular-expression fragment instead of the review (the script that
wrote it matched its own text in the session log). Attempt 4 found it (C7);
the text was restored from the session before ratification.
