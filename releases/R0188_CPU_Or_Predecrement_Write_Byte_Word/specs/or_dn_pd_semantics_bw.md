# OR.B Dn,-(An) / OR.W Dn,-(An) — Semantics

## Encoding

```
OR.B Dn,-(An): 1000 DDD 100 100 AAA   MASK 0xF1F8, MATCH 0x8120
OR.W Dn,-(An): 1000 DDD 101 100 AAA   MASK 0xF1F8, MATCH 0x8160
```

From R0187's own byte/word read-direction `MATCH = 0x8020`/`0x8060`,
the write direction is at the established `+0x100` opmode step —
cross-checked against AND's own actual `AM_CPU_OPCODE_AND_B_DN_PD_MATCH
= 0xC120` / `AM_CPU_OPCODE_AND_W_DN_PD_MATCH = 0xC160`.

## Execution (byte)

```
new_address = An - predecrement_byte_amount(An)   (computed FIRST;
                                                     -2 for A7, -1 otherwise)
dst = Memory8[new_address]               (fallible operation #1)
src = D[Dn] & 0xFF
result = src | dst
Memory8[new_address] = result            (fallible operation #2)
An = new_address                         (only on a successful write)
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Execution (word)

```
new_address = An - 2                     (computed FIRST; no A7 exception)
dst = Memory16[new_address]              (fallible operation #1)
src = D[Dn] & 0xFFFF
result = src | dst
Memory16[new_address] = result           (fallible operation #2)
An = new_address                         (only on a successful write)
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 2
```

## Decrement-then-read-modify-write ordering

Reused unchanged from R0186's own `.L`-size finding: the decrement is
computed FIRST into a local, the read AND the write both happen at
that SAME new (post-decrement) address, and the address-register write
is committed ONLY after a successful WRITE — not merely after the
read.

## The A7 byte-size stack-alignment exception, re-verified fresh for OR's write direction

Applies identically to the WRITE direction, re-verified this Release
by direct inspection of AND's own `handle_and_b_dn_pd`'s own reuse of
the shared `predecrement_byte_amount()` helper, not assumed merely
because R0187 already re-verified it for the READ direction. Word size
has no such exception at either direction.

## Shared bounds check

In this project's own flat Memory model, a single read and the
subsequent write at the SAME address share one bounds check — a
genuinely separate write-only failure point does not exist here,
reused from R0178's/R0180's/R0182's/R0184's/R0186's own finding.

## CCR reused unchanged from R0180's own byte/word write-direction formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
