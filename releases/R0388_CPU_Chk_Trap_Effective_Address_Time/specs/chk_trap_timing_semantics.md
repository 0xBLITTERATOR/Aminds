# Specification — CHK's Trapping Cost, and What CHK Already Got Right

## S-1 — A Table 8-14 row marked "+" is a base, and its handler owes the rest

`am_cpu_raise_exception` publishes the base; the handler adds the
form's effective-address time. This is **ADR-0014 Decision 2 as
ratified**, not a new rule:

> *"6 CHK 40(4/3), base, the form's own '+' EA time added by its
> handler"*

Two vectors carry the "+": **6 (CHK)** and **5 (Zero Divide)**. This
release completes vector 6. **Vector 5 is still publishing a bare
38(4/3)** and belongs to the DIVU/DIVS release (§3.2 of the campaign
brief), which must not forget it — the identical defect, one vector
over.

## S-2 — Derive the trap cell from the no-trap cell; do not transcribe a second table

Table 8-12's `CHK (No Trap) 10(1/0)+` and Table 8-14's `CHK Instruction
40(4/3)+` take the **same** Table 8-1 addend, so their difference is
mode-independent:

```
trap cell = no-trap cell + (30, 3, 3)
```

The eleven no-trap cells already carry `10 + EA`. A second eleven-row
table would be a second opportunity to mistranscribe the same data
(§7.2), and is therefore prohibited here.

## S-3 — CHK's condition codes: one defined bit, three undefined

**PRM, verbatim:** *"X — Not affected. N — Set if Dn < 0; cleared if
Dn > effective address operand; undefined otherwise. Z — Undefined.
V — Undefined. C — Undefined."*

N is defined **only** when the instruction traps; on the in-bounds path
it is "undefined otherwise" and this model leaves it, which is a legal
realisation. When both `Dn < 0` and `Dn > operand` hold, the negative
arm wins — the order the manual states, and the order the corpus
confirms.

**Z, V and C divergences against any oracle are not defects and are not
to be chased** (R0367 S-6; the same closure §3.3 of the brief applied to
ABCD/SBCD/NBCD and BTST).

## S-4 — Normative: a timing test must span the "+", not just exercise it

A `Dn`-form test of a "+"-marked row proves nothing about the "+",
because Dn's addend is zero and a handler that ignores the addend
entirely still passes.

**A "+"-marked row's acceptance tests must include at least one form
with a non-zero addend, and should include the largest one the family
takes.** CHK's trap path had eleven no-trap tests and no trap test at
all, which is how a flat 40 survived every release since R0299.

## S-5 — An open architectural question is not settled inside a timing release

CHK's register divergence is unanimous — 340 of 340 — and is exactly
the question the **withdrawn ADR-0019** left open, in exactly the
narrowed scope its Gate 2 reviewer recommended for the redraft
(single-access operand, not MOVEM).

It is recorded as **evidence for that redraft** and deliberately not
implemented. A release whose subject is a timing cell does not decide
an addressing-layer contract (§6.3).
