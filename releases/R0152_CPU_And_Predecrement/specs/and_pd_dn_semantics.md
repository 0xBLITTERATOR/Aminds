# AND.L -(An),Dn — Semantics

## Encoding

```
1100 DDD 010 100 AAA
```

Same shape as AND.L (An),Dn (`MATCH = 0xC090`), only the ea-mode field
(bits 5-3) changes from `010` (Address Register Indirect) to `100`
(Predecrement). `AM_CPU_OPCODE_AND_L_PD_DN_MASK = 0xF1F8`,
`MATCH = 0xC0A0`.

## Execution

```
new_address = An - 4                (computed FIRST, before any access)
b = Memory32[new_address]           (the ONLY fallible operation)
An = new_address                    (only on a successful read)
a = D[Dn]
result = a & b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

## Decrement-then-read ordering

Confirmed by direct inspection of ADD's own `handle_add_l_pd_dn`: the
decrement is computed FIRST into a local variable, the read happens at
the NEW (post-decrement) address, and the address-register write is
committed ONLY on a successful read. This is the OPPOSITE ordering
from Postincrement's own read-then-modify (R0148), independently
re-confirmed for AND rather than assumed symmetric merely because
CMP's own R0128 already established the same shape for CMP.

## A7 aliasing

Applicable — the decrement reaches usp/ssp itself, per privilege mode.
At `.L` size there is no stack-alignment exception (the `-4` decrement
is already even); the byte-size decrement exception
(`predecrement_byte_amount`) is not exercised at this Release, which
opens the mechanism at `.L` size only.

## CCR reused unchanged from AND.L (An),Dn (R0144)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
