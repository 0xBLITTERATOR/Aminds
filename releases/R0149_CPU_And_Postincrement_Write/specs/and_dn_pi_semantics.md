# AND.L Dn,(An)+ — Semantics

## Encoding

```
1100 DDD 100 011 AAA
```

Same shape as AND.L Dn,(An) (`MATCH = 0xC190`), only the ea-mode field
(bits 5-3) changes from `010` (Address Register Indirect) to `011`
(Postincrement) — the same `+0x08` ea-mode step AND.L (An)+,Dn's own
R0148 used relative to AND.L (An),Dn's own R0144. `AM_CPU_OPCODE_AND_L_DN_PI_MASK
= 0xF1F8`, `MATCH = 0xC198`.

## Execution

```
address = An                       (the PRE-increment value)
b = Memory32[address]              (fallible operation #1)
a = D[Dn]
result = a & b
Memory32[address] = result         (fallible operation #2, SAME address)
An = address + 4                   (only after a successful write)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

## Read-modify-write, then increment

Confirmed by direct inspection of ADD's own `handle_add_l_dn_pi`: the
old value is read at the pre-increment address, the AND result is
computed, the result is written back to that SAME pre-increment
address, and only THEN is the address register incremented by 4. If
either the read or the write fails, the address register remains
completely untouched (and, for the write-failure case, so does the
value already at that address — the write simply did not happen).

## Shared bounds check (reused from AND.L Dn,(An)'s own R0145 finding)

Since the read and the write happen at the identical address in this
project's own flat Memory model, a genuinely separate write-only
failure case does not exist: a successful destination read always
implies a successful destination write. This is documented, not
silently assumed, per the project's own established discipline.

## No A7 exception at .L size

Reused unchanged from R0148's own finding (itself reused from MOVE's
own R0029): the `+2`/`-2` A7 stack-alignment exception only applies to
byte-size Postincrement/Predecrement. At `.L` size, A7 (aliased to
usp/ssp per privilege mode) increments by the full 4.

## CCR reused unchanged from AND.L Dn,(An)'s own R0145

N/Z data-dependent, V/C unconditionally cleared, X never touched.
