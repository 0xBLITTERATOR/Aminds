# ADR-0063 / 0064 / 0065 — Gate 2 history (moved out of the ratified texts, Manifest v2.1 ratification 2026-10-02)

The three ADRs went through **ten blind Gate 2 reviews** on 2026-10-02 (reports verbatim with the author's dispositions in this directory, `gate2_blind_review_{1..10}.md`; the table in `R0516_Skeleton_Gate0.md`). Revisions 1–3 were written on Manifest v2.0 (independent Copper, CPU and Blitter with a per-line budget and estimated positions) and failed on the nasty-off slot split; revisions 4–6 on the proposed Erratum E2 (the 68000–Blitter pair) and failed on the error model; revisions 7–10 on Manifest v2.1 (one bus process) — the seventh moved the drive inside, the eighth the HAL-side models' machine-facing steps to the barrier, the ninth judged the design sound and complete, the tenth passed with conditions. Revision 11 is the ratified text. The status lines and the finding references below were removed from the ADRs at ratification; this file keeps them.

## ADR-0063 — status block as it stood before ratification

- **Status:** **PROPOSED, revision 11 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 1 of 7. **Written on Manifest v2.1 as
  proposed** (`Aminds_Development_Manifest_v2.1.md`,
  `docs/manifest_v2_1_covering_note.md`): one **bus process** — the 68000,
  the Copper, the Blitter, Agnus's slot arbitration, the audio and disk
  DMA engines, the drive, the serial port and the CIAs, colour clock by
  colour clock, the Frozen Reference's bus loop kept whole — with Denise, Paula's output, the HAL-side models' host-facing halves and presentation as line-granular processes. Revision 7 FAILED the seventh blind Gate 2 on four fixable
  points (`gate2_blind_review_7.md`: the drive is per-colour-clock in the
  Reference and belongs in the bus process; the line loop's control
  structure; leftover v2.0 sentences in the Manifest; four citations), all
  applied here. History:
  revisions 1–6 under v2.0 and the proposed Erratum E2 FAILED six blind
  Gate 2 reviews (`releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_{1..6}.md`,
  each recorded verbatim with dispositions); the sixth found the
  68000–Blitter pair sound and the error model not; Francesco chose A2 and
  confirmed the restatement (2026-10-02). Erratum E1 (§17.3, ratified
  2026-10-02) stands and is applied here. Revision 8 FAILED the eighth (`gate2_blind_review_8.md`: the HAL-side models' machine-facing steps at the barrier; Paula's split in the Manifest; three citations), applied here. Revision 9 FAILED the ninth on two text fixes (`gate2_blind_review_9.md`: §15.6's ownership sentence, one citation) with the design judged sound and complete; applied here. Revision 10 PASSED the tenth blind Gate 2 WITH CONDITIONS (`gate2_blind_review_10.md`: seven, no blocking finding), applied here. **Before Francesco for ratification** (§6.3). Implements Manifest v2.1
  §17.2–17.3.

Finding references removed from ADR-0063's body (0):



## ADR-0064 — status block as it stood before ratification

- **Status:** **PROPOSED, revision 11 (2026-10-02)** — revision 7 FAILED the seventh blind Gate 2 (the line loop's control structure, the drive), revision 8 the eighth (the step's definition, a wording); applied here — Scanline Skeleton
  milestone, R0516 Gate 0, decision 2 of 7. **Written on Manifest v2.1 as
  proposed.** History: revisions 1–6 FAILED six blind Gate 2 reviews, every
  blocking finding of this ADR on the nasty-off share computed from
  line-start state (B3, BL1, X1, Y1, Z1) or on the plan's double booking
  (C-a, X3); Francesco chose A2 (2026-10-02). Revision 9 passed the ninth's scrutiny but for text in the other two documents; revision 10 PASSED the tenth blind Gate 2 WITH CONDITIONS (none on this ADR beyond its Status line). **Before Francesco for ratification** (§6.3). Implements Manifest v2.1 §18.3 and
  §20.4.

Finding references removed from ADR-0064's body (0):



## ADR-0065 — status block as it stood before ratification

- **Status:** **PROPOSED, revision 11 (2026-10-02)** — revision 7 FAILED the seventh blind Gate 2 (the drive's latency claim, a citation, `CLXDAT`'s wording), revision 8 the eighth (the HAL-side models' steps, a citation, the exercised inputs); applied here — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. **Written on Manifest v2.1 as
  proposed.** History: revisions 1–6 FAILED six blind Gate 2 reviews, the
  blocking findings of this ADR all on ε — its derivation, its units, its
  resynchronisation points, its vacuity (B1, BL2, X1, Y2, Y3, Z1–Z3,
  W3–W7); the sixth review's W7 (a cited exporter log that did not exist)
  was corrected at once. Revision 9 passed the ninth's scrutiny but for text in the other two documents; revision 10 PASSED the tenth blind Gate 2 WITH CONDITIONS (none on this ADR beyond its Status line). **Before Francesco for ratification** (§6.3). Implements Manifest v2.1 §17.3 (the 68000 inside
  the bus process), §17.8 (ε), §20.3 and §20.4.

Finding references removed from ADR-0065's body (1):

- (the seventh review's V1)

