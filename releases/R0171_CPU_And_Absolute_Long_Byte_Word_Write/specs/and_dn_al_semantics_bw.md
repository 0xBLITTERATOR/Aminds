# AND.B/W Dn,(xxx).L — Semantics

## Encoding

```
AND.B Dn,(xxx).L: 1100 DDD 100 111 001 + 32-bit absolute-address extension
AND.W Dn,(xxx).L: 1100 DDD 101 111 001 + 32-bit absolute-address extension
```

From R0170's own byte/word READ-direction `MATCH = 0xC039`/`0xC079`,
write is opmode `100`/`101` (`MATCH = 0xC139`/`0xC179`) via the
established `+0x100` write-opmode step. `MASK = 0xF1FF` for both
(identical to R0168's own mask, unchanged).

## Execution (byte shown; word identical shape at 16 bits)

```
address = Memory32[pc+2]               (fallible operation #1, single big-endian 32-bit read)
src = (uint8_t)(D[Dn] & 0xFF)
dst = Memory8[address]                 (fallible operation #2)
byte_result = src & dst
Memory8[address] = byte_result         (fallible operation #3, SAME address)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 6
```

Word direction is identical in shape: `Memory16` read/write, low-word
extraction, `int16_t` sign-extension for N.

## Fallible-operation count

Combines R0169's own extension-word-first read-modify-write ordering
with R0168's own single-32-bit-read, no-sign-extension address
computation, narrowed to byte/word width. THREE fallible Memory
operations per size (address-word read, destination read, destination
write), the read and write sharing one bounds check at the same
address (the "shared bounds check" finding, re-confirmed).

## No sign-extension

Reapplying R0168's/R0169's own finding for the WRITE direction too —
the 32-bit address is used directly at byte/word width, no sign-
extension involved.

## A7 aliasing: NOT APPLICABLE at either size

Re-confirmed for the WRITE direction too — Absolute Long has no
register operand at all.

## Non-collision

Confirmed against AND.L (xxx).L,Dn (R0168, opmode `010`), AND.L
Dn,(xxx).L (R0169, opmode `110`), AND.L Dn,(xxx).W (R0165, sub-mode
`000`), AND.B/W Dn,Dn (R0019, mode `000`), and MULU.W's own
opmode-011 shape.
