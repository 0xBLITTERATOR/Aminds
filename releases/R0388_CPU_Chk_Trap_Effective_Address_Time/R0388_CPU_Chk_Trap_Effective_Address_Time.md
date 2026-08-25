# R0388 — CHK's Trap Cost: the "+" That Was Never Added

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.
**New numbered convention:** X-C8 (registers R0387's cell — see §5).

The brief gives CHK three failing columns and asks for a release of its
own. It gets one. But **only one of the three is a defect**, and saying
which is most of this release's value.

## 1. The measured position, and a discrepancy with the brief

The brief cites CHK at *sr 10.9%, memory 23.6%, cycles 19.6%*. Measured
against the corpus on the R0387 tree, before any change here:

| | brief | measured |
|---|---|---|
| sr | 10.9% | **45.72%** |
| memory | 23.6% | **14.40%** |
| cycles | 19.6% | **11.92%** |
| registers | — | 86.40% |
| pc | — | 100.00% |

I cannot account for the difference and am not going to invent an
explanation for it. The measurements above are reproducible with
`tools/vecflat.py` piped into `build/am68k_vectors`; the figures in this
document are all from that command, on this tree.

## 2. Gate 0 — what the sources actually say

**PRM, CHK, Condition Codes, verbatim:**

> *"X — Not affected. **N — Set if Dn < 0; cleared if Dn > effective
> address operand; undefined otherwise.** Z — Undefined. V —
> Undefined. C — Undefined."*

**Two timing rows, both carrying the "+":**

- Table 8-12: `CHK (No Trap) — 10 (1/0)+`
- Table 8-14: `CHK Instruction — 40 (4/3)+`

and §8.12 defines the marker: *"must be added to those of the effective
address calculation where indicated by a plus sign (+)."*

## 3. Column by column — three of the four were never defects

### sr (45.72%) — correct wherever the manual defines it

N is the **only** defined bit. Across all 1,326 trapping cases the
corpus's N follows the manual's rule exactly, X is never affected, S is
always set and T always cleared — and this model implements that same
rule. **Defined-bit divergences: zero.**

Every remaining sr divergence is in **Z, V or C**, which the manual
declares Undefined. That is the class §3.3 of the brief already closed
for ABCD/SBCD/NBCD and BTST, on the same documentary grounds. Not
chased, by rule (R0367 S-6).

### memory (14.40%) — a consequence, not an independent fault

Two sources, both already accounted for:

- the 977 **Address Error** cases stack a group-0 frame whose IR, PC and
  undefined SSW bits are out of scope on documentary grounds — the
  manual calls the stacked PC *"unpredictable"*. Run through the R0378
  frame instrument, those 977 cases agree **977/977 (100%)** on SSW
  defined bits, on access address, and on status register;
- the 1,281 **CHK trap** cases stack an SR that carries the undefined
  Z/V/C bits of the previous item into memory.

The stacked **PC** was verified independently and is already right in
all eleven addressing modes — `+2, +2, +2, +2, +4, +4, +4, +6, +4, +4,
+4`, matching the corpus case for case.

### registers (86.40%) — the withdrawn ADR-0019's question, unchanged

All 340 divergences are `(An)+` / `-(An)` side effects on a faulting
operand read: the corpus commits the register update across the Address
Error in **166 + 174 = 340 of 340** cases, unanimously.

That is exactly ADR-0019's claim, which **failed Gate 2 and was
withdrawn** because the commit rule proved instruction-specific rather
than a property of the addressing mode. The reviewer's recommendation
was a redraft **narrowed to single-access operands, with MOVEM
excluded**. CHK is a single-access operand instruction, and its
340/340 unanimity is a clean data point for that redraft — **recorded
as evidence, not implemented.** Implementing it here would be deciding
an open architectural question inside a timing release (§6.3).

### cycles (11.92%) — the one real defect

Every CHK trap published a flat **40(4/3)** regardless of addressing
mode. Table 8-14's row carries a `+`, and it was never added.

## 4. The fix, which an already-ratified ADR had already specified

**ADR-0014 Decision 2, verbatim:**

> *"6 CHK 40(4/3), **base**, the form's own "+" EA time added by its
> handler"*

The central publisher writes the base — it knows the vector, not the
addressing mode — and the handler completes it. Nothing completed it.
So this is an implementation defect against a ratified decision, and
**needs no new ADR and no amendment**.

The addend is derived from the two rows rather than transcribed. Both
carry the same Table 8-1 addend, so subtracting one row from the other
leaves a mode-independent constant:

```
trap cell = no-trap cell + (40-10, 4-1, 3-0) = no-trap cell + (30, 3, 3)
```

The eleven no-trap cells already hold `10 + EA`, so no second
eleven-row table is transcribed — and no second chance to mistranscribe
one is created (§7.2).

### Why the defect survived

`test_chk_timing` covered all eleven Table 8-12 no-trap cells and **the
trapping path not at all.** Worth noting for the next release of this
shape: a `Dn`-form trap test would not have caught it either, because
Dn's EA cost is zero and `40 + 0` is `40`. The three tests added here
span the addend deliberately — zero (`Dn`, 40), small (`(An)`, 44) and
largest (`(xxx).L`, 52).

## 5. X-C8 — closing an ADR-0014 compliance gap left by R0387

ADR-0014 Decision 2 states that `am_cpu_raise_exception` *"touches
nothing … for 10/11 (Table 8-14 has no A-line/F-line row; no
fabrication)"*. **R0387 added exactly those two vectors** and its
release document did not cite the ADR.

The ADR's own Future Implications provide the path:

> *"any A-line/F-line decode acquire mapping entries only when a
> Release generates them, with Table 8-14 rows or **registered
> conventions of their own**."*

R0387 documented and labelled the convention but never **numbered** it,
which is what Decision 5's exception list requires. Registered here as
**X-C8 — Line 1010 / Line 1111 Emulator entry cost, 34(4/3), class C**,
with its basis and its overturning condition unchanged from R0387.
R0387 is frozen and is not edited (§11.2); this is the correct place.

## 6. Result

| | before | after |
|---|---|---|
| CHK cycles | 298 / 2500 — 11.92% | **599 / 2500 — 23.96%** |
| ALL FIVE | 13 | **48** |

The residual is uniform and bounded. Every case now falls in exactly
one of three buckets, with nothing else:

| | |
|---|---|
| Address Error — publishes CONVENTION, not comparable (ADR-0010, H-8) | 977 |
| agrees exactly | 599 |
| **ours − corpus = +2, never any other value** | 924 |

**Every non-trapping case now agrees**; every trapping case agrees or is
the uniform +2. That +2 is the manual against the corpus: the manual's
`40 + EA` is the **upper** of the two values the corpus reports in every
one of the eleven modes, and no predicate over the operands separates
them — signed and unsigned comparison, the bound's sign, equality,
borrow, and the resulting N were each tested and each fails. Recorded
as a disclosed deviation; the manual wins (R0367 S-6).

`verify`: **25,454 PASS, zero FAIL.** MCL68 `ALL_DONE`. Corpus-wide:
**317,500 cases, 0 refused, 0 unparsed** — unchanged.
