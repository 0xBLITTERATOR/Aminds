# ADR-0067 — the Gate 2 history (moved here at ratification, 2026-10-03)

ADR-0067 was ratified by Francesco on 2026-10-03 ("ratifico l'ADR-0067") at
revision 12. Ten blind Gate 2 reviews preceded it; each is recorded with its
dispositions in this folder (`gate2_blind_review_1.md` … `_10.md`).

| attempt | on revision | verdict | what it found |
|---|---|---|---|
| 1 | 1 | FAIL | the field partition is by step boundary, not by `on_frame`; Gate 0's citation did not carry its claim |
| 2 | 2 | FAIL | two citations to ADR-0066 carrying only part of their claims |
| 3 | 3 | FAIL | R-PA2 misstated Manifest §36.2; R0518's trailing reset-only digest (R-DN7) |
| 4 | 4 | FAIL | three citations; the §28.3 approval for R-DN7's correction |
| 5 | 5 | FAIL | ADR-0056 cited as a channel ADR (inherited from ADR-0063 D1 (2)); the board's per-field audio controller; R0518's frozen signatures |
| — | 6 | withdrawn before review | per-step production withdrawn on a strict reading of §17.3 that the design did not otherwise follow |
| 6 | 7 | FAIL | that rule applied inconsistently; ADR-0066's equivalence admits per-step production on the host |
| 7 | 8 | FAIL | the rule attributed to ADR-0066, which states it only for closed records |
| 8 | 9 | FAIL | the same attribution left in the release document; the cores provisions |
| 9 | 10 | FAIL | ADR-0066's method described in terms it does not use |
| 10 | 11 | PASS WITH CONDITIONS | Decision (1)'s framing; `am_bus_den_wait`'s delivery — applied as revision 12 |

The design converged at revision 8 (per-step production on the host, Paula's
entries inside the line record) and narrowed at revision 10 to the
single-threaded schedules. Revisions 9–12 corrected how it was justified
against ratified ADR-0066 and Manifest §17.3, ending with clause (b) stated
as the Scanline Skeleton's own reading of §17.3 on one thread, which
Francesco's ratification adopts.

**Decision (2)** of revision 12 — the §28.3 inclusion in R0519 of the
correction of R0518's two latent reset-only-list defects (R-DN7) — was not
part of the ratification message; Francesco approved it separately the same
day: "Approvo la correzione dei due difetti latenti di R0518 (R-DN7)".
