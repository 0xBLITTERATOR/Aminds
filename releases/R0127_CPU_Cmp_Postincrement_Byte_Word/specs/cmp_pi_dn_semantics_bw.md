# CMP.B/W (An)+,Dn — Semantics

## Encoding

```
1011 DDD 000 011 AAA   (byte)
1011 DDD 001 011 AAA   (word)
```

Same shape as R0126's own `CMP.L (An)+,Dn`, only the opmode field
(bits 8-6) changes: `000`=byte, `001`=word (vs `010`=long, R0126).
Mode stays `011` (Postincrement).

`AM_CPU_OPCODE_CMP_B_PI_DN_MASK = 0xF1F8`, `MATCH = 0xB018`.
`AM_CPU_OPCODE_CMP_W_PI_DN_MASK = 0xF1F8`, `MATCH = 0xB058`.

## Execution

```
address = An
b = Memory8/16[address]            (fallible read - the ONLY one)
An = address + increment(size, An) (side effect, unconditional on success)
a = D[Dn] & size-mask
result = a - b                     (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written
pc += 2
```

## Increment amount

- Byte: `+1`, EXCEPT `An=A7` → `+2` (stack alignment — the established
  exception, reused unchanged via `postincrement_byte_amount()`).
- Word: `+2` always (already even, no A7 exception needed).

Both reused unchanged from SUB's own R0092 finding, re-confirmed here
via dedicated tests at each size.

## No write direction, X never touched, compute-but-discard

All three facts reused unchanged from R0124's/R0126's own findings,
independently re-confirmed at byte/word width via the same Musashi
opcode-table rows.

## Failure mode

ONE fallible operation (the narrow read at the pre-increment address)
at either size. `An` is NOT incremented if the read fails.

## A7 aliasing

Reused unchanged from R0126's own finding, re-confirmed at both narrow
sizes, combined with the byte-size stack-alignment exception above.
