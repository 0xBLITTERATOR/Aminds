# Specification — The First Word Cycle of a Long Access

## S-1 — The rule (normative)

A long access is two word cycles. **A group-0 frame reports the address
of the first one attempted.**

For an operand at `-(An)`, where the two cycles are at `An−4` and
`An−2`:

| | first cycle |
|---|---|
| ordinary long read | `An−4` |
| ordinary long write | `An−2` |
| any long access of `ADDX` or `SUBX` | `An−2` |

For every non-predecrement mode the two cycles are at the base and
base+2, and the first is the base.

## S-2 — Why ADDX and SUBX differ

They are **multiprecision** instructions and transfer the low word
first, so even their reads start where an ordinary read does not. This
is measured (344/344 for the source read, the destination read and the
write alike), not inferred.

## S-3 — Measure access ORDER, not fault addresses

Normative method, and the lesson of this release.

The rule was nearly missed because the read-modify-write families
(CLR, NEG, NOT, NEGX) **agreed with this model all along** — their read
comes first at the base — so the divergence appeared to be confined to
three arbitrary families rather than following a rule.

It resolved only when the access **order** was measured on
**non-faulting** cases, where it is directly observable. A fault address
tells you where the sequence stopped; only a completed sequence tells
you where it started.

## S-4 — Scope is by call site, not by default

`data_read32` and `data_write32` keep reporting the base. The
low-word-first variants are used at the three sites the evidence names.
A future long-access handler must decide which applies and cite its
evidence.
