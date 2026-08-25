# R0392 — Quarantining the Oracle, Not the Model

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.

The brief's §3.2 says of TAS: *"quarantine, citing the corpus README."*
This release does that, and builds the register the instruction needs so
the next such case is a data entry rather than a special case.

## 1. Gate 0 — the model is right and the oracle says it is wrong

**MC68000 User's Manual, Table 8-6, verbatim row:**

> `T A S   Byte   4 (1/0)   14 (2/1)+`

This model publishes exactly that: base 14(2/1) plus the Table 8-1
effective-address time, one constant per form.

**The corpus's own README, verbatim:**

> *"STATUS: all of the tests except TAS and TRAPV are verified as
> good."*

and

> *"TAS does not model the 5-cycle read-modify-write timing."*

Measured, the divergence is **a uniform +4 in every memory addressing
mode and nowhere else** — 2,108 cases. `TAS Dn` agrees 392 of 392,
which is consistent: a register destination performs no
read-modify-write, so the README's disclaimer cannot apply to it.

Comparing against those 2,108 figures measures the oracle's disclosed
bug, not this model's behaviour. **No model change is warranted and
none was made.**

One thing deliberately not claimed: the residual is 4 and the README
says 5. Whether those are the same missing quantity is not something
the evidence here settles, so it is not asserted.

## 2. The register, and why it is a register

An oracle quarantine is the mirror image of this project's own
quarantines: ours disclose *our* gaps, this one discloses *theirs*.
Both need the same discipline, so R0370's rule is applied unchanged:

- every entry carries a written justification;
- **the register prints every run**, hit counts and all;
- **an entry that never fires must be removed**, not left as
  decoration.

That third rule decided what NOT to add. The README disclaims **two**
mnemonics, and the obvious move was to quarantine both — but **TRAPV
measures 2,500/2,500 on all five dimensions.** An entry for it would
never fire, so it is not written, and the disclaimer is recorded here
instead.

Only TAS's seven **memory** forms are listed; `TAS Dn` is deliberately
absent, because quarantining it would hide a real agreement.

The entries use the model's own `AM_CPU_OPCODE_TAS_*` encodings, one
per form, so the register can be checked against the dispatch table
line by line rather than by decoding a clever mask.

## 3. What it looks like

```
      QUARANTINED (oracle wrong)   2108

  oracle quarantine register (7 entries):
      TAS (An)         4AD0/FFF8     402 hit(s)
      TAS (An)+        4AD8/FFF8     438 hit(s)
      TAS -(An)        4AE0/FFF8     390 hit(s)
      TAS (d16,An)     4AE8/FFF8     375 hit(s)
      TAS (d8,An,Xn)   4AF0/FFF8     406 hit(s)
      TAS (xxx).W      4AF8/FFFF      43 hit(s)
      TAS (xxx).L      4AF9/FFFF      54 hit(s)
      reason: ...
```

An entry with zero hits prints `<-- NEVER FIRED: remove it` next to
itself. The register is not silent when nothing fires either: it says
so, because a quarantine that has quietly stopped applying is exactly
what R0370's rule exists to catch.

## 4. Result

TAS reads **100.00% on all five dimensions**, with the excluded 2,108
cases counted, named and justified in the output rather than folded
away.

Corpus-wide:

| | before | after |
|---|---|---|
| ALL FIVE | 252,779 (79.61%) | **254,887 (80.27%)** |
| EXACT, differs | 10,038 | **7,930** |
| QUARANTINED | — | 2,108 |

`verify`: **zero FAIL.**

## 5. What this does not do

It does not make TAS more correct — TAS was already publishing the
manual's figure. It stops a disclosed defect in the reference corpus
from being reported as a defect in this model, which is the same
distinction R0389 drew between *wrong* and *bounded*, applied to a
different source of false signal.
