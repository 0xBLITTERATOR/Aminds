# CMP.L #imm,Dn — Semantics

## Encoding

```
1011 DDD 010 111 100
```

Ea-mode `111`, register field `100` (Immediate) — one more than
Absolute Long/PC-relative Displacement/PC-relative Indexed's own
register-field progression (`001`/`010`/`011`). `MASK = 0xF1FF`
(unchanged). `MATCH = 0xB0BC` (one more than R0140's own `0xB0BB`).

Followed by two 16-bit extension words forming the 32-bit immediate
value directly (big-endian, high word first).

## Execution

```
b = Memory32[pc + 2]               (the ONLY fallible operation - the immediate value itself)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; there is no base/index register to write either
pc += 6
```

## Only ONE fallible operation — the defining fact of this mechanism

Every other CMP mechanism (R0124-R0141) required TWO fallible Memory
operations (an extension word or address computation, then a separate
effective-address read). Immediate has no effective address at all —
the immediate value IS the operand, read directly from the instruction
stream. This is confirmed by direct inspection of ADD's own
`handle_add_l_imm_dn`, which likewise performs exactly one
`am_memory_read32` and no second read.

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's own finding.

## No base register, no index register, nothing to alias A7 against

The simplest mechanism in CMP's own entire addressing-mode surface —
there is no `An` field and no index sub-field in this encoding at all.

## CMP's own only direction at this mechanism

No instruction on real 68000 hardware has an Immediate destination
form — matching every other single-direction mechanism (PC-relative
Displacement, PC-relative Indexed) in CMP's own surface.
