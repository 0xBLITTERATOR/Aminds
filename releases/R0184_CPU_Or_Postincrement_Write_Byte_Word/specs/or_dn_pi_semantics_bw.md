# OR.B Dn,(An)+ / OR.W Dn,(An)+ — Semantics

## Encoding

```
OR.B Dn,(An)+: 1000 DDD 100 011 AAA   MASK 0xF1F8, MATCH 0x8118
OR.W Dn,(An)+: 1000 DDD 101 011 AAA   MASK 0xF1F8, MATCH 0x8158
```

From R0182's own `.L` `MATCH = 0x8198` (opmode `100`), byte is opmode
`100` and word is opmode `101` — the established mode-2-6 opmode step,
cross-checked against AND's own actual `AM_CPU_OPCODE_AND_B_DN_PI_MATCH
= 0xC118` / `AM_CPU_OPCODE_AND_W_DN_PI_MATCH = 0xC158`.

## Execution (byte)

```
address = An                             (the PRE-increment value)
dst = Memory8[address]                   (fallible operation #1)
src = D[Dn] & 0xFF
result = src | dst
Memory8[address] = result                (fallible operation #2)
An = address + postincrement_byte_amount(An)   (only on a successful write;
                                                  +2 for A7, +1 otherwise)
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Execution (word)

```
address = An                             (the PRE-increment value)
dst = Memory16[address]                  (fallible operation #1)
src = D[Dn] & 0xFFFF
result = src | dst
Memory16[address] = result               (fallible operation #2)
An = address + 2                         (only on a successful write;
                                            no A7 exception at word size)
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Read-modify-write-then-increment ordering

Reused unchanged from R0182's own `.L`-size finding (itself confirmed
via direct inspection of AND's own `handle_and_l_dn_pi`): the read
happens at the pre-increment address, the OR result is computed and
written back to that SAME address, and only then is the address
register incremented — only after a successful WRITE. This is the
OPPOSITE ordering from the READ direction (R0183), where the increment
follows the READ, not a write.

## The A7 byte-size stack-alignment exception, re-verified fresh for OR's write direction

Reused from MOVE's own R0029/R0031 finding, already re-confirmed for
OR's own read direction in R0183: at BYTE size only,
Postincrement/Predecrement of A7 advances by 2, not 1, to keep the
stack pointer word-aligned. Every other address register advances by
exactly 1 at byte size. Word size has no such exception at all. Applies
identically to the write direction, re-verified this Release by direct
inspection of AND's own `handle_and_b_dn_pi`'s own reuse of the shared
`postincrement_byte_amount()` helper, not assumed merely because
R0183 already re-verified it for the read direction.

## Shared bounds check

In this project's own flat Memory model, a single read and the
subsequent write at the SAME address share one bounds check — a
genuinely separate write-only failure point does not exist here,
reused from R0178's/R0180's/R0182's own finding.

## CCR reused unchanged from R0180's own byte/word write-direction formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
