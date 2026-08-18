# CMP.B/W #imm,Dn — Semantics

## Encoding

```
CMP.B #imm,Dn:  1011 DDD 000 111 100   MASK 0xF1FF, MATCH 0xB03C
CMP.W #imm,Dn:  1011 DDD 001 111 100   MASK 0xF1FF, MATCH 0xB07C
```

Same shape as R0142's own `CMP.L #imm,Dn` (`MATCH = 0xB0BC`), only the
opmode field (bits 8-6) changes: `000` (byte, step `-0x80` from `.L`)
/ `001` (word, step `-0x40` from `.L`) vs `010` (long). `MASK =
0xF1FF` unchanged.

Followed by one 16-bit extension word.

## Execution

```
CMP.B:
  ext_word = Memory16[pc + 2]      (the ONLY fallible operation)
  b = ext_word & 0xFF              (low byte only; high byte is padding)
  a = D[Dn] & 0xFF
  result = a - b
  pc += 4

CMP.W:
  b = Memory16[pc + 2]             (the ONLY fallible operation; the full word IS the value)
  a = D[Dn] & 0xFFFF
  result = a - b
  pc += 4
```

N/Z/V/C set from `result` at the narrow width; X NEVER touched.

## Both sizes read a full 16-bit word regardless of width

Confirmed by direct inspection of ADD's own `handle_add_b_imm_dn`: the
68000 never uses odd-length instruction encoding, so even a byte-sized
immediate is padded to a full extension word (high byte ignored).

## Only ONE fallible operation, reused unchanged from R0142's own finding

No effective-address computation at either size.

## No base/index register, nothing to alias A7 against

Reused unchanged from R0142's own finding.
