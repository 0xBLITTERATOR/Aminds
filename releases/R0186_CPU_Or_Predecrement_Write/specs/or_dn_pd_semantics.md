# OR.L Dn,-(An) — Semantics

## Encoding

```
1000 DDD 011 100 AAA
```

Same shape as OR.L -(An),Dn (`MATCH = 0x80A0`), only the opmode field
changes from `010` (read) to `011` (write) — the established `+0x100`
write-opmode step. `AM_CPU_OPCODE_OR_L_DN_PD_MASK = 0xF1F8`,
`MATCH = 0x81A0`.

## Execution

```
new_address = An - 4                (computed FIRST, before any access)
dst = Memory32[new_address]         (fallible operation #1)
src = D[Dn]
result = src | dst
Memory32[new_address] = result      (fallible operation #2)
An = new_address                    (only on a successful write)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

## Decrement-then-read-modify-write ordering

Confirmed by direct inspection of AND's own `handle_and_l_dn_pd`: the
decrement is computed FIRST into a local variable, the read AND the
write both happen at that SAME new (post-decrement) address, and the
address-register write is committed ONLY after a successful WRITE —
not merely after the read, unlike the read-only direction (R0185). If
either the read or the write fails, the address register remains
completely untouched.

## Shared bounds check

In this project's own flat Memory model, a single read and the
subsequent write at the SAME address share one bounds check — a
genuinely separate write-only failure point does not exist here,
reused from R0178's/R0180's/R0182's/R0184's own finding.

## A7 aliasing

Applicable — the decrement reaches usp/ssp itself, per privilege mode.

## CCR reused unchanged from OR.L Dn,(An) (R0178)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
