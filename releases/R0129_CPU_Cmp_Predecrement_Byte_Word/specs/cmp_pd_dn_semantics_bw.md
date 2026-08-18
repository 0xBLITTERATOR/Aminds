# CMP.B/W -(An),Dn — Semantics

## Encoding

```
1011 DDD 000 100 AAA   (byte)
1011 DDD 001 100 AAA   (word)
```

Same shape as R0128's own `CMP.L -(An),Dn`, only the opmode field
(bits 8-6) changes: `000`=byte, `001`=word (vs `010`=long, R0128).
Mode stays `100` (Predecrement).

`AM_CPU_OPCODE_CMP_B_PD_DN_MASK = 0xF1F8`, `MATCH = 0xB020`.
`AM_CPU_OPCODE_CMP_W_PD_DN_MASK = 0xF1F8`, `MATCH = 0xB060`.

## Execution

```
new_address = An - decrement(size, An)   (computed first, NOT yet written)
b = Memory8/16[new_address]              (fallible read - the ONLY one)
An = new_address                         (side effect, committed ONLY on success)
a = D[Dn] & size-mask
result = a - b                           (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written
pc += 2
```

## Decrement amount

- Byte: `-1`, EXCEPT `An=A7` → `-2` (stack alignment — the established
  exception, reused unchanged via `predecrement_byte_amount()`).
- Word: `-2` always (already even, no A7 exception needed).

Both reused unchanged from SUB's own R0097 finding, re-confirmed here
via dedicated tests at each size.

## No write direction, X never touched, compute-but-discard, ordering

All facts reused unchanged from R0124's/R0128's own findings,
independently re-confirmed at byte/word width via the same Musashi
opcode-table rows.

## Failure mode

ONE fallible operation (the narrow read at the decremented address) at
either size. `An` is NOT decremented if the read fails.

## No adjacency hazard with CMPM

CMPM (memory-to-memory compare, both operands Postincrement) lives at
mode `001` with opmode `100`-`110` (bit 8 set) — entirely disjoint from
this Release's own mode `100`, opmode `000`/`001` rows. No collision.

## A7 aliasing

Reused unchanged from R0128's own finding, re-confirmed at both narrow
sizes, combined with the byte-size stack-alignment exception above.
