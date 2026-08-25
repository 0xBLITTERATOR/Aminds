# R0390 — Table 8-5 Confirmed, and 202 Constants Re-Derived From It

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Closes:** the two flagged cells R0389 opened.

R0389 flagged two cells and said a page image would settle them.
Francesco supplied Table 8-5 transcribed from the printed manual. Both
cells are settled **in favour of what this model already published**,
and the table turned out to be worth far more than the two cells.

## 1. The two flagged cells, closed

| form | model publishes | Table 8-5 | corpus |
|---|---|---|---|
| `ADDQ.W #imm,An` | 4 (1/0) | **4 (1/0)\*** | 8 |
| `ANDI.L #imm,Dn` | 14 (3/0) | **14 (3/0)** | 16 |

Both confirmed. **No value changes.** The corpus divergence — 118 and
19 cases — becomes a settled disclosed deviation rather than an open
question: the manual says what this model says, and R0367 S-6 makes the
manual the authority.

The oddities that made these suspicious in the first place are **real
features of the printed table**, not transcription damage:

- `SUBQ.W #imm,An` reads **8 (1/0)\*** one row below ADDQ's **4
  (1/0)\***, for the same operation shape;
- `ANDI.L #imm,Dn` reads **14 (3/0)** while ADDI, EORI, ORI and SUBI
  all read **16 (3/0)** — though CMPI.L also reads 14, so ANDI is not
  quite alone.

They are recorded as confirmed asymmetries so that a future reader does
not "correct" them back.

## 2. How they were confirmed — two records, not one

The transcription was not simply accepted. It was checked cell-for-cell
against the PDF's own text layer, which is a differently-shaped record
produced by a different process.

**Result: 37 of 37 cells agree.**

Eleven cells appeared to differ on the first pass, and all eleven were
the **same single artefact**: the em-dash marking the empty `op #, An`
column extracts as a corrupt byte and splits the following number's
digits with a space, so `— 12 (2/1)+` reads as `Ã1 2 (2/1)+` and a
naive scan recovers `2 (2/1)`. Every one of the eleven sits in that
column, and in every one the transcription supplies the coherent
reading. Accounting for the artefact, agreement is total.

Crucially, **the four cells that mattered were never in the damaged
set** — ADDQ's and SUBQ's `An` columns hold real values rather than
dashes, and ANDI Long's `Dn` cell extracts cleanly. So the two records
agree on exactly the cells the release turned on.

This is ADR-0014 Decision 4's own standard met literally: a
transcription error would have had to be made twice, identically, in
two differently-shaped records.

## 3. What the confirmed table was actually worth

With Table 8-5 settled and Table 8-1 (Effective Address Calculation
Times) extracting cleanly and independently corroborated by R0388's CHK
measurements, **every immediate-instruction timing constant in this
codebase can be re-derived instead of trusted.**

There are **202** of them, transcribed by hand across many releases:

- **memory forms** = Table 8-5's `op #, M` base + Table 8-1's EA for
  that mode and size;
- **register forms** = Table 8-5's `op #, Dn` / `op #, An`, standalone;
- **six status forms** — `ANDI/EORI/ORI to CCR` and `to SR` — which
  share a mnemonic with Table 8-5's rows but are a different
  instruction with its own row in **Table 8-12**, at 20(3/0).

**All 202 agree.** Zero discrepancies.

That third group is worth noting: the check found them by refusing to
pass a constant no source cell claims, which is how six forms that had
been quietly folded in with the immediates got their own provenance.

## 4. The check is committed, not a one-off

`tests/check_immediate_timing_derivation.py`, wired into `verify`.

It encodes the two tables as data and reconstructs each constant from
them, failing on any disagreement **and** on any `k_timing_` constant
in the family that no source cell claims. A future release that adds a
form without a source cell, or mistypes one, fails the build.

The script's docstring carries the provenance in full — including that
Table 8-5 came from Francesco's transcription, when, and how it was
corroborated — so the basis travels with the check rather than living
only in this document.

## 5. Result

| | |
|---|---|
| Table 8-5 cells confirmed by two records | **37 / 37** |
| timing constants re-derived | **202 / 202** |
| values changed | **0** |
| flagged cells closed | **2** |

`verify`: **zero FAIL**, now including the derivation check.
