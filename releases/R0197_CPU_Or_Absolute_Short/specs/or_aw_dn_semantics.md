# OR.L (xxx).W,Dn — Semantics

## Encoding

```
1000 DDD 010 111 000 + 16-bit absolute-address extension word
```

The SIXTH OR addressing-mode mechanism — Absolute Short, mirroring
AND's own R0164 establishment pattern (itself mirroring MOVE's own
R0045/ADD's own R0075). OR's own FIRST mechanism living in MC68000
addressing mode `111` (the "extended" mode).

## A new mask shape

Unlike every prior OR addressing-mode row (ea-mode `010` through
`110`), whose own low 3 bits (the An/Xn register field) were always
WILDCARDED, mode `111`'s own low 3 bits are a SUB-MODE SELECTOR
(`000` = absolute short, `001` = absolute long, `010`/`011` =
PC-relative forms, `100` = immediate) — a FIXED part of the pattern,
not a variable register. `AM_CPU_OPCODE_OR_L_AW_DN_MASK = 0xF1FF`
(not `0xF1F8`). From R0177's own baseline `MATCH = 0x8090` (ea-mode
`010`), Absolute Short is ea-mode `111`, sub-mode `000`:
`AM_CPU_OPCODE_OR_L_AW_DN_MATCH = 0x80B8` (opmode `010` unchanged,
`+0x28` from the ea-mode step), cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_AW_DN_MATCH = 0xC0B8`.

## Execution

```
ext_word = Memory16[pc+2]              (fallible operation #1)
address = sign_extend_16_to_32(ext_word)
b = Memory32[address]                  (fallible operation #2)
result = D[Dn] | b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

No `read_address_register` call at all — the first OR addressing-mode
handler with zero register reads for its own address computation.

## Sign-extension

The effective address is `sign_extend_16_to_32(ext_word)`, reused
unchanged from MOVE's own R0045/ADD's own R0075/AND's own R0164
finding — an extension word with its own top bit set sign-extends to
a HIGH 32-bit address, not a low one.

## A7 aliasing: NOT APPLICABLE

This is the first OR addressing mode where this is true by
construction (no register operand at all) — a THIRD distinct reason
(after "no auto-modify" for Displacement/Indexed) for A7-independence,
reused from AND's own R0164 finding.

## CCR

Identical formula to R0177's own finding: N/Z data-dependent, V/C
unconditionally cleared, X never touched.
