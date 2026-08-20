# OR.B/W #imm,Dn — Semantics

## Encoding

```
OR.B #imm,Dn: 1000 DDD 000 111 100 + 16-bit immediate extension word (low byte real)
OR.W #imm,Dn: 1000 DDD 001 111 100 + 16-bit immediate extension word
```

From OR.L #imm,Dn's own R0209 `MATCH = 0x80BC`, byte is opmode `000`
(`MATCH = 0x803C`) and word is opmode `001` (`MATCH = 0x807C`) — the
established opmode step. `MASK = 0xF1FF` for both (identical to
R0209's own mask — the low 3 bits remain the fixed sub-mode selector
at every opmode).

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]              (fallible operation #1, the
                                         ONLY fallible operation)
b = (uint8_t)(ext_word & 0xFF)         (the low byte IS the operand;
                                         the high byte is real data on
                                         the wire but not part of the
                                         operand)
byte_result = (uint8_t)(D[Dn] & 0xFF) | b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape, except no masking is needed —
the full 16-bit `ext_word` IS the operand directly.

## THE KEY BYTE-SIZE QUIRK

Re-verified fresh against AND's own R0176 finding and Musashi's own
`m68ki_read_imm_8`: a byte-sized immediate is read as a FULL 16-bit
extension word via `am_memory_read16`, then masked to its own low 8
bits — NOT a direct `am_memory_read8` call. Immediate addressing has
no effective address at all, and real MC68000 hardware always fetches
extension words at full 16-bit width, never as a standalone byte. This
is a genuine departure from every OTHER byte-sized OR handler in this
project.

## ONE fallible operation only, at each size

No "effective address read failure" category exists at all for this
mechanism — reused unchanged from R0209's own finding.

## A7 aliasing: NOT APPLICABLE at either size

No register operand of ANY role whatsoever — reused unchanged from
R0209's own finding.

## Two-sided partial-width idiom

Reused unchanged from R0179: the destination's stale upper bits
survive; only the low byte/word is replaced by the OR result.

## Release granularity

READ direction, both sizes bundled into one Release — no write
direction exists at this mechanism to split against, mirroring ADD's
own R0086/AND's own R0176/OR's own R0183/R0187/R0191/R0195/R0199/
R0206/R0208 precedent. This Release closes OR's own ENTIRE
addressing-mode surface.

## Non-collision

Confirmed against OR.L #imm,Dn (R0209, opmode `010`), OR.B/W (An),Dn
(R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), and DIVU.W's
own opmode-011 shape. Word direction additionally confirmed
non-colliding against this Release's own new byte-direction row. This
is the project's own FINAL non-collision proof for OR's own
addressing-mode surface.
