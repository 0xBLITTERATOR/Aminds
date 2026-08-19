# AND.B -(An),Dn / AND.W -(An),Dn — Semantics

## Encoding

```
AND.B -(An),Dn: 1100 DDD 000 100 AAA   MASK 0xF1F8, MATCH 0xC020
AND.W -(An),Dn: 1100 DDD 001 100 AAA   MASK 0xF1F8, MATCH 0xC060
```

From R0152's own `.L` `MATCH = 0xC0A0` (opmode `010`), byte is opmode
`000` and word is opmode `001` — the established mode-2-6 opmode step,
cross-checked against ADD's own actual `AM_CPU_OPCODE_ADD_B_PD_DN_MATCH
= 0xD020` / `AM_CPU_OPCODE_ADD_W_PD_DN_MATCH = 0xD060`.

## Execution (byte)

```
new_address = An - predecrement_byte_amount(An)   (computed FIRST;
                                                     -2 for A7, -1 otherwise)
b = Memory8[new_address]                 (the ONLY fallible operation)
An = new_address                         (only on a successful read)
a = D[Dn] & 0xFF
result = a & b
D[Dn] = (D[Dn] & 0xFFFFFF00) | result
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Execution (word)

```
new_address = An - 2                     (computed FIRST; no A7 exception)
b = Memory16[new_address]                (the ONLY fallible operation)
An = new_address                         (only on a successful read)
a = D[Dn] & 0xFFFF
result = a & b
D[Dn] = (D[Dn] & 0xFFFF0000) | result
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Decrement-then-read ordering

Reused unchanged from R0152's own `.L`-size finding: the decrement is
computed FIRST into a local, the read happens at the NEW (post-
decrement) address, and the address-register write is committed ONLY
on a successful read.

## The A7 byte-size stack-alignment exception, re-confirmed for AND

Reused unchanged from MOVE's own R0035 finding, and independently
re-confirmed for AND for the FIRST time by this Release (R0152 opened
Predecrement at `.L` size only, where the exception does not apply):
at BYTE size only, Predecrement of A7 decrements by 2, not 1, to keep
the stack pointer word-aligned. Every other address register decrements
by exactly 1 at byte size. Word size has no such exception at all — 2
is already even for every register, A7 included.

## CCR reused unchanged from R0146's own byte/word formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
