# OR.B/W (d16,PC),Dn — Semantics

## Encoding

```
OR.B (d16,PC),Dn: 1000 DDD 000 111 010 + 16-bit signed displacement
OR.W (d16,PC),Dn: 1000 DDD 001 111 010 + 16-bit signed displacement
```

From OR.L (d16,PC),Dn's own R0205 `MATCH = 0x80BA`, byte is opmode
`000` (`MATCH = 0x803A`) and word is opmode `001` (`MATCH = 0x807A`) —
the established opmode step. `MASK = 0xF1FF` for both (identical to
R0205's own mask — the low 3 bits remain the fixed sub-mode selector
at every opmode).

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
base = pc + 2                          (the address of the extension
                                         word itself, unchanged from
                                         R0205's own finding)
address = base + displacement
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

## NO WRITE DIRECTION, re-confirmed unchanged from R0205

The hardware restriction (PC-relative is not an "alterable" addressing
mode for any instruction) is size-independent — re-confirmed, not
newly discovered, at byte/word width too.

## A7 aliasing: NOT APPLICABLE at either size

Reused from R0205's own finding — no An/Dn register operand of any
kind, the base is the program counter itself.

## Two-sided partial-width idiom

Reused unchanged from R0179: the destination's stale upper bits
survive; only the low byte/word is replaced by the OR result.

## Release granularity

READ direction, both sizes bundled into one Release — no write
direction exists at this mechanism to split against, mirroring ADD's
own R0082/SUB's own R0118/CMP's own R0139/OR's own R0183/R0187/R0191/
R0195/R0199 precedent. This Release closes PC-relative Displacement
entirely.

## Non-collision

Confirmed against OR.L (d16,PC),Dn (R0205, opmode `010`), OR.B/W
(d16,An),Dn (R0191, ea-mode `101`), OR.B/W (An),Dn (R0179, ea-mode
`010`), OR.B/W Dn,Dn (R0019, mode `000`), and DIVU.W's own opmode-011
shape. Word direction additionally confirmed non-colliding against
this Release's own new byte-direction row.
