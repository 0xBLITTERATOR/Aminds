# SUB.L #imm,Dn — Semantics

## Encoding

```
1001 DDD 010 111 100
```

Same shape as R0119's own PC-relative Indexed, only the sub-mode field
(bits 2-0) changes: `100` (Immediate) vs `011` (PC-relative indexed).

`AM_CPU_OPCODE_SUB_L_IMM_DN_MASK = 0xF1FF`, `MATCH = 0x90BC`.

Followed by two 16-bit extension words at `pc+2` forming a single
32-bit immediate value — NOT an address to dereference.

## Execution

```
b = Memory32[pc + 2]               (fallible read #1 - the ONLY one)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 6
```

No effective-address computation of any kind — the extension words
themselves ARE the operand's own value, reusing R0113's own
already-verified big-endian single-32-bit-read byte order.

## No write direction

For a GENUINELY DIFFERENT reason than the PC-relative family: an
immediate value has no address at all to write back to. Confirmed via
direct inspection of the cached Musashi source: the `sub 32 re .`
row's own allowed-ea legend (`A+-DXWL...`) has no uppercase `I`
letter — immediate is exclusively a source-side concept.

## Failure mode

ONE fallible operation only (the 32-bit immediate read at `pc+2`). No
"effective address read failure" test category applies — a genuinely
new, smaller test-suite shape than every prior SUB addressing mode.

## A7 aliasing: not applicable

No register operand of ANY role whatsoever, not even an index — the
extension words themselves ARE the value.
