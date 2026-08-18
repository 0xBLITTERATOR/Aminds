# CMP.L -(An),Dn — Semantics

## Encoding

```
1011 DDD 010 100 AAA
```

Same shape as R0126's own `CMP.L (An)+,Dn`, only the mode field (bits
5-3) changes: `100` (Predecrement) vs `011` (Postincrement).
`AM_CPU_OPCODE_CMP_L_PD_DN_MASK = 0xF1F8`, `MATCH = 0xB0A0`.

## Execution

```
new_address = An - 4               (computed first, NOT yet written to An)
b = Memory32[new_address]          (fallible read - the ONLY one)
An = new_address                   (side effect, committed ONLY on success)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written
pc += 2
```

## Ordering: decrement-then-read, commit only on success

The opposite ordering from Postincrement's own read-then-modify shape.
The decremented address is computed into a local variable first (since
it IS the address the read must target), but the actual register write
is deferred until after a successful read — if the read fails, `An` is
left completely untouched. This was independently re-confirmed here
(not assumed symmetric with Postincrement) via direct inspection of
SUB's own R0095 handler.

## Two independent facts

Same as Postincrement's own R0126 finding: CMP's own "compute but
never store" property applies ONLY to the comparison result. It does
NOT apply to the address register's own predecrement side effect,
which genuinely changes `An`.

## Failure mode

ONE fallible operation (the read at the decremented address). No
extension word.

## A7 aliasing: applicable, with the decrement reaching usp/ssp itself

Reused unchanged from R0124's/R0126's own finding — `An=A7` correctly
aliases `usp`/`ssp` per privilege mode, and the decrement is applied to
whichever one is currently active.
