# ADR-0069 — Gate 2 history

Kept here, not in the ratified ADR (Francesco's rule). Each review is recorded
verbatim with its dispositions in `gate2_blind_review_N.md`.

| attempt | revision | verdict | what changed in response |
|---|---|---|---|
| 1 | 1 (`f790cd71`) | FAIL — 1 blocking, 9 conditions, 9 notes | the field counter moved from Denise's row delivery to the bus's wrap predicate (ADR-0066 D3); the driver's terms as data, not a callback; AMBAR2's 32-byte prefix; the coverage check extended; the publication record specified |
| 2 | 2 (`211e4ba7`) | FAIL — 1 blocking, 5 conditions, 12 notes | three citations repaired; R-SK7's cores remainder carried; five supersessions; the exporter's events per build; the cost fallback declared |
| 3 | 3 (`c5307f05`) | FAIL — 1 blocking, 8 conditions, 13 notes | ADR-0061 D6 cited for the exclusive-writer rule; the publication digest on the write stream's pattern; the group-hash channel; ADR-0061 amendments; the golden reproduction check |
| 4 | 4 (`8e55740e`) | FAIL — 1 blocking, 7 conditions, 18 notes | the Reference's /KBRST history corrected (a sentence introduced by attempt 3's note); the exporter as shared tooling; the boundary order; the decisions named |
| 5 | 5 (`94a9071c`) | FAIL — 1 blocking, 5 conditions, 11 notes | the golden-reproduction citation; case (a)'s board effect disclosed (C-0069-FLD); missing dispositions added |
| 6 | 6 (`0621ce16`) | **PASS WITH CONDITIONS** — 5 conditions, 10 notes | R-PA1's trigger quoted; R0517's item quoted; "processed"; the split alternative; R-0069-STAMP |

Ratified by Francesco on 2026-10-03 ("ratifico ADR-0069"), revision 7.

Lesson recorded: attempts 2–5 each found a blocking defect introduced or left by
the previous disposition; from revision 5 every new claim was checked against
its source before being written, and the reviewer was asked to look for that
class of defect.
