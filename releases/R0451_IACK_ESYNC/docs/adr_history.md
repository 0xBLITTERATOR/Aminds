# R0451 — ADR-0024 Amendment A1: Gate 2 history

Moved here from the amendment's status block at Gate 5 (2026-09-11), by
the standing rule that the ratified ADR text stays clean: decisions,
alternatives and consequences only.

## The attempts

| attempt | object | verdict | what it found | review |
|---|---|---|---|---|
| 1 | revision 1 | FAIL, bounded | B-1: Manifest §11.2 cited for the frozen-artifact rule (it is §36.2 with §24.2). C-1…C-8: the casualty set taken from the failing checks (14, not 9), HYP-VPA1's impact shape, C-IA1 argued from Figure 5-11 and H-2, X-C7's kind, the guard's blind spot, the Amends list, Future implications, the acceptance tests. M-1…M-9 | `gate2_review_attempt1.md` |
| 2 | revision 2 | FAIL, bounded; design endorsed | B-1: two self-citations shifted by the restructure. B-2: the Gate 0 disposition labels came from an earlier numbering (a nonexistent F-IA10). B-3: F-IA3's "three bus widths, one internal count". C-1…C-6: C-IA1's §7.3 inversion hidden, the Kickstart figures from an old base, the premise checks, the §28.3 approval, the §36.2 reading incomplete, M-8 recorded as applied | `gate2_review_attempt2.md` |
| 3 | revision 3 | FAIL, bounded; design endorsed | B-1: a Gate 0 pointer ("§F-IA8" for F-IA6's claim). B-2: R0326's freeze commit. C-1…C-5: the premise sweep missed a seventh function, C-IA1's reason 1 on the wrong §3.7 sentence, the "six accessors" premise unswept, ADR-0035's "(4/3)" under §28.3, dispositions per hit | `gate2_review_attempt3.md` |
| 4 | revision 4 | **PASS WITH CONDITIONS**, no blocker | C-1: the placement effect under DMA load (paired: contended entries −7.3 or +1–2 CCK by the unresolved step). C-2: per-line ADR dispositions. C-3: the freeze-commit pairs. M-1…M-6. Its verification of revision 5 (§11) added **V-1**: the "smallest worst case" is a minimax rule, since with equal weights all placements tie at 4.1–4.6 CCK | `gate2_review_attempt4.md` |

Revision 6 applied V-1 and was ratified on 2026-09-11 ("Ratifico P0 sì alle
correzioni").

**Declined:** attempt 1's optional M-8 (committing image crops of the
scanned manual pages). The quotations carry page and figure locations,
and the committed tools re-derive them from the public PDF, whose sha256 is
recorded.

## The status block as it stood at ratification

**Status:** **RATIFIED by Francesco in writing, 2026-09-11: "Ratifico P0 sì
alle correzioni".** The ratification covers the five decisions of A1.6:
1. the amendment;
2. the live-suite revision at its true scope (14 assertions, 3 premise
   re-narrations) under A1.2.6's reading of §36.2;
3. X-C7 published EXACT;
4. C-IA1 = P0;
5. the §28.3 minor corrections, both sets (a) and (b).

Implementation: R0451 Gate 3 (Opus). The Gate 2 history below moves to
`releases/R0451_IACK_ESYNC/docs/adr_history.md` at Gate 5.
Ratified text: revision 6.

**Review.** Blind Gate 2 (`gate-architecture-review`, Opus), escalated under
rule 13 at Gate 0: a new bus-cycle kind on the timed bus path, and a ratified
convention overturned.
- Attempts 1, 2 and 3 returned FAIL, bounded
  (`releases/R0451_IACK_ESYNC/docs/gate2_review_attempt1.md`, `…attempt2.md`,
  `…attempt3.md`). The design was endorsed each time; attempt 3's two
  blockers were a wrong finding label and a wrong freeze commit.
- **Attempt 4 (`…attempt4.md`) returned PASS WITH CONDITIONS**, with no
  blocking finding. Its C-1 measured the placement effect under DMA load,
  which changes what Francesco is told about C-IA1 (A1.2.4, A1.6 item 4).
  Its verification of revision 5 (§11 of that file) confirmed every
  condition applied and added one text condition, V-1 (the minimax rule
  named, with the equal-weight tie), applied in revision 6.
- This revision applies every finding of the four attempts, with one exception:
  attempt 1's optional M-8 (committing image crops of the scanned manual
  pages) is **declined**. The quotations are verbatim with page and figure
  locations, and the committed tools (`evidence/tools/pdf*.py`, R0408's
  `g4dec.py`) re-derive them from the public PDF, whose sha256 is recorded.

**Ratification** is Francesco's, and five decisions inside it are named for
him (A1.6).

