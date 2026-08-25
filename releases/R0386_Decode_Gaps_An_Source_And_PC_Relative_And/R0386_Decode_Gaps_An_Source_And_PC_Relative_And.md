# R0386 — Two Decode Gaps: `An` as Source, and AND's `(d16,PC)`

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.

## 0. A note on the campaign's numbering

The brief's precondition says *"the group-0 frame campaign (R0374–R0379)
is frozen."* It ran as **R0378–R0385**: R0374–R0377 were already taken by
the Raspberry Pi 4 work, and Manifest §10.1 makes identifiers permanent.

**§2 of this brief is void by its own clause.** It opens *"only if
R0379's Gate 0 concluded that a 68000 detects an odd instruction address
within the transferring instruction."* R0383 concluded the opposite —
§6.3.10 attributes the fault to the **attempted access**, this model
already implements that, and the residual difference is the prefetch,
which was handed to Francesco under §6.3. §2 stays void until he rules.

## 1. §1.1 — `ADD` / `SUB` / `CMP` with `An` direct as source

**Only the word forms were missing.** The long forms were delivered at
R0360; measured against the corpus, `ADD.l`, `SUB.l` and `CMP.l` refuse
**zero** cases while the word forms refused **121 / 93 / 262 = 476** —
the brief's figures exactly.

### Gate 0: the byte exclusion, confirmed from the Authorized source

The brief is explicit that this must not be inferred from the corpus's
silence, because *"an absent test case is not a prohibition."*

**MC68000 User's Manual, verbatim:**

> *"Address registers do not support byte-sized operands."*

and

> *"In addition, the address registers can be used for word and
> long-word operations."*

So byte is excluded architecturally, not by absence of evidence.

### Not conflated with ADDA/SUBA/CMPA

Those are a different opcode family at opmodes 011 and 111, they write an
**address** register, and CMPA compares sign-extended at full width.
These three write a **data** register and set flags at word width. The
header comment says so at the constants.

## 2. §1.2 — `AND.B` and `AND.W` with `(d16,PC)`

A more precise gap than the brief describes, and the precision matters.

Both sizes **already had `(d8,PC,Xn)`**, and `AND.L` already had both
PC-relative forms. **Only two rows were missing.** Every one of the 54
refusals is an `xx3A` or `xx7A` encoding — `(d16,PC)` and nothing else —
which is exactly what those two rows cover.

The brief's §1.1 warns that an absent test case is not a prohibition, and
that cuts both ways: the corpus's silence on `(d8,PC,Xn)` is not evidence
it is missing. It was checked, and it is not.

### The sequencing note, honoured

The brief §1.2 says: *"if the group-0 campaign's R0376 (PC-relative reads
assert program space) is frozen, these new rows must carry that behaviour
from birth."*

It is frozen — as **R0384** — and they do. The word form reads through
`data_read16_program`. The byte form uses `am_memory_read8`, which
**cannot raise an Address Error at all**, because a byte access has no
alignment to violate, so no function code is ever presented for it. That
is stated rather than left as an apparent inconsistency.

## 3. Result

| family | refused before | after |
|---|---|---|
| ADD.w | 121 | **0** |
| SUB.w | 93 | **0** |
| CMP.w | 262 | **0** |
| AND.b | 28 | **0** |
| AND.w | 26 | **0** |

**Corpus-wide refusals: 5,530 → 5,000.** Every one of the 5,000 that
remain is Line A or Line F — §1.3, and the next release.

`sr` agrees **2500/2500** in all five families, which is the check that
matters for newly written flag semantics. `AND.b` reaches **100% on
registers and sr**; the others' register figures are their pre-existing
address-error cases, untouched by this release.

## 4. The dispatch arithmetic, predicted then measured

ADR-0018's exact counts move, and were **derived before being
observed**: three rows at mask `0xF1F8` (6 free bits, 64 opcodes each)
and two at `0xF1FF` (3 free bits, 8 each) give 192 + 16 = 208 new
opcodes.

| | before | predicted | measured |
|---|---|---|---|
| rows | 1,507 | 1,512 | **1,512** |
| covered opcodes | 45,624 | 45,832 | **45,832** |
| uncovered | 19,912 | 19,704 | **19,704** |

Prediction and measurement agree exactly, which is what establishes the
five rows cover precisely the intended set with no overlap.

## 5. Verification

- `verify`: **25,446 PASS, zero FAIL.** MCL68: `ALL_DONE` at 1,611,724.
- Five families measured before and after against the R0367 corpus.
