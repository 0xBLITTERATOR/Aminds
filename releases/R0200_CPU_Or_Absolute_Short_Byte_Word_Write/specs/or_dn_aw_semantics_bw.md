# OR.B/W Dn,(xxx).W — Semantics

## Encoding

```
OR.B Dn,(xxx).W: 1000 DDD 100 111 000 + 16-bit absolute-address extension word
OR.W Dn,(xxx).W: 1000 DDD 101 111 000 + 16-bit absolute-address extension word
```

From R0199's own byte/word READ-direction `MATCH = 0x8038`/`0x8078`,
write is opmode `100`/`101` (`MATCH = 0x8138`/`0x8178`) via the
established `+0x100` write-opmode step. `MASK = 0xF1FF` for both
(identical to R0197's own mask, unchanged).

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]              (fallible operation #1)
address = sign_extend_16_to_32(ext_word)
src = (uint8_t)(D[Dn] & 0xFF)
dst = Memory8[address]                 (fallible operation #2)
byte_result = src | dst
Memory8[address] = byte_result         (fallible operation #3, SAME address)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read/write, low-word
extraction, `int16_t` sign-extension for N.

## Fallible-operation count

Combines R0198's own extension-word-first read-modify-write ordering
with R0197's own no-base-register address computation, narrowed to
byte/word width. THREE fallible Memory operations per size (extension
word, destination read, destination write), the read and write
sharing one bounds check at the same address (the "shared bounds
check" finding, re-confirmed).

## A7 aliasing: NOT APPLICABLE at either size

Re-confirmed for the WRITE direction too — Absolute Short has no
register operand at all.

## Non-collision

Confirmed against OR.L Dn,(xxx).W (R0198, opmode `110`), OR.B/W
(xxx).W,Dn (R0199, opmode `000`/`001`), OR.B/W Dn,(An) (R0180,
ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), and DIVU.W's own
opmode-011 shape.
