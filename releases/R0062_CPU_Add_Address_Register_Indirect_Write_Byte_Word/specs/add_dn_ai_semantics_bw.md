# Technical Specification — ADD.B/W Dn,(An) Semantics
Release: R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word

## Objective
Derive `ADD.B Dn,(An)` / `ADD.W Dn,(An)`'s encoding as R0060's own
byte/word second wave for the write (read-modify-write) direction,
mirroring R0026->R0028's own analogous pattern for MOVE. This closes
ADD's own plain Address Register Indirect matrix completely — all
three sizes, both directions — the FIRST ADD addressing-mode
mechanism to reach that state.

## Encoding

```
ADD.B Dn,(An): 1101 DDD 100 010 AAA
ADD.W Dn,(An): 1101 DDD 101 010 AAA
```
No extension word.

## Same MASK shape, opmode changes from `110` to `100`/`101`

`AM_CPU_OPCODE_ADD_B_DN_AI_MASK = AM_CPU_OPCODE_ADD_W_DN_AI_MASK =
0xF1F8`. `AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
`AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`. Verified via direct bit
construction and cross-checked against Musashi's own opcode-table
rows:

```
add        8  re    .     1101...100......  A+-DXWL...  ...
add       16  re    .     1101...101......  A+-DXWL...  ...
```

## Re-confirmed at narrower widths: still a genuine read-modify-write

Musashi's own C decode logic (`M68KMAKE_OP(add, 8, re, .)` /
`add, 16, re, .`) confirms both narrower forms use direct
`m68ki_read_8`/`write_8` (or `_16`) pairs at the effective address —
NOT a wider 32-bit read/write masked down. This re-verifies R0060's
own `<ea> = <ea> + Dn` finding holds unchanged at narrower widths,
checked fresh rather than assumed to transfer merely because the
mechanism is the same.

## CCR

R0013's own byte/word ADD formula (computed AT the narrower width) is
reused unchanged, with the Memory-read value now playing the `dst`
role — re-confirmed via a full four-quadrant boundary matrix per
size, mirroring R0060's own `.L`-size confirmation.

## Two fallible Memory operations per size, same address

Identical shape to R0060's own finding, including the same
"successful read implies successful write, shared bounds check"
documented behavior in this project's own flat Memory model.

## PC advancement

`pc += 2` (opcode word only), identical to every plain-indirect ADD
handler so far.

## No adjacency hazard

ADDA has no byte form at all (R0010's own finding); its word form
lives at opmode `011`, distinct from this Release's own `100`/`101`.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 57th consecutive
Release.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own plain Address Register Indirect matrix
is FULLY COMPLETE — all three sizes, both directions — the FIRST ADD
addressing-mode mechanism to reach that state, mirroring the same
completion shape MOVE's own plain-indirect matrix reached at R0028.

## What remains deferred

Every other addressing mode for ADD (postincrement, predecrement,
displacement, indexed, absolute short/long, PC-relative
displacement/indexed, immediate); SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR.
