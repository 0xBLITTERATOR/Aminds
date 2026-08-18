# CMP.L (An),Dn — Semantics

## Encoding

```
1011 DDD 010 010 AAA
```

Same shape as SUB.L (An),Dn's own R0087, top nibble `1011` (CMP)
instead of `1001` (SUB). `AM_CPU_OPCODE_CMP_L_AI_DN_MASK = 0xF1F8`,
`MATCH = 0xB090` (from CMP.L Dn,Dn's own `0xB080`, the established
`+0x10` ea-mode step from mode 000 to mode 010).

## Execution

```
b = Memory32[An]                   (fallible read - the ONLY one)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; An is NEVER written
pc += 2
```

## No write direction — permanent, structural, confirmed via Musashi

Direct inspection of the cached Musashi opcode-table source
(`m68k_in.c`) shows every `M68KMAKE_OP(cmp, ...)` row uses direction
`.` — there is no `re` (register-to-effective-address) row for CMP at
any size. This is unlike ADD/SUB, both of which have a real `re` row
at every applicable mechanism. This fact holds for CMP's entire
addressing-mode surface, not just this one mechanism — no future CMP
Release will ever need a "write direction" wave.

## X is never touched — confirmed via Musashi, not assumed

Musashi's own `cmp, 32, ., .` handler body sets only `FLAG_N`,
`FLAG_Z`, `FLAG_V`, `FLAG_C` — `FLAG_X` does not appear at all. This
was independently re-confirmed for the Address Register Indirect
mechanism specifically (not merely inherited from CMP.L Dn,Dn's own
R0012 finding without checking) by reading the actual handler source.

## Failure mode

ONE fallible operation (the source read at the address held in `An`).
Confirmed unchanged from ADD's/SUB's own Address Register Indirect
finding — plain indirect addressing has no extension word.

## A7 aliasing: applicable to the source

`read_address_register` is reused unchanged from SUB's own R0087
finding — an addressing-mode-level fact, safe to reuse across mnemonic
boundaries. `An=A7` correctly aliases `usp`/`ssp` per privilege mode.
