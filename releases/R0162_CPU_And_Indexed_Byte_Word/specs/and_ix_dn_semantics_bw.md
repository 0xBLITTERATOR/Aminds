# AND.B/W (d8,An,Xn),Dn — Semantics

## Encoding

```
AND.B (d8,An,Xn),Dn: 1100 DDD 000 110 AAA + brief extension word
AND.W (d8,An,Xn),Dn: 1100 DDD 001 110 AAA + brief extension word
```

From AND.L (d8,An,Xn),Dn's own R0160 `MATCH = 0xC0B0`, byte is opmode
`000` (`MATCH = 0xC030`) and word is opmode `001` (`MATCH = 0xC070`) —
the same opmode-step substitution used at every prior AND byte/word
wave this segment (R0146, R0150, R0154, R0158). `MASK = 0xF1F8` for
both, unchanged.

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]                    (fallible operation #1)
index_value = (index is An) ? An : Dn
if index size == word: index_value = sign_extend_16_to_32(index_value)
base = An (source, from bits 2-0)
address = base + index_value + sign_extend_8_to_32(disp8)
b = Memory8[address]                         (fallible operation #2)
byte_result = (uint8_t)(D[Dn] & 0xFF) & b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result    (upper 24 bits preserved)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read, `0x0000FFFF`/
`0xFFFF0000` masks, `int16_t` sign-extension for N.

## No A7 exception at either size or role

Indexed has no auto-modify side effect at all — re-confirmed per
ADD's own R0074 finding that neither byte-size stack-alignment
exception applies here, for either the base role or the index role.
This is the READ direction only; A7 aliasing (usp/ssp substitution)
itself still applies normally to both roles, independent of the
byte-size auto-modify exception, which simply does not exist for
Indexed at any size.

## Two-sided partial-width idiom

Reused unchanged from R0146: the destination's stale upper bits
survive; only the low byte/word is replaced by the AND result.

## Non-collision

Confirmed against AND.L (d8,An,Xn),Dn (R0160, opmode `010`), AND.B/W
(An),Dn (R0146, ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`), and
MULU.W's own opmode-011 shape. Word direction additionally confirmed
non-colliding against this Release's own new byte-direction row
(opmode `000` vs `001`).
