# SUB.B/W #imm,Dn — Semantics

## Encoding

```
1001 DDD 000 111 100   (byte)
1001 DDD 001 111 100   (word)
```

Same shape as R0121's own `SUB.L #imm,Dn`, only the opmode field (bits
8-6) changes: `000`=byte, `001`=word (vs `010`=long, R0121). The
ea-mode/sub-mode fields (bits 5-0, `111100`) are unchanged from
R0121's own finding.

`AM_CPU_OPCODE_SUB_B_IMM_DN_MASK = 0xF1FF`, `MATCH = 0x903C`.
`AM_CPU_OPCODE_SUB_W_IMM_DN_MASK = 0xF1FF`, `MATCH = 0x907C`.

Followed by ONE 16-bit extension word at `pc+2`. For the byte form,
only the low 8 bits of that word are the real operand; the high byte
is real data on the wire but semantically irrelevant.

## Execution

```
ext = Memory16[pc + 2]             (fallible read #1 - the ONLY one)
b   = ext & 0xFF                   (byte form only; word form uses ext directly)
a   = D[Dn] & size-mask
result = a - b
D[Dn] = (D[Dn] & ~size-mask) | result
N/Z/V/C/X computed exactly as R0014's own byte/word finding
pc += 4                            (both sizes - one extension word only)
```

No effective-address computation of any kind — same as R0121's own
`.L`-size finding, just narrowed to one extension word instead of two.

## The key byte-size quirk

Reused directly from ADD's own R0086/MOVE's own R0058 finding: the
byte-size extension word is read via a FULL 16-bit `am_memory_read16`
and masked to its own low byte — never a direct 8-bit read — because
real MC68000 hardware always fetches extension words at 16-bit width,
regardless of the operand's own semantic size.

## No write direction

Unchanged from R0121's own reasoning, re-applies identically at byte/
word width: an immediate value has no address at all to write back to.

## Failure mode

ONE fallible operation only (the 16-bit extension-word read at
`pc+2`), at either size. No "effective address read failure" test
category applies — identical shape to R0121's own `.L`-size finding.

## A7 aliasing: not applicable

No register operand of ANY role whatsoever, not even an index — the
extension word itself IS the value.
