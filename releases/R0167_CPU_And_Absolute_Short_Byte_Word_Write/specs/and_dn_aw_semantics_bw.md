# AND.B/W Dn,(xxx).W — Semantics

## Encoding

```
AND.B Dn,(xxx).W: 1100 DDD 100 111 000 + 16-bit absolute-address extension word
AND.W Dn,(xxx).W: 1100 DDD 101 111 000 + 16-bit absolute-address extension word
```

From R0166's own byte/word READ-direction `MATCH = 0xC038`/`0xC078`,
write is opmode `100`/`101` (`MATCH = 0xC138`/`0xC178`) via the
established `+0x100` write-opmode step. `MASK = 0xF1FF` for both
(identical to R0164's own mask, unchanged).

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]              (fallible operation #1)
address = sign_extend_16_to_32(ext_word)
src = (uint8_t)(D[Dn] & 0xFF)
dst = Memory8[address]                 (fallible operation #2)
byte_result = src & dst
Memory8[address] = byte_result         (fallible operation #3, SAME address)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read/write, low-word
extraction, `int16_t` sign-extension for N.

## Fallible-operation count

Combines R0165's own extension-word-first read-modify-write ordering
with R0164's own no-base-register address computation, narrowed to
byte/word width. THREE fallible Memory operations per size (extension
word, destination read, destination write), the read and write
sharing one bounds check at the same address (the "shared bounds
check" finding, re-confirmed).

## A7 aliasing: NOT APPLICABLE at either size

Re-confirmed for the WRITE direction too — Absolute Short has no
register operand at all.

## Test-authoring caution (applied from R0166)

R0166's own byte-direction failure test used a stale out-of-range
address (`0x03FF`) copied from the `.L`-direction test without
re-deriving it for byte width, causing a self-caught test-authoring
bug. This Release's own byte/word destination-read-failure tests use
a freshly-derived `0x0400` (1024, decimal — genuinely out of range at
any read width in this project's own 1024-byte interim Memory)
instead of reusing any prior direction's own constant by copy-paste.
Zero test-authoring bugs resulted.

## Non-collision

Confirmed against AND.L Dn,(xxx).W (R0165, opmode `110`), AND.B/W
(xxx).W,Dn (R0166, opmode `000`/`001`), AND.B/W Dn,(An) (R0147,
ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`), and MULU.W's own
opmode-011 shape.
