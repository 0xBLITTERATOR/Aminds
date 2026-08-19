# AND.B/W Dn,(d8,An,Xn) — Semantics

## Encoding

```
AND.B Dn,(d8,An,Xn): 1100 DDD 100 110 AAA + brief extension word
AND.W Dn,(d8,An,Xn): 1100 DDD 101 110 AAA + brief extension word
```

From R0162's own byte/word READ-direction `MATCH = 0xC030`/`0xC070`,
write is opmode `100`/`101` (`MATCH = 0xC130`/`0xC170`) via the
established `+0x100` write-opmode step — the same step used at every
prior AND write-direction Release this segment.

## Execution (byte shown; word identical shape at 16 bits)

```
ext_word = Memory16[pc+2]                    (fallible operation #1)
index_value = (index is An) ? An : Dn
if index size == word: index_value = sign_extend_16_to_32(index_value)
base = An (destination, from bits 2-0)
address = base + index_value + sign_extend_8_to_32(disp8)
src = (uint8_t)(D[Dn] & 0xFF)
dst = Memory8[address]                       (fallible operation #2)
byte_result = src & dst
Memory8[address] = byte_result               (fallible operation #3, SAME address)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

Word direction is identical in shape: `Memory16` read/write, low-word
extraction, `int16_t` sign-extension for N.

## Extension-word-first read-modify-write ordering

Combines R0159's own byte/word write-direction three-fallible-
operation shape with R0160's own brief-extension-word index-decode
formula: the extension word is read FIRST, the effective address is
computed, THEN the destination is read and written at that same
address.

## Shared bounds check

Reused from every prior AND write-direction Release's own equivalent
finding — a genuinely separate write-only failure case does not
exist.

## No A7 exception at either size or role

Indexed has no auto-modify side effect at all — re-confirmed
explicitly for the WRITE direction too, per ADD's own R0074 finding
that neither byte-size stack-alignment exception applies here, for
either the base or the index role.

## Non-collision

Confirmed against AND.L Dn,(d8,An,Xn) (R0161, opmode `110`), AND.L
Dn,(An) (R0145, ea-mode `010`), AND.L Dn,Dn (R0016, mode `000`),
MULU.W's own opmode-011 shape, and (word direction only) this
Release's own new byte-direction row.
