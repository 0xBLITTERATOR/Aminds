# SUB.L (xxx).W,Dn — Semantics

## Encoding

```
1001 DDD 010 111 000
```

The opmode field (bits 8-6) is `010` (long, `<ea>,Dn`, same as
R0087's own plain-indirect form). Bits 5-3 (normally the ea-mode
field) are `111` — MC68000 addressing mode 111, the "extended" mode.
Bits 2-0 (normally the An/Xn register field) are `000` — a FIXED
sub-mode selector distinguishing Absolute Short from Absolute Long
(`001`), the two PC-relative forms (`010`/`011`), and Immediate
(`100`), not a variable register.

`AM_CPU_OPCODE_SUB_L_AW_DN_MASK = 0xF1FF`, `MATCH = 0x90B8`.

Followed by one 16-bit extension word at `pc+2`, interpreted as a
signed 16-bit value.

## Execution

```
ext_word = Memory16[pc + 2]                    (fallible read #1)
address = sign_extend32(ext_word)

b = Memory32[address]                          (fallible read #2)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 4
```

No `read_address_register` call at all: the effective address IS the
sign-extended extension word, reused unchanged from MOVE's own R0045/
ADD's own R0075 finding.

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

This is the first SUB addressing mode where A7-independence holds by
construction — there is no register operand at all, so there is
nothing for A7 to alias to.
