# OR.B/W (d8,PC,Xn),Dn — Semantics

## Encoding

```
OR.B (d8,PC,Xn),Dn: 1000 DDD 000 111 011 + index/W-L/displacement extension word
OR.W (d8,PC,Xn),Dn: 1000 DDD 001 111 011 + index/W-L/displacement extension word
```

From OR.L (d8,PC,Xn),Dn's own R0207 `MATCH = 0x80BB`, byte is opmode
`000` (`MATCH = 0x803B`) and word is opmode `001` (`MATCH = 0x807B`) —
the established opmode step. `MASK = 0xF1FF` for both (identical to
R0207's own mask — the low 3 bits remain the fixed sub-mode selector
at every opmode).

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]              (fallible operation #1)
index_is_an = bit 15 of ext_word
index_reg = bits 14-12 of ext_word
index_is_long = bit 11 of ext_word
disp8 = sign_extend_8_to_32(bits 7-0 of ext_word)
index_value = (index_is_an ? An : Dn)[index_reg]
if (!index_is_long) index_value = sign_extend_16_to_32(index_value & 0xFFFF)
base = pc + 2
address = base + index_value + disp8
b = Memory8[address]                   (fallible operation #2)
byte_result = (uint8_t)(D[Dn] & 0xFF) | b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read for the source
value, `0x0000FFFF`/`0xFFFF0000` masks, `int16_t` sign-extension for
N.

## NO WRITE DIRECTION, re-confirmed unchanged from R0207

The hardware restriction is size-independent — re-confirmed, not
newly discovered, at byte/word width too.

## A7 aliasing: NOT APPLICABLE to the base, APPLICABLE to the index

Reused from R0207's own finding — no base register at all, but the
index role (reused from R0193/R0207) can be A7 at either size.

## Two-sided partial-width idiom

Reused unchanged from R0179: the destination's stale upper bits
survive; only the low byte/word is replaced by the OR result.

## Release granularity

READ direction, both sizes bundled into one Release — no write
direction exists at this mechanism to split against, mirroring ADD's
own R0084/AND's own R0174/OR's own R0183/R0187/R0191/R0195/R0199/R0206
precedent. This Release closes PC-relative Indexed entirely.

## Non-collision

Confirmed against OR.L (d8,PC,Xn),Dn (R0207, opmode `010`), OR.B/W
(An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), and
DIVU.W's own opmode-011 shape. Word direction additionally confirmed
non-colliding against this Release's own new byte-direction row.

## Test-authoring discipline applied proactively

Reused R0207's own overlap-avoidance discipline from the outset: every
new test's own target address is deliberately chosen well clear of the
opcode/extension-word region, using a fixed `0x20` displacement
(target `0x32`) for handler-level tests and a computed per-iteration
displacement (target `0x220`) for the repeated-execution tests.
