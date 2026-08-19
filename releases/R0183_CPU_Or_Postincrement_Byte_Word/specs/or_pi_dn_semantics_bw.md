# OR.B (An)+,Dn / OR.W (An)+,Dn — Semantics

## Encoding

```
OR.B (An)+,Dn: 1000 DDD 000 011 AAA   MASK 0xF1F8, MATCH 0x8018
OR.W (An)+,Dn: 1000 DDD 001 011 AAA   MASK 0xF1F8, MATCH 0x8058
```

From R0181's own `.L` `MATCH = 0x8098` (opmode `010`), byte is opmode
`000` and word is opmode `001` — the established mode-2-6 opmode step,
cross-checked against AND's own actual `AM_CPU_OPCODE_AND_B_PI_DN_MATCH
= 0xC018` / `AM_CPU_OPCODE_AND_W_PI_DN_MATCH = 0xC058`.

## Execution (byte)

```
address = An                             (the PRE-increment value)
b = Memory8[address]                     (the ONLY fallible operation)
An = address + postincrement_byte_amount(An)   (only on a successful read;
                                                  +2 for A7, +1 otherwise)
a = D[Dn] & 0xFF
result = a | b
D[Dn] = (D[Dn] & 0xFFFFFF00) | result
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Execution (word)

```
address = An                             (the PRE-increment value)
b = Memory16[address]                    (the ONLY fallible operation)
An = address + 2                         (only on a successful read;
                                            no A7 exception at word size)
a = D[Dn] & 0xFFFF
result = a | b
D[Dn] = (D[Dn] & 0xFFFF0000) | result
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Read-then-increment ordering

Reused unchanged from R0181's own `.L`-size finding (itself confirmed
via direct inspection of AND's own `handle_and_l_pi_dn`): the read
happens at the pre-increment address; the increment is applied only
after a successful read. A failed read leaves `An` completely
untouched.

## The A7 byte-size stack-alignment exception, re-verified fresh for OR

Reused from MOVE's own R0029/R0031 finding, already re-confirmed as
NOT applying at `.L` size in R0181: at BYTE size only,
Postincrement/Predecrement of A7 advances by 2, not 1, to keep the
stack pointer word-aligned. Every other address register advances by
exactly 1 at byte size. Word size has no such exception at all — 2 is
already even for every register, A7 included. Re-verified this Release
by direct inspection of AND's own `handle_and_b_pi_dn`'s own reuse of
the shared `postincrement_byte_amount()` helper, not assumed merely
because AND already reused it.

## CCR reused unchanged from R0179's own byte/word formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
