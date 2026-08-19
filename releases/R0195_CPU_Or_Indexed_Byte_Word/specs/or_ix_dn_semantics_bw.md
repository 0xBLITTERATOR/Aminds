# OR.B/W (d8,An,Xn),Dn — Semantics

## Encoding

```
OR.B (d8,An,Xn),Dn: 1000 DDD 000 110 AAA + brief extension word
OR.W (d8,An,Xn),Dn: 1000 DDD 001 110 AAA + brief extension word
```

From OR.L (d8,An,Xn),Dn's own R0193 `MATCH = 0x80B0`, byte is opmode
`000` (`MATCH = 0x8030`) and word is opmode `001` (`MATCH = 0x8070`) —
the same opmode-step substitution used at every prior OR byte/word
wave this segment (R0179, R0183, R0187, R0191). `MASK = 0xF1F8` for
both, unchanged.

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]                    (fallible operation #1)
index_value = (index is An) ? An : Dn
if index size == word: index_value = sign_extend_16_to_32(index_value)
base = An (source, from bits 2-0)
address = base + index_value + sign_extend_8_to_32(disp8)
b = Memory8[address]                         (fallible operation #2)
byte_result = (uint8_t)(D[Dn] & 0xFF) | b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result    (upper 24 bits preserved)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read, `0x0000FFFF`/
`0xFFFF0000` masks, `int16_t` sign-extension for N.

## No A7 exception at either size or role

Indexed has no auto-modify side effect at all — re-confirmed per
AND's own R0162 finding that neither byte-size stack-alignment
exception applies here, for either the base role or the index role.
This is the READ direction only; A7 aliasing (usp/ssp substitution)
itself still applies normally to both roles, independent of the
byte-size auto-modify exception, which simply does not exist for
Indexed at any size.

## Two-sided partial-width idiom

Reused unchanged from R0179: the destination's stale upper bits
survive; only the low byte/word is replaced by the OR result.

## Non-collision

Confirmed against OR.L (d8,An,Xn),Dn (R0193, opmode `010`), OR.B/W
(An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), and
DIVU.W's own opmode-011 shape. Word direction additionally confirmed
non-colliding against this Release's own new byte-direction row
(opmode `000` vs `001`).
