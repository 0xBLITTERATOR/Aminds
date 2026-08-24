# Specification — Decimal Correction and Predecrement Operand Order

## S-1 — `bcd_add` (ABCD)

```
lo   = (a & $F) + (b & $F) + X
corf = (lo > 9) ? 6 : 0
hi   = (a >> 4) + (b >> 4) + floor((lo + corf) / 16)
C = X = (hi > 9)
result = (a + b + X + corf + (C ? $60 : 0)) & $FF
```

The `floor((lo + corf) / 16)` term is normative: the low-digit
correction can carry **twice** into the high digit, and an
implementation that carries at most once is wrong.

## S-2 — `bcd_sub` (SBCD, and NBCD with a = 0)

```
lo   = (a & $F) - (b & $F) - X
corf = (lo < 0) ? 6 : 0
hi   = (a >> 4) - (b >> 4) + floor((lo - corf) / 16)
C = X = (hi < 0)
result = (a - b - X - corf - (((a - b - X) < 0) ? $60 : 0)) & $FF
```

Note the asymmetry with S-1, which is normative and deliberate: the
`$60` follows the **binary** borrow of the uncorrected difference here,
not the decimal one. It is **not** to be "tidied" into symmetry with
S-1; that was tried and measured, and the corpus rejects it.

Floor division must be written out. `>>` on a negative integer is
implementation-defined in C and may not be relied upon.

## S-3 — Both are correct on the defined domain, by construction

Over all 20,000 valid-BCD operand triples both reproduce plain decimal
arithmetic. `verify` asserts this exhaustively for ABCD and SBCD. Any
future change to these primitives must keep those tests passing; they
are the manual's own definition, and everything else in S-1 and S-2 is
convention over inputs the manual leaves undefined.

## S-4 — V is not modelled

The manual declares V undefined for ABCD, SBCD and NBCD. The corpus's
own V behaviour was not reproducible from any rule tried (best 97.77%).
V is therefore cleared, and no future release may model it on the
strength of curve-fitting alone (§6.4).

## S-5 — The same-register predecrement (normative)

For `-(Ay),-(Ax)` operand pairs with **Ay == Ax**, the register is
predecremented **twice**: source at `An − size`, destination at
`An − 2·size`, and the register ends at `An − 2·size`.

An implementation must derive the destination address from the **source
address already computed**, never from a second read of the register:
the register is written back only after both accesses succeed, so a
second read returns the original value.

This applies to all eight such handlers — `ABCD`, `SBCD`, and
`ADDX`/`SUBX` at all three sizes. For A7 the size is the stack-aligned
amount, so a same-register byte pair moves A7 by 4.

## S-6 — The MCL68 quarantine (amends R0369's specification)

`tests/mcl68/mcl68_run.c` carries a quarantine table of addresses the
runner steps over instead of treating as failures.

- An entry may be added **only** with a written justification showing
  that MCL68 contradicts a higher authority — the manual, or a
  demonstration that its expectations cannot be satisfied by any correct
  implementation.
- Every entry's reason is printed on every run. Quarantines are never
  silent.
- An entry that never fires must be **removed**. A quarantine that does
  nothing is an accusation with nothing behind it.
- The quarantine may not be used to step over a check the CPU simply
  fails. It exists for wrong oracles, not for inconvenient truths.
