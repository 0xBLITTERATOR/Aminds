# Technical Specification — ADD.L (xxx).L,Dn Semantics
Release: R0078_CPU_Add_Absolute_Long

## Objective
Derive `ADD.L (xxx).L,Dn`'s encoding as the SEVENTH ADD addressing-mode
mechanism — Absolute Long — mirroring MOVE's own R0049 establishment
pattern, deliberately scoped to `.L` size, read direction only. This
is the SECOND ADD mechanism living in MC68000 addressing mode 111
(after Absolute Short, R0075-R0077).

## Encoding

```
ADD.L (xxx).L,Dn: 1101 DDD 010 111 001
                   <32-bit absolute address, as two consecutive 16-bit extension words>
```

## Same MASK shape as Absolute Short, sub-mode bit flip only

`AM_CPU_OPCODE_ADD_L_AL_DN_MASK = 0xF1FF` (identical to R0075's own
mask). `AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9` (from R0075's own
`0xD0B8`, flipping bit 0 to select sub-mode `001` instead of `000`).
Verified via direct bit construction and cross-checked against MOVE's
own R0049 finding (`AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`, from
its own `AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH = 0x2038` by the identical
bit-0 flip — the same sub-mode-selector-increment pattern holds
identically across the MOVE-to-ADD mnemonic boundary) and the cached
Musashi opcode-table source (the general `add 32 er .` catch-all row,
allowed-ea legend `A+-DXWLdxI` — the `L` letter confirms absolute long
as a legal source class).

## Effective address: a single 32-bit read, reused unchanged from
MOVE's own R0049 formula

`am_memory_read32(memory, cpu->pc + 2u, &address)` reads all four
address bytes in ONE call. `am_memory_read32` already reads its own
four bytes most-significant-byte-first — exactly the real MC68000's
own big-endian instruction-stream convention for a 32-bit value
spanning two consecutive 16-bit extension words (high word at the
lower address). No separate word-order assembly step is needed, and
none is written.

## RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations for
the read direction, not three

An earlier Gate-0 speculation (recorded in `CPU_MILESTONE_STATE.md` at
R0077's own freeze, reasoning by analogy with write-direction
mechanisms' own three-operation shape) assumed Absolute Long's read
direction would need three fallible reads. Direct inspection of MOVE's
own `handle_move_l_al_dn` (R0049) corrected this before any R0078 code
was written: because the address is read with a SINGLE
`am_memory_read32` call, the read direction has only TWO fallible
operations (the address-word read, then the effective-address read) —
the SAME count as every prior ADD read-direction mechanism with an
extension word (R0069/R0072/R0075).

## NO SIGN-EXTENSION

Unlike every Absolute Short handler (R0075-R0077), the 32-bit value
read directly IS the address — there is nothing to sign-extend, since
the value is already full-width. Confirmed via a directed test using a
32-bit address with its own top bit set (`0x00000080`), which is used
directly rather than being misinterpreted as negative.

## CCR

Identical formula to R0059's own plain-indirect finding — re-confirmed
via a full four-quadrant boundary matrix.

## A7 aliasing: NOT APPLICABLE, same by-construction reason as
Absolute Short

No register operand at all — confirmed via dedicated tests showing
every A register, including A7 (usp/ssp), is completely untouched.

## PC advancement

`pc += 6` (opcode word + four bytes forming the 32-bit absolute
address) — a NEW advancement amount for ADD, never used before in this
project's own ADD family (every prior ADD addressing mode used only
`pc += 2` or `pc += 4`), but already established by MOVE's own R0049.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect/postincrement/predecrement/displacement/indexed/
absolute-short/Dn,Dn rows (different ea-mode, sub-mode, or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 77th consecutive
Release. ADR-0005 (CPU-Memory interaction) is unaffected — the same
`am_memory_read32` primitive, already existing. ADR-0007 (opcode
dispatch table) is unaffected — one more row, decoded exactly like
every other row; the handler's own two-sequential-fallible-operation
shape is instruction-level data flow, not a new dispatch mechanism.

## What remains deferred

`ADD.L Dn,(xxx).L` (the write-direction mirror, next Release); ADD's
own byte/word absolute-long waves; PC-relative displacement/indexed,
immediate (the remaining three mode-111 sub-forms); every other
addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support;
every other non-MOVE instruction family's own addressing-mode support;
JMP, JSR.
