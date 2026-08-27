# R0408 — E-Synchronized Access

**Status:** FROZEN — **Date:** 2026-08-27 —
**New ADR:** ADR-0024 (E-synchronized CIA access), revision 2.

Second of ADR-0022 D7's two successor releases: H-M4's implementation
(the CIA pages leave UNCONDITIONED) and H-6's residual. Single
release; Gate 3 on Opus per rule 13 (bus timing path).

## 1. Why it exists

Since R0406 the CIA registers are live at an UNCONDITIONED 2 CCK per
access — the §24.3 debt ADR-0022 and ADR-0023 both classified. The
real access is an E-synchronized VPA cycle. This release repays the
debt with the documented mechanism.

## 2. Gate history

- **Gate 0 (2026-08-27):** research — Figure 10-6's best case
  extracted from the UM PDF's own text layer (F-ES1). Escalation:
  bus timing path → Gate 2 before freeze, Gate 3 on Opus.
- **Gate 1 (2026-08-27):** design + ADR-0024 rev 1 (Proposed).
  *Defect, on the record: rev 1 went to Gate 2 without this Release
  Document and without `specs/` — the reviewer's F-1, correctly
  blocking.*
- **Gate 2, first attempt (2026-08-27): FAIL.** Five blockers: the
  missing Gate 1 artifacts; the Amends record naming ADR-0015 where
  the class set and its invariant are ADR-0016 D1/D3's; **Appendix B
  unconsulted** — five scanned pages in the cached PDF, invisible to
  the text layer, containing the worst-case figure (B-5: 19 clocks),
  the latch-instant prose, and the IACK's E-synchronization (B.2 /
  Figure B-6) — the reviewer extracted the images; **the transfer
  point silently moved** up to 9 CCK from its historical instant
  (transfer-at-grant vs the sourced latch-at-E-fall); CC-10 justified
  by a false equivalence claim (though phase 0 itself was right).
  Plus eight conditions. All thirteen applied as revision 2 — the
  decisive enabler: **this session wrote a pure-Python CCITT G4
  decoder and READ all five Appendix B pages** (self-checking decode:
  every row of all five images closed at exactly 2144 px), adding
  F-ES2…F-ES6 to the record.
- **Gate 2, re-attempt (2026-08-27): PASS WITH CONDITIONS.** All
  thirteen conditions verified genuinely discharged (three PARTIAL,
  repaired in the same pass); the reviewer independently re-read the
  decoded Appendix B pages, re-counted both figure axes by glyph
  clustering (B-4: 6 waits; B-5: 15), measured the decoder's
  self-check across all 13,512 rows, and re-derived the boundary
  composition under the transfer-at-anchor shape. Eight new
  conditions, none decision-moving, applied same day: ADR-0015 D4
  joins the §24.2 Amends (the transfer-at-grant clause); **CC-12**
  numbers the anchor-tick ordering (post-tick reads; the 8520's
  count edge is unsourced); the sweep attribution corrected (it
  measured rev 1's shape — Gate 3 re-runs it, spec S-7); the trace
  contracts fixed in the ADR (sibling uint16 from `reserved`, 24
  bytes kept, `rec->cck` = transfer instant); CC-11 restated as
  permanent-and-compatibility-safe on ADR-0013 D1's quantisation;
  D5's impact signed (short 6..15 clocks per autovectored entry,
  one-sided); the third corrective moved to the milestone state;
  `g4dec.py` committed into this release's `docs/`. ADR-0024 status:
  Accepted subject to ratification.
- **Gate 3 (2026-08-27, Opus, rule 13):** green — verify 25,859 →
  **26,040 / 0** (+181: new suite 179, pinning +3, trace layout +1,
  −2 vacuous loop iterations in `test_machine_cia`); **the S-7
  re-run sweep against the transfer-at-anchor shape confirmed the
  casualty set identical to attempt 1's measurement** (one
  assertion, 2 → 8 CCK at phase 2); `test_machine_interrupts.c`
  byte-identical (ADR-0023 D7's rider confirmed by measurement).
  Eleven rule-14 items in the validation report.
- **Gate 4 (2026-08-27):** independent confirmation; one stale
  eligibility comment scoped; the `e_wait` full-duration shape
  accepted.
- **Gate 5:** this freeze. **H-M4 discharged; the §24.3
  access-timing debt repaid.**

## 3. Corrections recorded (the §30.9 discipline)

- Rev 1's research record misquoted node014E and misattributed §3.7's
  free-running-E sentence to node014D — corrected in place with the
  Gate 2 finding cited.
- Rev 1 claimed the S-state/E alignment lived only in an unreadable
  drawing; §10.11 Note 2 and Appendix B's prose state it in text.
  The anchor is sourced (I-5), not conventional.
- **Third occurrence of the completeness family** (after R0404's
  Appendix F and R0407's RKM ch. 26): this time the gap was a
  *format* blind spot — five scanned pages invisible to `pdftotext`.
  Standing corrective added to the two existing ones: **a source
  survey states what the PDF's page count says the document contains,
  not what its text layer happens to surrender** (the UM's TOC lists
  Appendix B; the text layer ends at Appendix A — that mismatch was
  the tell).

## 4. Deliverables

ADR-0024 rev 2; design rev 2; the research record with F-ES2…F-ES6;
`specs/esync_implementation.md` (binding, for Gate 3); both Gate 2
reports archived in `docs/`; the decoded Appendix B pages remain in
the session scratchpad (`appB/*.png`) with the decoder
(`g4dec.py`) — quotations and axis counts are carried verbatim in the
research record, per the project's no-ROM/no-binary-assets practice.

## 5. X-C7 linkage (recorded here and in the milestone state; the
frozen R0353 folder is untouched, §11.2)

R0353's target/NOT_APPLICABLE.md named "an E-clock model built for
the CIAs" among H-6's discharge paths. This release IS that model,
and: the data-access half of H-6 is discharged; the IACK half is now
SOURCE-ANSWERED (F-ES6: the vector fetch is an E-synchronized cycle)
with the model deliberately keeping X-C7's printed 44(5/3) constant
as a disclosed §24.3 deviation (ADR-0024 D5) — resolution path: a
dedicated entry-timing release reusing this mechanism.
