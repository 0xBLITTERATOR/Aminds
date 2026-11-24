# R0567 Gate 2: the coordinating session's mechanical check of attempt 3's fixes (2026-11-23)

Attempt 3 (`blind_review_3.md`) recommended BLOCKED on B-5 only, a wording defect. It also said that once B-5 and conditions C-16 to C-21 were applied, "a mechanical check of those lines" would be enough, because no design question remains open.

The fixes are in commit `cf0ddcf2` (revision 4). The session read the lines that `response_3.md` lists, at the head of `r0567-gate0`. S is the spec, A is ADR-0089, P is the sitting plan.

| Finding | Where | What the session found |
|---|---|---|
| B-5 | S:395-399, A:532 | Both now say "MAY be an Alignment fault: always if the location cannot support unaligned accesses, IMPLEMENTATION DEFINED otherwise; which case applies to the outbound window is not stated by any source read". The citation now carries its claim. |
| C-16, C-17 | S:244-251 (and A:441-445) | The guard is evaluated in order: link, then caplen (recorded, no access), then USBSTS read now (not all-ones, CNR = 0), then USBCMD read now (not all-ones, HCRST = 0). The first failure names `why=`, and no later access is made. |
| C-18 | S:369-371 (and A:323-326) | Evidence now requires that neither `id` nor `w50` is all-ones. |
| C-19 | P:40-42 | Now reads "ha dato il segno previsto … non e' la prova". |
| C-20 | S:642-649 | H9b is CONFIRMED only with pre=0, a change, and alive=1. "H8/H9b NOT SEPARABLE" covers no change, and NOT-REACHED covers everything else. H9a has no REFUTED outcome. |
| C-21 | S:752-754, :822 | K9d is attributed to M9 (e) in all three places. |
| N-9 to N-13 | as listed in `response_3.md` | Present. |

**Verdict: Gate 2 PASSED.** Attempt 3's recommendation is met. B-5 and C-16 to C-21 are applied as written, and the design is unchanged. ADR-0089, revision 4, goes to Francesco for ratification.
