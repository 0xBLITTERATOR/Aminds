# OR.B (d16,An),Dn / OR.W (d16,An),Dn — Semantics

## Encoding

```
OR.B (d16,An),Dn: 1000 DDD 000 101 AAA + one 16-bit displacement word
OR.W (d16,An),Dn: 1000 DDD 001 101 AAA + one 16-bit displacement word
```

From R0189's own `.L` `MATCH = 0x80A8` (opmode `010`), byte is opmode
`000` and word is opmode `001` — the established mode-2-6 opmode step,
cross-checked against AND's own actual `AM_CPU_OPCODE_AND_B_DI_DN_MATCH
= 0xC028` / `AM_CPU_OPCODE_AND_W_DI_DN_MATCH = 0xC068`.

## Execution (byte)

```
ext_word = Memory16[pc + 2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
b = Memory8[address]                     (fallible operation #2)
a = D[Dn] & 0xFF
result = a | b
D[Dn] = (D[Dn] & 0xFFFFFF00) | result
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Execution (word)

```
ext_word = Memory16[pc + 2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
b = Memory16[address]                    (fallible operation #2)
a = D[Dn] & 0xFFFF
result = a | b
D[Dn] = (D[Dn] & 0xFFFF0000) | result
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Extension-word-first address computation

Reused unchanged from R0189's own `.L`-size finding: the displacement
extension word is read first, sign-extended, and added to the base
address register; only THEN is the source read. On either failure,
nothing commits and `pc` is not advanced.

## No A7 exception

Displacement addressing has no auto-modify side effect at all, so
neither the postincrement nor the predecrement byte-size stack-
alignment exception applies here, at either size.

## CCR reused unchanged from R0179's own byte/word formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
