# AND.B Dn,(An)+ / AND.W Dn,(An)+ — Semantics

## Encoding

```
AND.B Dn,(An)+: 1100 DDD 100 011 AAA   MASK 0xF1F8, MATCH 0xC118
AND.W Dn,(An)+: 1100 DDD 101 011 AAA   MASK 0xF1F8, MATCH 0xC158
```

From R0149's own `.L` `MATCH = 0xC198` (opmode `100`), byte is opmode
`100` and word is opmode `101` — the established mode-2-6 opmode step,
cross-checked against ADD's own actual `AM_CPU_OPCODE_ADD_B_DN_PI_MATCH
= 0xD118` / `AM_CPU_OPCODE_ADD_W_DN_PI_MATCH = 0xD158`.

## Execution (byte)

```
address = An                             (the PRE-increment value)
b = Memory8[address]                     (fallible operation #1)
a = D[Dn] & 0xFF
result = a & b
Memory8[address] = result                (fallible operation #2, SAME address)
An = address + postincrement_byte_amount(An)   (only after a successful write;
                                                  +2 for A7, +1 otherwise)
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Execution (word)

```
address = An                             (the PRE-increment value)
b = Memory16[address]                    (fallible operation #1)
a = D[Dn] & 0xFFFF
result = a & b
Memory16[address] = result               (fallible operation #2, SAME address)
An = address + 2                         (only after a successful write;
                                            no A7 exception at word size)
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Read-modify-write, then increment

Reused unchanged from R0149's own `.L`-size finding (itself confirmed
via direct inspection of ADD's own `handle_add_l_dn_pi`), combined with
R0147's own byte/word write-direction narrow read-modify-write shape:
the old value is read at the pre-increment address, the AND result is
computed, the result is written back to that SAME pre-increment
address, and only THEN is the address register incremented. If either
the read or the write fails, the address register remains completely
untouched.

## Shared bounds check (reused from R0145/R0147/R0149's own finding)

Since the read and the write happen at the identical address in this
project's own flat Memory model, a genuinely separate write-only
failure case does not exist: a successful destination read always
implies a successful destination write.

## The A7 byte-size stack-alignment exception, re-confirmed for the WRITE direction

Reused from R0150's own READ-direction finding, independently
re-confirmed here for the WRITE direction: at BYTE size only, A7
advances by 2, not 1, after the write. Every other address register
advances by exactly 1 at byte size. Word size has no such exception at
either direction.

## CCR reused unchanged from R0147's own byte/word write-direction formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.

## Milestone

With this Release, AND's own Postincrement mechanism is 100% complete
at every size and direction — the SECOND of AND's own ten mechanisms
to reach that full state (after Address Register Indirect, R0144-R0147).
