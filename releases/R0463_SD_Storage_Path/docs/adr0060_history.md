# ADR-0060 — review and ratification history

This file holds what the clean ratified text of ADR-0060 leaves out.

## Revision 1 — proposed 2026-09-13 (commit `22fc668b`)

- **Why it exists.** It was written after ADR-0059's third Gate 2 FAIL, on
  Francesco's instruction *"separare le decisioni sulle fonti e valutare
  l'uso di fatfs"*.
- **Checks before commit.** Every quotation was checked programmatically
  against its source text. Three drafting errors were corrected:
  - FatFs line numbers had been read in the unpatched file;
  - the project's age had been stated as "early 2000s" instead of 2006;
  - `find_volume`'s partition scan had been described incompletely.

## Gate 2 — attempt 1, did not complete

A blind Gate 2 review (`gate-architecture-review`, Opus) was launched after
the commit. It was stopped when the session ended, and **no verdict was
recorded**. Francesco ratified without it.

**Deviation, recorded.** The review is resumed after ratification as a
**verification pass** on the committed text. Its findings are handled as
follows:

- a citation that does not carry its claim (§6.4) is corrected as an
  erratum and reported to Francesco;
- anything that would change a decision goes back to him.

## Ratification — 2026-09-13

Francesco's words: *"ratifico ADR-0060, solo per S6 estendere l'ammissione
di WinUAE/vAmiga ai formati del disco."*

**The session's reading, stated so it can be corrected:**

- every recommended option is ratified: S0 (R1), S1, S2 (F1), S3, S4, and
  S5 under F1;
- for S6, option (a) is chosen, and "solo … ai formati del disco" bounds the
  extension to disk-format questions.

**What that bound excludes.** The extension covers G1, G3 and G4. **G2** —
rotation speed, track length, gap length — is drive and medium behaviour,
not format. It is left outside the extension and registered.

**Another possible reading.** "Solo per S6" could mean that only S6 is
ratified. If that is what Francesco meant:

- S0 through S5 revert to proposed;
- R0463 stays blocked, while R0462 proceeds.

## The reading confirmed, and revision 3 — 2026-09-13

- **Verification pass.** The resumed review returned errata E-1 to E-14,
  unenforceable terms U-1 to U-8, missing Register rows, and two questions
  (`adr0060_verification_pass.md`). The session verified the heaviest
  findings itself before accepting them.
- **Q-1: the reading of the ratification.** Francesco answered *"Tutto
  ADR-0060, S6 = (a)"*, confirming the full reading.
- **Q-2: G2.** He answered *"Gap e traccia dentro"*.
  - Gap length and track length in bit cells (G2a) are inside the S6
    extension.
  - Rotation speed (G2b) stays out.
  - Revision 2 had excluded all of G2 on the session's own reading; that is
    corrected.
- **Revision 3** applies every erratum, turns S3's terms into enforceable
  checks (U-1 to U-8), adds caller obligations S3.7, adds the §33.10
  evaluation and the Register rows, and records both answers.
- **Revision 2's changes from revision 1**, for the record:
  - decisions stated as taken;
  - F2, F3, R2 and S6 (b) and (c) moved to Alternatives;
  - S6 bounded, with G2 excluded (since narrowed);
  - S1's fallback reworded.
