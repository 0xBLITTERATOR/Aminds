# CMP.L (An)+,Dn — Semantics

## Encoding

```
1011 DDD 010 011 AAA
```

Same shape as R0124's own `CMP.L (An),Dn`, only the mode field (bits
5-3) changes: `011` (Postincrement) vs `010` (Address Register
Indirect). `AM_CPU_OPCODE_CMP_L_PI_DN_MASK = 0xF1F8`, `MATCH = 0xB098`.

## Execution

```
address = An
b = Memory32[address]              (fallible read - the ONLY one)
An = address + 4                   (side effect, unconditional on success)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written
pc += 2
```

## Two independent facts

CMP's own "compute but never store" property applies ONLY to the
comparison result (`a - b`), never written to `Dn` or to memory. It
does NOT apply to the address register's own postincrement side
effect: `An` genuinely changes, exactly as it does for MOVE's/ADD's/
SUB's own Postincrement mechanism. These are two structurally separate
facts about this instruction and must not be conflated — a test suite
that only checks "nothing is ever written" without separately
confirming the address register DOES advance would miss a real bug.

## Ordering: read before increment

The read happens at the address register's own PRE-increment value;
the increment happens only after a successful read. If the read fails,
`An` is not incremented — the same failure-before-side-effect ordering
already established for every prior mnemonic's own Postincrement
handler.

## Failure mode

ONE fallible operation (the read itself, at the pre-increment address).
No extension word.

## A7 aliasing: applicable, with the increment reaching usp/ssp itself

`read_address_register`/`write_address_register` are reused unchanged
from SUB's own R0091 finding — `An=A7` correctly aliases `usp`/`ssp`
per privilege mode, and the increment is applied to whichever one is
currently active.
