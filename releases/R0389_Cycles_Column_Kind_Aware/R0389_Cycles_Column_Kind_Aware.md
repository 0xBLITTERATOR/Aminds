# R0389 — The Cycles Column Learns the Difference Between Wrong and Bounded

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.

The brief's §3.1 lists BCHG, BCLR and BSET as cycles-only problems.
**They have no defect.** The instrument was calling a disclosed maximum
a divergence, and every percentage built on that column inherited it.

Fixing the column immediately found a form that was publishing nothing
at all.

## 1. Gate 0 — what a published figure actually promises

ADR-0014 Decision 1 gives every published figure a **kind**, and three
of the five cannot be compared for equality:

- **MAXIMUM** — a tabulated maximum. Table 8-8's starred
  bit-manipulation register forms and DIVS/DIVU. Its promise is an
  upper bound, so equality is the wrong test.
- **CONVENTION** — an exception entry cost (ADR-0010, hypothesis H-8).
  It describes the *entry*, not the aborted instruction.
- **UNAVAILABLE** — no data attached to this form yet.

**Table 8-8, verbatim footnote:** *"\* Indicates maximum value; data
addressing mode only."*

The runner compared `n == length` for all of them. So every starred
form and every faulting case was counted as a cycle divergence — and,
much worse, the one genuinely alarming outcome had nowhere to appear:
**a corpus figure ABOVE a published maximum**, which does not merely
disagree, it falsifies the maximum.

## 2. §3.1's bit-manipulation items are not defects

Measured before any change: **7,500 cases across BCHG, BCLR and BSET,
of which 6,288 agree exactly and 1,212 are starred maxima the corpus
never exceeds.** Registers, sr, pc and memory were already 100%.

With the column corrected all three families read **100% on all five
dimensions**.

## 3. The instrument change

`cyc_ok` now means *"the published figure is not **contradicted** by
this case"*, which is not the same as *"equals it"*, and six counts are
printed under it so the distinction is never lost again:

```
  cycles (not contradicted)       2500 / 2500     100.00%
      EXACT, equal                 2090
      EXACT, DIFFERS               0
      MAXIMUM, corpus within it    410
      MAXIMUM, corpus ABOVE it     0   <-- falsifies the maximum
      CONVENTION (entry cost)      0   (not comparable)
      UNAVAILABLE (no data yet)    0
```

**This re-baselines the cycles and ALL FIVE columns across every
family. Figures from before R0389 are not comparable with figures
after it** — the old ones understated correctness in the starred and
faulting forms.

## 4. What the corrected column found immediately

### 4.1 A DIVS path that published nothing — fixed

**1,162 of 2,500 DIVS cases published kind `NONE`.** Not a wrong
figure: no figure, after a successful execution.

`divs_w_finish` has three `AM_OK` exits. The `0x80000000 / -1`
overflow publishes; the normal path publishes; **the general overflow
path did not** — and DIVU's corresponding overflow path publishes,
which is what makes this an omission rather than a judgement.

The row's `publishes_timing` gate is 1, so the dispatcher deliberately
writes nothing behind a handler returning `AM_OK`. In the vector runner
that shows as `NONE` only because it re-inits per case; **in a running
machine that path left the previous instruction's figures standing** —
precisely the stale-value failure ADR-0014 Decision 3 exists to make
structurally impossible.

One line. DIVS is now **100% not-contradicted**, `UNAVAILABLE` 0.

### 4.2 The last unattached cell in the corpus, and it is a known one

After the fix, **exactly one case in 317,500 publishes no data**:
`MOVE.L (d16,PC),(xxx).L`, opcode `23FA`.

That is not a discovery — it is one of the three cells ADR-0014 already
flagged:

> *"The flagged cells (MOVE.L (d16,PC)→(xxx).L; MOVEM's two; RTR) are
> settled by the batches that carry them — page image first, numbered
> convention only if the image is unobtainable."*

Left standing, deliberately. It is the flagged-cell procedure's job,
not this release's.

### 4.3 Every published maximum holds

**`MAXIMUM, corpus ABOVE it` is 0 in all 317,500 cases.** No published
maximum is falsified anywhere in the corpus. The old column could not
have told anyone this.

## 5. Two cells that need a page image, not a code change

The remaining §3.1 items — ADD.w and AND.l — resolve to two single
cells, and in both the model already publishes the manual's figure:

| form | we publish, per Table 8-5 | corpus | cases |
|---|---|---|---|
| `ADDQ.W #imm,An` | **4 (1/0)** | 8 | 118 |
| `ANDI.L #imm,Dn` | **14 (3/0)** | 16 | 19 |

Both are singleton outliers inside their own table. Table 8-5 gives
`SUBQ.W #imm,An` as **8 (1/0)** — the same operation shape as ADDQ, one
row down — and gives `ADDI.L`, `EORI.L`, `ORI.L` and `SUBI.L` to `Dn`
as **16 (3/0)** while ANDI alone reads 14.

**No value was changed on the corpus's say-so** (R0367 S-6). Two things
must be said plainly about why this is left open rather than settled:

1. The PDF text extraction is **visibly lossy in these very tables** —
   adjacent cells run together as `Ã1 2 (2/1)+`. So even "the manual
   says 4" is a reading of a damaged transcription, not a reading of
   the manual.
2. **The page image is unobtainable in this environment.** No PDF
   rasteriser is installed and layout-preserving extraction of that
   page returned nothing, so the first branch of the flagged-cell
   procedure could not be executed. Francesco can obtain one; **a
   single page image of MC68000UM Table 8-5 settles both cells.**

Recorded as flagged cells under the existing ADR-0014 procedure. The
same document's section 9 gives `SUBQ.W #imm,An` as `4 (1/0)`, which
disagrees with section 8 — further reason not to guess.

## 6. Result

| | |
|---|---|
| corpus | **317,500 cases, 0 refused, 0 unparsed** |
| ALL FIVE | **252,779 (79.61%)** |
| EXACT, equal | 251,694 |
| EXACT, differs | 10,038 |
| MAXIMUM, within | 4,276 |
| **MAXIMUM, exceeded** | **0** |
| CONVENTION | 51,491 |
| **UNAVAILABLE** | **1** — the known flagged cell |

`verify`: **25,460 PASS, zero FAIL.** MCL68: `ALL_DONE`.
