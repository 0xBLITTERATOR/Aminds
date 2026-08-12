# Technical Specification — MOVE.L (xxx).L,Dn Semantics
Release: R0049_CPU_Move_Absolute_Long

## Objective
Derive `MOVE.L (xxx).L,Dn`'s encoding as the project's SEVENTH
addressing-mode mechanism — Absolute Long, MC68000 mode 111 with
register-field sub-selector 001 — establishing the mechanism first at
`.L` size, read direction, mirroring every prior mechanism's own
"establish first" pattern.

## Encoding

```
MOVE.L (xxx).L,Dn: 0010 DDD 000 111 001
```
followed by TWO 16-bit extension words holding the full 32-bit
absolute address.

## Same MASK shape as R0045, only the low 3 bits differ

`AM_CPU_OPCODE_MOVE_L_AL_DN_MASK = 0xF1FF` (identical to R0045's own
shape — destination register still wildcarded, source's own full 6-bit
field fixed). `AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039` (R0045's own
`0x2038` with the low 3 bits changed from `000` to `001`, the Absolute
Long sub-mode selector).

Verified TWO independent ways:

1. **Direct bit construction**: size=10 (long), dest reg=wildcard,
   dest mode=000 (Dn direct), source mode=111 (extended), source
   sub-mode=001 (absolute long) — `0010 0000 0011 1001 = 0x2039`.
2. **Decoding Musashi's own raw opcode-table row** `move 32 al d`
   (`0010001111000...`, fetched directly). Per R0027's own column-
   order finding, this row names the WRITE direction (dest=al=
   absolute-long, source=d=Dn direct) — decoding it (source register
   wildcarded, zeroed) gives `0x23C0`, whose own field positions (dest
   sub-mode field=001 fixed, dest mode=111 fixed, source mode=000
   fixed) directly confirm this Release's own read-direction field-
   position derivation. The general read-direction catch-all row
   (`move 32 d .`, legend `A+-DXWLdxI`) confirms Absolute Long ('L')
   as a legal source class, the same unnamed-read-direction situation
   R0037/R0041/R0045 each already found for their own mechanism.

## A genuinely new fact discovered at Gate 0: one 32-bit read, not two
16-bit reads

`am_memory_read32` already reads its own four bytes most-significant-
byte-first (see `am_memory.c`), which is EXACTLY the real MC68000's
own big-endian instruction-stream convention for a 32-bit value
spanning two consecutive extension words (high word at the lower
address). Because Memory is byte-addressable and the two extension
words are stored contiguously, a SINGLE `am_memory_read32` call at
`pc+2` already reconstructs the correct address — no separate word-
order assembly step is needed. This means Absolute Long's own handler
has only TWO fallible Memory operations (the address-word read, then
the effective-address read), not three — correcting an initial
speculation in this Release's own Gate 0 planning notes (recorded in
`CPU_MILESTONE_STATE.md` before this Release began) that assumed two
separate 16-bit reads would be required.

## No sign-extension

Unlike every Absolute Short handler (R0045-R0048), the 32-bit value
read directly IS the address — there is nothing to sign-extend, since
the value is already full-width.

## PC advancement — a new amount

`pc += 6` (opcode word + four bytes forming the 32-bit absolute
address) — the first addressing-mode instruction in this project to
advance `pc` by 6. Every prior addressing mode advanced by only 2 or
4.

## A7 aliasing: not applicable, by construction

Same reasoning as Absolute Short (R0045-R0048) — no register operand
contributes to the address at all.

## Two sequential fallible Memory reads

The address-word read (at `pc+2`, four bytes) and the effective-
address read are each independently fallible, reapplying R0037's own
two-step-fallible-read discipline unchanged.

## Non-collision with SIX prior sibling rows — the project's first
six-sibling proof

Source-mode-111/register-001 is distinct from mode-010 (R0025),
mode-011 (R0029), mode-100 (R0033), mode-101 (R0037), mode-110
(R0041), AND mode-111/register-000 (R0045, Absolute Short — now a real
implemented sibling, not merely a theoretical future one).

## CCR effects

Identical shape to `MOVE.L (An),Dn` (R0025): N/Z data-dependent from
the fetched value, V/C unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read32` primitive, already existing. ADR-0007 is
unaffected — one more row, decoded exactly like every other row; the
handler's own two-sequential-fallible-operation shape is instruction-
level data flow, not a new dispatch mechanism (the same argument
R0037/R0041 already established for their own multi-step handlers).

## What remains deferred

`MOVE.L Dn,(xxx).L` (write direction); `MOVE.B/W (xxx).L,Dn`/
`Dn,(xxx).L` (byte/word waves); PC-relative displacement and indexed
forms; immediate addressing; JMP, JSR.
