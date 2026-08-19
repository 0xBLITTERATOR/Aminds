# AND.L (xxx).L,Dn — Semantics

## Encoding

```
1100 DDD 010 111 001 + 32-bit absolute-address extension (two words)
```

The SEVENTH AND addressing-mode mechanism — Absolute Long, MC68000
mode `111` with register-field sub-selector `001` (fixed, distinct
from Absolute Short's own `000`). Established first at `.L` size, read
direction, mirroring MOVE's own R0049/ADD's own R0078 establishment
pattern.

Same `MASK` shape as R0164 (`0xF1FF`) — only the MATCH's own low 3
bits change from `000` to `001`. `MATCH = 0xC0B9` (from R0164's own
`0xC0B8`, flipping bit 0 to select sub-mode `001` instead of `000`),
cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9` and MOVE's own actual
`AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`.

## Execution

```
address = Memory32[pc+2]               (fallible operation #1, single big-endian 32-bit read)
b = Memory32[address]                  (fallible operation #2)
result = D[Dn] & b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 6
```

## Re-verified, not assumed: only TWO fallible operations, not three

Reused directly from ADD's own R0078 finding: the 32-bit absolute
address is read with a SINGLE `am_memory_read32` call at `pc+2`, NOT
two separate 16-bit reads combined by hand — already big-endian,
most-significant-byte-first, matching the real MC68000's own
instruction-stream convention for a 32-bit value spanning two
consecutive extension words. No sign-extension either — the 32-bit
value read directly IS the address, since it is already full-width
(unlike Absolute Short's own 16-bit value).

## PC advancement

`pc += 6` (opcode word + FOUR bytes forming the 32-bit absolute
address) — a NEW advancement amount for AND, never used before in
AND's own history (every prior AND addressing mode used only `pc += 2`
or `pc += 4`), but already established by MOVE's own R0049/ADD's own
R0078.

## A7 aliasing: NOT APPLICABLE

Same by-construction reason as Absolute Short (R0164-R0167) — no
register operand at all.

## CCR

Identical formula to R0144's own finding.
