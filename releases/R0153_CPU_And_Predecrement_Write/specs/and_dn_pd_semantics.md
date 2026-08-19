# AND.L Dn,-(An) — Semantics

## Encoding

```
1100 DDD 100 100 AAA
```

Same shape as AND.L -(An),Dn (`MATCH = 0xC0A0`), only the opmode field
(bits 8-6) changes from `010` (read) to `100` (write) — the
established `+0x100` write-opmode step. `AM_CPU_OPCODE_AND_L_DN_PD_MASK
= 0xF1F8`, `MATCH = 0xC1A0`.

## Execution

```
new_address = An - 4                (computed FIRST, before any access)
b = Memory32[new_address]           (fallible operation #1)
a = D[Dn]
result = a & b
Memory32[new_address] = result      (fallible operation #2, SAME address)
An = new_address                    (only after a successful WRITE)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

## Decrement-then-read-modify-write ordering

Confirmed by direct inspection of ADD's own `handle_add_l_dn_pd`: the
decrement is computed FIRST into a local variable, the read AND the
write both happen at that SAME new (post-decrement) address, and the
address-register write is committed ONLY after a successful WRITE —
not merely after the read, unlike the read-only direction (R0152). If
either the read or the write fails, the address register remains
completely untouched.

## Shared bounds check

Reused from R0145's/R0147's/R0149's/R0151's own finding: since the
read and the write happen at the identical address in this project's
own flat Memory model, a genuinely separate write-only failure case
does not exist — a successful destination read always implies a
successful destination write.

## A7 aliasing

Applicable — the decrement reaches usp/ssp itself, per privilege mode.
No stack-alignment exception at `.L` size.

## CCR reused unchanged from AND.L Dn,(An)'s own R0145 write-direction formula

N/Z data-dependent, V/C unconditionally cleared, X never touched.

## Milestone

Both directions of AND's own Predecrement mechanism are now
established at `.L` size — the byte/word wave remains outstanding
before the mechanism is genuinely 100% complete at every size and
direction.
