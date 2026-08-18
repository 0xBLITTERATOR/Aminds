# CMP.L (xxx).L,Dn — Semantics

## Encoding

```
1011 DDD 010 111 001
```

Ea-mode `111`, register field `001` (Absolute Long) — one more than
Absolute Short's own register field `000`. `MASK = 0xF1FF` (unchanged
from Absolute Short). `MATCH = 0xB0B9` (one more than R0134's own
`0xB0B8`).

Followed by one 32-bit extension word holding the absolute address
directly.

## Execution

```
address = Memory32[pc + 2]         (fallible read #1 - the FULL address, no sign-extension)
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 6
```

## No sign-extension at all

Unlike Absolute Short's own 16-bit sign-extended extension word,
Absolute Long's extension word IS the full 32-bit effective address
directly. There is nothing to sign-extend since the value is already
full-width. This is a genuinely new fact confirmed by direct inspection
of ADD's own `handle_add_l_al_dn`, not assumed by analogy with
Absolute Short.

## pc advances by 6, not 4

The extension word is 4 bytes (not 2), so total instruction length is
2 (opcode) + 4 (address) = 6 bytes.

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0134's own finding, restated with the
first read now 32-bit rather than 16-bit.

## No base register at all

Reused unchanged from R0134's own finding.
