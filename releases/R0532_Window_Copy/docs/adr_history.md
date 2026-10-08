# ADR-0072 Amendment A1 (R0532) - Gate 2 history

Kept here, not in the ratified amendment (Francesco's rule: the ratified text is decisions, alternatives, consequences and register only). The review is recorded verbatim with its dispositions in `gate2_blind_review_1.md`. Precedent: `releases/R0531_Lost_Sector/docs/adr_history.md`.

**Rule-14 note (model).** Gates 0 and 1, revision 2, and the blind Gate 2 attempt 1 all ran on **Sonnet 5.5** (`claude-sonnet-5-5`), by Francesco's decision of 2026-10-07 ("3. Sonnet"): no escalation.

| attempt | revision reviewed | verdict | what changed in response |
|---|---|---|---|
| 1 (blind, Sonnet, 2026-10-07) | 1 (tree `84aff8d2`, the unaligned 8-byte `memcpy`) | **PASS WITH CONDITIONS** - six conditions (C1-C6) | revision 2 (tree `13f61530`): **C1/C3/C4** the `memcpy` becomes the alignment-respecting tiered form (8-byte words when source and destination agree modulo 8, 4-byte modulo 4, bytes otherwise), which removes the `SCTLR_EL1`/Normal-memory/MMU dependencies; the unaligned form is Alternative 6 with its return condition (R-MEMCPY-UNALIGNED); **C2** the image check's patterns extended to the LTO clone `memcpy.isra.0` (spec 2.4 (1a), mutant P43); **C5** the disclosure that the general `memcpy` does not speed Denise and that other beneficiaries are unmeasured; **C6** owners, build provenance, Gates row |

Ratified by Francesco on **2026-10-08** with the words **"ratifico A1 ad ADR-0072"** (revision 2, tree `13f61530`; in the same message as R0531's ratification). The amendment's text was appended to `docs/adr/0072-presentation-detached.md` with inline annotations at the four clauses A1 *Amends* lists as in-place changes (D2, Alternatives 2, Consequences Cost, Register R-PRES-COPY); the fifth item, the header contract sentence, is applied in the headers at Gate 3. No second blind Gate 2 was asked for.

## Amendment A2 (PROPOSED) — Gate 2 attempts and Francesco's decisions so far

| attempt | revision reviewed | verdict | file |
|---|---|---|---|
| 1 (blind, Opus, 2026-10-08) | 1 (`5da49174`) | FAIL (B1–B4, C1–C12) | `gate2_blind_review_a2_1.md` |
| 2 (blind, Opus) | 2 (`526eeaae`) | FAIL (B1-r; N1–N6) | `gate2_blind_review_a2_2.md` |
| 3 (blind, Opus) | 3 (`65ff272c`) | FAIL (B1, B2; C1–C3) | `gate2_blind_review_a2_3.md` |
| 4 (blind, Opus) | 4 (`bf86fac2`) | FAIL (R4-B1, text-level; C1–C3) | `gate2_blind_review_a2_4.md` |
| 5 (blind, Opus) | 5 (`fb486be2`) | **PASS WITH CONDITIONS** (C0 write (a); C1 V's clause; C2 an inside-band M⁻ gain; C3 an adverse r⁺ netted) | `gate2_blind_review_a2_5.md` |
| 6 (blind, Opus) | 6 (`7993b6b9`) | **PASS WITH CONDITIONS** (R6-C1 one copy-alone gap G(k) netting M⁻ in every branch; R6-C2 text; R6-C3 the Italian aid) | `gate2_blind_review_a2_6.md` |

**Francesco's decision on Q5's option, 2026-10-08**, given while attempt 5 was running: *"My choise is (a) keep 1/3 knowingly"*. The price of the residual `r` is 1/3 cycle an instruction in both tiers (option (a)), not revision 5's tiered rule (b). He accepts the exposure Q5 states: an excuse carried by `r` on the shortfall side is attributed (up to about 2.33 × 10⁸ cycles, about 1.8 points at P1's edge) and K is not returned to Gate 3 for it; on the surplus side, a surplus carried by `r` and costing more than 1/3 can go unflagged. What still holds under (a): `r` is reported in every window; an `r`-carried attribution is recorded in R-LAYOUT-LOTTERY with its numbers; R-PRES-COPY stays open under any attribution and whenever `r` > 0 is named (C1 of attempt 4). This answers Q5's (a)/(b) choice only. **A2 as a whole is not ratified**, and Q1–Q4, Q6, Q7 and the rest of Q5 are still open. Revision 6 writes (a) into the rule after attempt 5 reports.
