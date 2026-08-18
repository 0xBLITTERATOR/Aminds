# CMP.L (d16,PC),Dn — Semantics

## Encoding

```
1011 DDD 010 111 010
```

Ea-mode `111`, register field `010` (PC-relative Displacement) — one
more than Absolute Long's own register field `001`. `MASK = 0xF1FF`
(unchanged from Absolute Short/Long). `MATCH = 0xB0BA` (one more than
R0136's own `0xB0B9`).

Followed by one 16-bit sign-extended displacement extension word.

## Execution

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend_16(ext_word)
base = pc + 2                      (the address of the extension word itself)
address = base + displacement
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 4
```

## PC-relative base is the extension word's own address

Reused unchanged from MOVE's own R0053/ADD's own R0081 finding. The
base is `pc+2` (the address of the extension word itself), NOT `pc`
(the opcode word's own address) and NOT `pc+4` (the address after the
extension word). Proven via a self-overlapping test: with a zero
displacement, the effective address is exactly `pc+2`.

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's own finding.

## CMP's own ONLY direction at this mechanism

Unlike Address Register Indirect through Absolute Long (which each
have exactly one CMP direction anyway, since CMP never writes), this
mechanism has no read/write-mirror pair to even consider: real 68000
hardware has no PC-relative destination addressing mode at all,
matching ADD's/SUB's own single-direction PC-relative pattern.

## No base address register at all

PC is not a general-purpose address register; there is no `An` field
in this encoding.
