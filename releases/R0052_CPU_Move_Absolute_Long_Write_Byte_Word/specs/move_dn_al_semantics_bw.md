# Technical Specification — MOVE.B/W Dn,(xxx).L Semantics
Release: R0052_CPU_Move_Absolute_Long_Write_Byte_Word

## Objective
Derive `MOVE.B Dn,(xxx).L` / `MOVE.W Dn,(xxx).L`'s encoding as R0050's
own byte/word second wave for the write direction, mirroring
R0026->R0028/R0046->R0048's own analogous patterns. Completing this
closes the FULL read/write x byte/word/long matrix for Absolute Long
addressing — the SEVENTH addressing-mode mechanism to reach that state
(after plain indirect, postincrement, predecrement, displacement,
indexed, absolute short).

## Encoding

```
MOVE.B Dn,(xxx).L: 0001 001 111 000 SSS
MOVE.W Dn,(xxx).L: 0011 001 111 000 SSS
```
followed by TWO 16-bit extension words holding the full 32-bit
absolute address (identical to R0049's/R0050's own extension words).

## Same MASK shape as R0050, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_DN_AL_MASK = AM_CPU_OPCODE_MOVE_W_DN_AL_MASK =
0xFFF8` — the exact same shape R0050 established (both destination
fields entirely fixed, only the source register wildcarded). Only the
SIZE field (bits 13-12) changes.

`AM_CPU_OPCODE_MOVE_B_DN_AL_MATCH = 0x13C0`,
`AM_CPU_OPCODE_MOVE_W_DN_AL_MATCH = 0x33C0` (from R0050's own
`0x23C0`). Both values were ALREADY independently decoded as a
byproduct of R0051's own Gate 0 research (Musashi's own explicitly-
named `move 8 al d` / `move 16 al d` rows) — reused here per the
"reuse findings, but re-verify before trusting" discipline.

## No `read_address_register`/`write_address_register` call at all,
on EITHER side, at EITHER size

The write-address computation is byte-for-byte identical to R0050's
own: a single `am_memory_read32` call, reused unchanged.

## Re-confirmed, not assumed: no new mechanism

Per the standing "reason the facts, don't assume from a same-shaped
precedent" discipline: checked the actual facts for this specific
direction/width combination rather than pattern-matching R0048's own
conclusion (reached for Absolute SHORT, a DIFFERENT mechanism):

- `am_memory_write8`/`write16` already exist (R0028) - no new Memory
  primitive needed.
- Absolute Long has NO A7 exception at any width, on EITHER
  direction, because it has no register operand at all (confirmed
  R0049-R0051).

Neither prior precedent's own underlying NEED is present, so this
Release introduces NOTHING new: a three-way combination of R0050's own
single-32-bit-read write-address computation, already-existing
`am_memory_write8`/`write16`, and the narrow-value-extraction half of
R0009's own two-sided partial-width idiom.

## PC advancement

`pc += 6`, identical to R0049-R0051.

## A7 aliasing: not applicable, by construction

Same reasoning as R0049-R0051.

## Two sequential fallible Memory operations, second now a WRITE

Reapplies R0038's/R0050's own established shape.

## Non-collision with SEVEN prior byte/word-write sibling rows

Destination-mode-111/register-001 is distinct from mode-010 (R0028),
mode-011 (R0032), mode-100 (R0036), mode-101 (R0040), mode-110
(R0044), AND mode-111/register-000 at BOTH byte and word size (R0048,
Absolute Short's own byte/word write rows) — the project's first
seven-sibling non-collision proof on the WRITE side.

## CCR effects

Identical shape to `MOVE.B/W Dn,(An)` (R0028): N/Z data-dependent from
the moved (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 47th consecutive
Release.

## What remains open for MOVE's own addressing-mode coverage

With this Release, Absolute Long addressing is FULLY COMPLETE (all
three sizes, both directions) — the seventh mechanism to reach that
state. What remains: PC-relative displacement and indexed forms;
immediate addressing; JMP, JSR.
