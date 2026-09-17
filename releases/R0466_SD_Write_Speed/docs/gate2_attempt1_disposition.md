# ADR-0059 Amendment A1 — Gate 2 attempt 1, disposition

**Review:** blind, `gate-architecture-review` on Opus 5, against commit
`279da864`, on **revision 1**. Verdict **PASS WITH CONDITIONS — no blockers**.
Seven conditions, five minors. Reproduced verbatim in
`gate2_review_attempt1.md`.

**Every finding was verified by the orchestrating session before being applied.
All twelve were valid. None was rejected.** They are applied as **revision 2**.

---

## The reviewer's own disclosure, and why it is adequate

The reviewer states plainly that it verified **not one** A2 or PL citation,
because no PDF tooling exists on this host — it confirmed `pdftotext`, `mutool`,
`pdfgrep`, `pdftoppm`, `pypdf` and `fitz` are all absent — and that its PASS
therefore **does not certify them**. It then judges A1's own carry-forward
disclosure adequate under §6.4, with a reason worth keeping:

> §6.4 forbids *inventing*; it does not forbid carrying a reading forward. A1.3
> does three things that make the carry auditable: it tags every citation
> E-1…E-10 back to the record that read it, it states the tooling gap as a gap
> rather than as completeness, and it **refuses to paraphrase A2 §3.10.1 steps
> (10)–(15)** precisely because writing their substance from memory would be
> fabrication. That last refusal is the strongest evidence the discipline is
> real — an author willing to fabricate would have paraphrased six steps rather
> than register them as owed.

Everything it *could* check, it did: twelve line citations into the frozen R0463
specification, every code anchor, the spelling-check arithmetic (19 → 20
fragments, 25 → 26 codes), and the board arithmetic to within rounding.

## Conditions

| id | session's verification | disposition |
|---|---|---|
| **C-1** | **Confirmed, and it is self-inflicted.** `grep -c CONV-SD5` returns **12** in the ADR and `CONV-SD6` **7** — but **0 and 0** before line 689. Appending A1 falsified the very instruction the narrowing argument told the reader to run | **Applied**: the claim is restated as the durable property — **no decision of the ratified body (D1–D10, the guards, CONV-SD1/2/3, the Register) names either convention** — with the pre-amendment count given as history |
| **C-2** | **Confirmed.** The frozen §4.1 step 6 is a **closed list** (CMD55, CMD7, CMD17, CMD24, CMD13) and its DAT-line-reset clause names only CMD17 and CMD24. R0466's spec routes CMD25 and CMD12 through it while calling it unchanged, and the supersession table omitted it — so under §11.1 the frozen enumeration would still govern **the error path**, the one that decides whether a card error inside a 1,760-block run is caught | **Applied**: `§4.1 step 6` added to the table, the list extended to CMD25 and CMD12, the reset clause to CMD25 |
| **C-3** | **Confirmed on the code.** `AM_SD_TIMEOUT_XFER_US` is 500,000 µs and applies to *Command Inhibit (DAT)*; after a CMD25 run that wait contains the last block's program busy, which PL §4.6.2.2 bounds at 500 ms and tells hosts to exceed — **verbatim the argument raising the other three waits** | **Applied**: ratification item 2 is now **conditional** — if Gate 3's A2 §2.2.6 transcription shows an Abort command waits that inhibit, it joins CONV-SD6′ with no further ratification, so the ratified list cannot end up narrower than its own justification |
| **C-4** | **Confirmed, and it is the one FUNCTIONAL finding on either amendment.** `med_lo`/`med_hi` are set only in the load path (`am_storage_rpi4.c:668-669`), cleared at every load start (`:647-648`), and read only under `g.mode == SEAM_LOAD` (`:324`); `am_storage_writeback` never re-derives them. As specified, **every** data write would have been classed a window write, nothing would coalesce, and the release would have delivered `runs=1761` — **the whole gain, zero** | **Applied**: the write-back derives the extent from its own `medium->bytes` before arming; the arrival rule consults it under `SEAM_WRITEBACK`; and Gate 3 **asserts** the extent is armed whenever the mode is, so a future path that arms without it fails loudly |
| **C-5** | **Confirmed against A1's own cited mechanism.** PL p. 77 [51] describes **finite** write buffers, which predicts a continuum; a card that buffers four blocks and stalls lands between the two outcomes | **Applied**: "no tuning knob" kept (true), *"no intermediate result"* dropped. The ≤ 5 s bar decides either way |
| **C-6** | **Confirmed.** The criterion read a flat **2** while A1's own note records that a fragmented copy correctly gives *f* + 1 | **Applied**: the criterion is the figure **derived from the load capture** — 2 contiguous, *f* + 1 for *f* fragments, readable beforehand at no board cost. A pre-declared criterion that correct behaviour can fail is repaired **before** the sitting, not after |
| **C-7** | **Confirmed, and this session cannot discharge it either.** The per-node extracts lived in the investigating agent's scratchpad and are gone; no PDF tool exists here | **Applied as a DECLARED GAP, not a discharged one.** The session first wrote a repair promising a `§2.1` appendix it could not produce — a dangling forward reference, worse than the original defect — and corrected itself: the list is **registered as owed** with an owner and a trigger, and Family A's checklist is stated **unsatisfied** for this release. Inventing page numbers to satisfy a checklist is exactly the fabrication §6.4 forbids |

## Minors

| id | disposition |
|---|---|
| **M-1** | **Applied**: CMD11 removed from CONV-SD5′'s restated clauses — it belongs to ADR-0059 D2 / CONV-SD3's signalling decision |
| **M-2** | **Applied**: the supersession range is `:1241-1242`; `:1243` is CONV-SD7's row and is untouched |
| **M-3** | **Applied**: the no-`am_sd_rpi4.h` rule is cited to **D9** first, with ADR-0060 S3.4 as the adjacent family rule |
| **M-4** | **Applied**: 0.288 s throughout, and "15 %" corrected to **15.7 %** |
| **M-5** | **Applied**: *"whole-image write-back is what makes that harmless"* is marked as **this amendment's own inference, not ratified text** |

## What the reviewer recorded in the amendment's favour

- **No blockers, stated plainly.** *"Nothing in A1 asserts a hardware behaviour
  the record does not carry, nothing contradicts the frozen text in a way that
  changes an outcome, and nothing I traced through the seam breaks an invariant
  R0463's host suite proved."*
- It **hunted for a broken invariant through the seam and did not find one**:
  guard 2's arrival check is untouched and runs before any deferral; a refusal
  writes strictly *less* than R0463 did; the success-path disarm already
  precedes the guard-5 check, so a flush failure still suppresses the completion
  line through the existing branch.
- On §7.3 it found the priority order **applied rather than quoted**: the
  alternative that would deliver ~99 % of the win (B) is rejected on
  **correctness**, and ACMD23 on **crash-window** grounds, both ahead of the
  performance argument for them.
- It named the genuinely new thing more precisely than A1 did — *"a write-behind
  boundary inside the HAL storage seam"*, with a borrowed pointer held across a
  call boundary — and noted that A1's "narrow by construction" is true of the
  decision text and slightly understates the seam. That framing is carried into
  revision 2's §15.6 declaration.

**Recommendation adopted:** the reviewer judged a further blind attempt
unwarranted — *"every condition is textual or spec-level, none reopens a
decision, a hypothesis, or an alternative"* — so revision 2 goes to Francesco.
