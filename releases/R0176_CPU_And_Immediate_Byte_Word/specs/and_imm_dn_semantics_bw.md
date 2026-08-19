# Technical Specification — AND.B/W #imm,Dn Semantics
Release: R0176_CPU_And_Immediate_Byte_Word

## Objective
Derive Immediate's own byte/word second wave for the (only) read
direction, mirroring ADD's own R0086 establishment pattern at the
identical mechanism. Since Immediate addressing has no write
direction at all (confirmed R0175), completing this Release closes
AND's own ENTIRE addressing-mode surface — all ten mechanisms, at
every size they support.

## Encoding

```
AND.B #imm,Dn: 1100 DDD 000 111 100   <extension word>
AND.W #imm,Dn: 1100 DDD 001 111 100   <extension word>
```

## Same MASK shape as R0175, opmode field substitution

Same MASK shape as R0175 (`0xF1FF`) - only the opmode field
substitution changes (byte=`000`, word=`001`, vs. `.L`'s own `010`),
applying the same `0x40`-per-opmode-step arithmetic already confirmed
at three prior structurally different ea-modes for AND (Absolute
Short R0166, Absolute Long R0170, PC-relative Indexed R0174).
`AM_CPU_OPCODE_AND_B_IMM_DN_MATCH = 0xC03C`,
`AM_CPU_OPCODE_AND_W_IMM_DN_MATCH = 0xC07C` (both from R0175's own
`0xC0BC`, subtracting `0x80`/`0x40` respectively) - cross-checked
against ADD's own actual `AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C` /
`AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`, the identical
opmode-substitution step at the ADD mnemonic boundary.

## THE KEY FACT: reused from ADD's own R0086/MOVE's own R0058 finding

Re-verified fresh against ADD's own R0086 doc comment and Musashi's
own `m68ki_read_imm_8` (not assumed to carry over merely because both
are Immediate mechanisms): a byte-sized immediate is read as a FULL
16-bit extension word via `am_memory_read16`, then masked to its own
low 8 bits - NOT a direct `am_memory_read8` call, since Immediate
addressing has no effective address at all and real MC68000 hardware
always fetches extension words at full 16-bit width, never as a
standalone byte. This is a genuine departure from every OTHER
byte-sized AND handler in this project (R0146/R0150/R0154/R0158/
R0162/R0166/R0170/R0174), all of which call `am_memory_read8` directly
at a computed effective address.

The WORD form needs no such adjustment: `am_memory_read16` reads the
full 16-bit value directly, exactly as R0175's own `.L` form reads its
own 32-bit value directly.

## PC advancement

`pc += 4` for BOTH sizes (opcode word + one 16-bit immediate extension
word) - re-confirmed fresh, not assumed from R0175's own `.L`-size
`pc += 6` (two extension words), matching ADD's own R0086/MOVE's own
R0058 finding exactly.

## A7 aliasing

NOT APPLICABLE, same by-construction reason as R0175 - no register
operand of any role whatsoever, re-confirmed at these narrower sizes.

## One fallible Memory operation only, at each size

Re-confirmed fresh: the "effective address read failure" test category
still does not apply, since there is still no effective address at
either size.

## No adjacency hazard, and the project's FINAL non-collision proof for
AND's own addressing-mode surface

Against the byte/word-READ sibling set: source-mode-111/register-100
is distinct from every other mode-111 sub-form's own byte/word rows
(Absolute Short R0166, Absolute Long R0170, PC-relative Indexed
R0174), every mode-2-through-6 byte/word row, Dn,Dn (R0019), and
MULU.W's own opmode-011 shape - the last non-collision proof AND's own
addressing-mode surface will ever require.

## CCR

R0019's own AND.B/W formula reused unchanged (N/Z data-dependent, V/C
unconditionally cleared, X untouched).

## No new ADR

Reasoned fresh against Manifest Sec 7.5, despite the genuinely new
byte-read-width fact - the thirty-third consecutive Release in AND's
own fresh sub-streak (53rd overall since R0123's own ADR-0008).
Reading a 16-bit word and masking it (rather than reading an 8-bit
value directly) is instruction semantics specific to how real MC68000
hardware fetches extension words, not a new CPU-Memory interaction
shape (ADR-0005, still just `am_memory_read16`) or dispatch mechanism
(ADR-0007, still one more linearly-scanned row).

## MILESTONE THIS RELEASE ESTABLISHES

WITH THIS RELEASE, AND'S OWN ADDRESSING-MODE SURFACE IS 100% COMPLETE
- all ten mechanisms, every size each supports. The FOURTH of the CPU
Architecture milestone's own multi-mnemonic `<ea>` surfaces to close
entirely, after MOVE's own (R0025-R0058), ADD's own (R0059-R0086),
and SUB's own (R0087-R0122).

## What remains deferred

OR's own `<ea>` support (write-direction pre-confirmed read-modify-
write); EOR's own `<ea>` support (role-reversal quirk requiring fresh
Gate 0 research); every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support; JMP, JSR.
