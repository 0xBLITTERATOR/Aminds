# Technical Specification — EOR.B/W Dn,(xxx).L Semantics
Release: R0224_CPU_Eor_Absolute_Long_Byte_Word

## Objective
Derive `EOR.B Dn,(xxx).L`'s and `EOR.W Dn,(xxx).L`'s encoding as the
byte/word wave completing EOR's own SEVENTH and FINAL addressing-mode
mechanism — Absolute Long — opened at R0223's own `.L` form. This
closes EOR's own entire addressing-mode surface.

## Encoding

```
EOR.B Dn,(xxx).L: 1011 DDD 100 111 001 + 32-bit absolute address extension
EOR.W Dn,(xxx).L: 1011 DDD 101 111 001 + 32-bit absolute address extension
```

`AM_CPU_OPCODE_EOR_B_DN_AL_MATCH = 0xB139`,
`AM_CPU_OPCODE_EOR_W_DN_AL_MATCH = 0xB179`, both derived from R0222's
own `EOR_B_DN_AW_MATCH = 0xB138`/`EOR_W_DN_AW_MATCH = 0xB178` via the
same `+1` sub-mode step R0223 used at `.L` (`0xB1B8` → `0xB1B9`) —
re-derived fresh from EOR's own actual base values, cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_B_DN_AL_MATCH = 0xC139`/
`AM_CPU_OPCODE_AND_W_DN_AL_MATCH = 0xC179` (R0171) for the arithmetic
step shape. `AM_CPU_OPCODE_EOR_B_DN_AL_MASK`/
`AM_CPU_OPCODE_EOR_W_DN_AL_MASK` are both `0xF1FF`, the same shape
R0221-R0223 established.

## Two proven idioms combined, not a new one

This Release introduces no new structural shape. It combines:

1. R0223's own single-32-bit-read no-sign-extension address
   computation.
2. AND's/OR's own narrow-width write-direction idiom.

## Execution

```
address = Memory32[pc + 2]                              (fallible operation #1, no sign-extension)
dst = Memory8[address] / Memory16[address]                (fallible operation #2)
src = Dn & 0xFF / Dn & 0xFFFF
result = dst ^ src
Memory8[address] = result / Memory16[address] = result    (fallible operation #3, SAME address)
N/Z set from the narrow result; V/C unconditionally cleared; X NEVER touched
pc += 6
```

No address register is read, written, or touched in any way at either
size — this instruction has no register operand for its own effective
address at all, at any Absolute mechanism or size.

## No A7 exception, no sign-extension, at either size

Both findings from R0223's own `.L` size persist unchanged at byte/
word width, re-confirmed rather than assumed to transfer
automatically.

## No adjacency hazard: EOR's own established hazards, re-checked at
each new size, including genuine sibling-mechanism checks

CMPA.L lives at opmode `111`, a different opmode value entirely (one
check, reused across both new sizes). CMPM.B/CMPM.W require ea-mode =
`001` (An direct, CMPM's own fixed marker), structurally excluded by
this Release's own fixed ea-mode `111`/sub-mode `001`. EOR.L
Dn,(xxx).L (R0223, opmode `110`) and EOR.L Dn,(xxx).W (R0221, sub-mode
`000`) are genuine sibling-mechanism adjacency checks — both correctly
kept from AND's own template, unlike the structurally-impossible
CMPA/CMPM collisions. EOR.L Dn,Dn (R0017, mode `000`) is also distinct.
All regression constants already existed in `test_cpu_eor.c` from
prior work and are reused directly.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— two more rows, decoded exactly like every other row; combining two
already-proven idioms is a data-flow-level reuse, not a new subsystem
relationship.

## This closes EOR's own entire addressing-mode surface

All SEVEN mechanisms (Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long)
are now complete at every size EOR supports. This is the SIXTH of the
CPU Architecture milestone's own multi-mnemonic `<ea>` surfaces to
close entirely, after MOVE, ADD, SUB, AND, and OR. EOR's own `<ea>`
phase ran R0211-R0224 (14 Releases total), closing at SEVEN mechanisms
rather than the TEN every other data-manipulation mnemonic needed —
confirmed via genuine Gate 0 Musashi source-code research at R0211's
own opening, and correctly predicted to hold throughout the entire
phase.

## What remains deferred

The milestone's own true full scope beyond CMP/AND/OR/EOR remains
entirely unscoped: shifts/rotates, bit manipulation, MULU/MULS/DIVU/
DIVS, LEA/PEA, LINK/UNLK, MOVEM/MOVEP, ADDQ/SUBQ, the immediate-to-
`<ea>` forms (ANDI/ORI/EORI/CMPI), TRAP/TRAPV/CHK, RTE, and exception
handling beyond RESET.
