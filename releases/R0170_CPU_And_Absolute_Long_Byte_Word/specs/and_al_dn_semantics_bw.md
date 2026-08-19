# AND.B/W (xxx).L,Dn — Semantics

## Encoding

```
AND.B (xxx).L,Dn: 1100 DDD 000 111 001 + 32-bit absolute-address extension
AND.W (xxx).L,Dn: 1100 DDD 001 111 001 + 32-bit absolute-address extension
```

From AND.L (xxx).L,Dn's own R0168 `MATCH = 0xC0B9`, byte is opmode
`000` (`MATCH = 0xC039`) and word is opmode `001` (`MATCH = 0xC079`) —
the established opmode step. `MASK = 0xF1FF` for both (identical to
R0168's own mask, unchanged).

## Execution (byte shown; word identical shape at 16 bits)

```
address = Memory32[pc+2]               (fallible operation #1, single big-endian 32-bit read)
b = Memory8[address]                   (fallible operation #2)
byte_result = (uint8_t)(D[Dn] & 0xFF) & b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 6
```

Word direction is identical in shape: `Memory16` read, `0x0000FFFF`/
`0xFFFF0000` masks, `int16_t` sign-extension for N.

## No sign-extension

Reapplying R0168's own finding — the 32-bit address is used directly
at byte/word width too, since it is already full-width. No
Absolute-Short-style sign-extension applies here at any size.

## A7 aliasing: NOT APPLICABLE at either size

Absolute Long has no register operand at all, the same construction
reason established at R0164/R0168.

## Two-sided partial-width idiom

Reused unchanged from R0146: the destination's stale upper bits
survive; only the low byte/word is replaced by the AND result.

## Release granularity

READ direction, both sizes bundled into one Release, mirroring R0166's
own precedent at Absolute Short.

## Non-collision

Confirmed against AND.L (xxx).L,Dn (R0168, opmode `010`), AND.L
(xxx).W,Dn (R0164, sub-mode `000`), AND.B/W (An),Dn (R0146, ea-mode
`010`), AND.B/W Dn,Dn (R0019, mode `000`), and MULU.W's own
opmode-011 shape. Word direction additionally confirmed non-colliding
against this Release's own new byte-direction row.
