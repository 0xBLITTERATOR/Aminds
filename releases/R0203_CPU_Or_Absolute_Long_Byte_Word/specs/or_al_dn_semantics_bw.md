# OR.B/W (xxx).L,Dn — Semantics

## Encoding

```
OR.B (xxx).L,Dn: 1000 DDD 000 111 001 + 32-bit absolute-address extension
OR.W (xxx).L,Dn: 1000 DDD 001 111 001 + 32-bit absolute-address extension
```

From OR.L (xxx).L,Dn's own R0201 `MATCH = 0x80B9`, byte is opmode
`000` (`MATCH = 0x8039`) and word is opmode `001` (`MATCH = 0x8079`) —
the established opmode step. `MASK = 0xF1FF` for both (identical to
R0201's own mask — the low 3 bits remain the fixed sub-mode selector
at every opmode).

## Execution (byte shown; word identical shape at 16 bits)

```
address = Memory32[pc+2]               (fallible operation #1, single
                                         big-endian read, no
                                         sign-extension needed)
b = Memory8[address]                   (fallible operation #2)
byte_result = (uint8_t)(D[Dn] & 0xFF) | b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 6
```

Word direction is identical in shape: `Memory16` read for the source
value, `0x0000FFFF`/`0xFFFF0000` masks, `int16_t` sign-extension for
N. The 32-bit ADDRESS itself is never sign-extended at either size —
it is read directly as a single full-width value, unlike Absolute
Short's own 16-bit address which requires sign-extension.

## A7 aliasing: NOT APPLICABLE at either size

Absolute Long has no register operand at all, the same construction
reason established at R0197/R0201; genuinely simpler than Indexed's/
Displacement's own byte-size auto-modify exceptions, since there is no
auto-modify possible here at any size.

## Two-sided partial-width idiom

Reused unchanged from R0179: the destination's stale upper bits
survive; only the low byte/word is replaced by the OR result.

## Release granularity

READ direction, both sizes bundled into one Release — unlike OR's own
established split-by-DIRECTION convention at auto-modify mechanisms,
Absolute Long's own byte/word split is by SIZE only within the read
direction, since there is no further sub-case (no A7 exception, no
auto-modify) to warrant splitting further.

## Non-collision

Confirmed against OR.L (xxx).L,Dn (R0201, opmode `010`), OR.B/W
(An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), and
DIVU.W's own opmode-011 shape. Word direction additionally confirmed
non-colliding against this Release's own new byte-direction row.
