# AND.B/W (An),Dn — Semantics

## Encoding

```
AND.B (An),Dn:  1100 DDD 000 010 AAA   MASK 0xF1F8, MATCH 0xC010
AND.W (An),Dn:  1100 DDD 001 010 AAA   MASK 0xF1F8, MATCH 0xC050
```

Same shape as AND.L (An),Dn's own R0144 `MATCH = 0xC090`, only the
opmode field (bits 8-6) changes: `000` (byte, step `-0x80` from `.L`)
/ `001` (word, step `-0x40` from `.L`) vs `010` (long).

## Execution (byte shown; word identical with 16-bit reads)

```
b = Memory8[An]                    (the ONLY fallible operation) / Memory16 (word)
a = D[Dn] & 0xFF (byte) / 0xFFFF (word)
result = a & b
D[Dn] = (D[Dn] & ~mask) | result   (destination's own upper bits preserved)
N/Z set from result at the narrow width; V/C unconditionally cleared; X NEVER touched
An is NEVER written (no auto-modify at this mechanism)
pc += 2
```

## Two-sided partial-width idiom, reused from R0019

Both the source read (narrow, exact width) and the destination write
(preserving upper bits) use the same idiom already established at
AND.B/W Dn,Dn (R0019), applied here to a Memory-sourced operand
instead of a register-sourced one.

## No A7 exception at this mechanism, reused from R0144

Reconfirmed independently at each size.
