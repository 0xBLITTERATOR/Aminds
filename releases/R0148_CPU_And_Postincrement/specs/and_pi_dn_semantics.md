# AND.L (An)+,Dn — Semantics

## Encoding

```
1100 DDD 010 011 AAA
```

Same shape as AND.L (An),Dn (`MATCH = 0xC090`), only the ea-mode field
(bits 5-3) changes from `010` (Address Register Indirect) to `011`
(Postincrement). `AM_CPU_OPCODE_AND_L_PI_DN_MASK = 0xF1F8`,
`MATCH = 0xC098`.

## Execution

```
address = An                       (the PRE-increment value)
b = Memory32[address]              (the ONLY fallible operation)
An = address + 4                   (only on a successful read)
a = D[Dn]
result = a & b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 2
```

## Read-then-increment ordering

Confirmed by direct inspection of ADD's own `handle_add_l_pi_dn`: the
read happens at the pre-increment address; the increment is applied
only after a successful read. A failed read leaves `An` completely
untouched.

## No A7 exception at .L size

Reused unchanged from MOVE's own R0029 finding: the `+2`/`-2` A7
stack-alignment exception only applies to byte-size Postincrement/
Predecrement. At `.L` size, A7 (aliased to usp/ssp per privilege mode)
increments by the full 4, same as any other address register.

## CCR reused unchanged from AND.L (An),Dn (R0144)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
