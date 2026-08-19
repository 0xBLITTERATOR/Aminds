# AND.L Dn,(An) — Semantics

## Encoding

```
1100 SSS 100 010 AAA
```

Same shape as AND.L (An),Dn (`MATCH = 0xC090`), only the opmode field
(bits 8-6) changes from `000` (read direction) to `100` (write
direction). `AM_CPU_OPCODE_AND_L_DN_AI_MASK = 0xF1F8`,
`MATCH = 0xC190`.

## Execution

```
address = An
src = D[Dn]
dst = Memory32[address]            (fallible read #1)
result = src & dst
Memory32[address] = result         (fallible write #2)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
Dn is NEVER written (it is the source, not the destination)
An is NEVER written (no auto-modify at this mechanism)
pc += 2
```

## Read-modify-write, TWO fallible operations

Confirmed by direct inspection of ADD's own `handle_add_l_dn_ai`: the
OLD value at `<ea>` must be read first, before the AND result can be
computed, then the result is written back to the same address.

## Shared bounds check: no genuinely separate write-only failure case

In this project's own interim flat Memory model, read and write at the
same address share one bounds check. A successful destination read
therefore always implies a successful destination write — this is
recorded explicitly as a documented behavior (reused from ADD's own
R0060 finding), not silently assumed.

## No A7 exception at this mechanism

Reused unchanged from R0144's own finding, applicable identically at
the destination role.
