# CMP.B/W (An),Dn — Semantics

## Encoding

```
1011 DDD 000 010 AAA   (byte)
1011 DDD 001 010 AAA   (word)
```

Same shape as R0124's own `CMP.L (An),Dn`, only the opmode field (bits
8-6) changes: `000`=byte, `001`=word (vs `010`=long, R0124). Mode
stays `010` (Address Register Indirect).

`AM_CPU_OPCODE_CMP_B_AI_DN_MASK = 0xF1F8`, `MATCH = 0xB010`.
`AM_CPU_OPCODE_CMP_W_AI_DN_MASK = 0xF1F8`, `MATCH = 0xB050`.

## Execution

```
b = Memory8/16[An]                 (fallible read - the ONLY one)
a = D[Dn] & size-mask
result = a - b                     (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written; An is NEVER written
pc += 2
```

## Release granularity: a structural guarantee, not a choice

R0124's own Gate 0 independently confirmed via direct Musashi
inspection that CMP has no write direction at any mechanism, ever.
Bundling byte and word into one Release here is therefore not a
judgment call reused from ADD's/SUB's own precedent — it is a
structural consequence of that fact, and will hold at every one of
CMP's own remaining nine mechanisms too.

## No write direction, X never touched

Both facts reused unchanged from R0124's own `.L`-size finding, and
independently re-confirmed at byte/word width via the same Musashi
opcode-table rows (there is no `re` row for CMP at any size).

## Failure mode

ONE fallible operation (the narrow source read at the address held in
`An`) at either size. No extension word.

## A7 aliasing: applicable to the source

Reused unchanged from R0124's own finding, re-confirmed at both narrow
sizes via dedicated tests.
