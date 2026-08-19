# AND.B Dn,-(An) / AND.W Dn,-(An) — Semantics

## Encoding

```
AND.B Dn,-(An): 1100 DDD 100 100 AAA   MASK 0xF1F8, MATCH 0xC120
AND.W Dn,-(An): 1100 DDD 101 100 AAA   MASK 0xF1F8, MATCH 0xC160
```

From R0154's own byte/word read-direction `MATCH = 0xC020`/`0xC060`,
the write direction is at the established `+0x100` opmode step,
cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120` /
`AM_CPU_OPCODE_ADD_W_DN_PD_MATCH = 0xD160`.

## Execution (byte)

```
new_address = An - predecrement_byte_amount(An)   (computed FIRST;
                                                     -2 for A7, -1 otherwise)
b = Memory8[new_address]                 (fallible operation #1)
a = D[Dn] & 0xFF
result = a & b
Memory8[new_address] = result            (fallible operation #2, SAME address)
An = new_address                         (only after a successful write)
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Execution (word)

```
new_address = An - 2                     (computed FIRST; no A7 exception)
b = Memory16[new_address]                (fallible operation #1)
a = D[Dn] & 0xFFFF
result = a & b
Memory16[new_address] = result           (fallible operation #2, SAME address)
An = new_address                         (only after a successful write)
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Decrement-then-read-modify-write ordering

Combines R0153's own `.L`-size decrement-then-read-modify-write shape
with R0147's own narrow-width write-direction idiom, confirmed by
direct inspection of ADD's own `handle_add_b_dn_pd`/
`handle_add_w_dn_pd`: the decrement is computed FIRST into a local, the
read AND the write both happen at that SAME new address, and the
address-register write is committed ONLY after a successful WRITE.

## Shared bounds check

Reused from R0145's/R0147's/R0149's/R0151's/R0153's own finding: since
the read and the write happen at the identical address, a genuinely
separate write-only failure case does not exist.

## The A7 byte-size stack-alignment exception, re-confirmed for the WRITE direction

Reused from R0154's own READ-direction finding, independently
re-confirmed here for the WRITE direction: at BYTE size only, A7
decrements by 2, not 1, after the write. Every other address register
decrements by exactly 1 at byte size. Word size has no such exception
at either direction.

## CCR reused unchanged from R0147's own byte/word write-direction formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.

## Milestone

With this Release, AND's own Predecrement mechanism is 100% complete
at every size and direction — the THIRD of AND's own ten mechanisms to
reach that full state (after Address Register Indirect, R0144-R0147,
and Postincrement, R0148-R0151).
