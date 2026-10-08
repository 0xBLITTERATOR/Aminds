# ADR-0072 Amendment A1 (R0532) - Gate 2 history

Kept here, not in the ratified amendment (Francesco's rule: the ratified text is decisions, alternatives, consequences and register only). The review is recorded verbatim with its dispositions in `gate2_blind_review_1.md`. Precedent: `releases/R0531_Lost_Sector/docs/adr_history.md`.

**Rule-14 note (model).** Gates 0 and 1, revision 2, and the blind Gate 2 attempt 1 all ran on **Sonnet 5.5** (`claude-sonnet-5-5`), by Francesco's decision of 2026-10-07 ("3. Sonnet"): no escalation.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Sonnet, 2026-10-07) | 1 (tree `84aff8d2`, the unaligned 8-byte `memcpy`) | **PASS WITH CONDITIONS** - six conditions (C1-C6) | revision 2 (tree `13f61530`): **C1/C3/C4** the `memcpy` becomes the alignment-respecting tiered form (8-byte words when source and destination agree modulo 8, 4-byte modulo 4, bytes otherwise), which removes the `SCTLR_EL1`/Normal-memory/MMU dependencies; the unaligned form is Alternative 6 with its return condition (R-MEMCPY-UNALIGNED); **C2** the image check's patterns extended to the LTO clone `memcpy.isra.0` (spec 2.4 (1a), mutant P43); **C5** the disclosure that the general `memcpy` does not speed Denise and that other beneficiaries are unmeasured; **C6** owners, build provenance, Gates row |

Ratified by Francesco on **2026-10-08** with the words **"ratifico A1 ad ADR-0072"** (revision 2, tree `13f61530`; in the same message as R0531's ratification). The amendment's text was appended to `docs/adr/0072-presentation-detached.md` with inline annotations at the four clauses A1 *Amends* lists as in-place changes (D2, Alternatives 2, Consequences Cost, Register R-PRES-COPY); the fifth item, the header contract sentence, is applied in the headers at Gate 3. No second blind Gate 2 was asked for.
