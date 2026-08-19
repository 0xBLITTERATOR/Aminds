# AND.B (d16,An),Dn / AND.W (d16,An),Dn — Semantics

## Encoding

```
AND.B (d16,An),Dn: 1100 DDD 000 101 AAA   MASK 0xF1F8, MATCH 0xC028
AND.W (d16,An),Dn: 1100 DDD 001 101 AAA   MASK 0xF1F8, MATCH 0xC068
```

From R0156's own `.L` `MATCH = 0xC0A8` (opmode `010`), byte is opmode
`000` and word is opmode `001` — the established mode-2-6 opmode step,
cross-checked against ADD's own actual `AM_CPU_OPCODE_ADD_B_DI_DN_MATCH
= 0xD028` / `AM_CPU_OPCODE_ADD_W_DI_DN_MATCH = 0xD068`.

## Execution (byte)

```
ext_word = Memory16[pc+2]           (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
b = Memory8[address]                (fallible operation #2)
a = D[Dn] & 0xFF
result = a & b
D[Dn] = (D[Dn] & 0xFFFFFF00) | result
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Execution (word)

```
ext_word = Memory16[pc+2]           (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
b = Memory16[address]               (fallible operation #2)
a = D[Dn] & 0xFFFF
result = a & b
D[Dn] = (D[Dn] & 0xFFFF0000) | result
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Extension-word-first ordering, reused unchanged from R0156

The displacement extension word is read FIRST, sign-extended, added to
the base address register; only THEN is the source read. TWO fallible
Memory operations per size (extension word, effective address).

## No A7 exception at either size

Displacement has no auto-modify side effect at all, so NEITHER
byte-size stack-alignment exception (postincrement's or predecrement's)
applies here — re-confirmed explicitly for AND, per ADD's own R0071
finding.

## CCR reused unchanged from R0146's own byte/word formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
