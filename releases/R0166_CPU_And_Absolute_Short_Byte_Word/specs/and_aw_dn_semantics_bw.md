# AND.B/W (xxx).W,Dn — Semantics

## Encoding

```
AND.B (xxx).W,Dn: 1100 DDD 000 111 000 + 16-bit absolute-address extension word
AND.W (xxx).W,Dn: 1100 DDD 001 111 000 + 16-bit absolute-address extension word
```

From AND.L (xxx).W,Dn's own R0164 `MATCH = 0xC0B8`, byte is opmode
`000` (`MATCH = 0xC038`) and word is opmode `001` (`MATCH = 0xC078`) —
the established opmode step. `MASK = 0xF1FF` for both (identical to
R0164's own mask — the low 3 bits remain the fixed sub-mode selector
at every opmode).

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]              (fallible operation #1)
address = sign_extend_16_to_32(ext_word)
b = Memory8[address]                   (fallible operation #2)
byte_result = (uint8_t)(D[Dn] & 0xFF) & b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read, `0x0000FFFF`/
`0xFFFF0000` masks, `int16_t` sign-extension for N.

## A7 aliasing: NOT APPLICABLE at either size

Absolute Short has no register operand at all, the same construction
reason established at R0164; genuinely simpler than Indexed's/
Displacement's own byte-size auto-modify exceptions, since there is no
auto-modify possible here at any size.

## Two-sided partial-width idiom

Reused unchanged from R0146: the destination's stale upper bits
survive; only the low byte/word is replaced by the AND result.

## Release granularity

READ direction, both sizes bundled into one Release — unlike AND's own
established split-by-DIRECTION convention at auto-modify mechanisms,
Absolute Short's own byte/word split is by SIZE only within the read
direction, since there is no further sub-case (no A7 exception, no
auto-modify) to warrant splitting further.

## Non-collision

Confirmed against AND.L (xxx).W,Dn (R0164, opmode `010`), AND.B/W
(An),Dn (R0146, ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`), and
MULU.W's own opmode-011 shape. Word direction additionally confirmed
non-colliding against this Release's own new byte-direction row.
