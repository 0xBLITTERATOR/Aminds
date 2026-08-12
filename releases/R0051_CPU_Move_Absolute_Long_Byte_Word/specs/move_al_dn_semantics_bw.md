# Technical Specification — MOVE.B/W (xxx).L,Dn Semantics
Release: R0051_CPU_Move_Absolute_Long_Byte_Word

## Objective
Derive `MOVE.B (xxx).L,Dn` / `MOVE.W (xxx).L,Dn`'s encoding as R0049's
own byte/word second wave for the read direction, mirroring
R0025->R0027/R0045->R0047's own analogous patterns.

## Encoding

```
MOVE.B (xxx).L,Dn: 0001 DDD 000 111 001
MOVE.W (xxx).L,Dn: 0011 DDD 000 111 001
```
followed by TWO 16-bit extension words holding the full 32-bit
absolute address (identical to R0049's own extension words).

## Same MASK shape as R0049, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_AL_DN_MASK = AM_CPU_OPCODE_MOVE_W_AL_DN_MASK =
0xF1FF` — the exact same shape R0049 established. Only the SIZE field
(bits 13-12) changes: `10` (long) becomes `01` (byte) or `11` (word),
the standard top-nibble size-marker substitution kind already used by
every prior byte/word second wave.

`AM_CPU_OPCODE_MOVE_B_AL_DN_MATCH = 0x1039`,
`AM_CPU_OPCODE_MOVE_W_AL_DN_MATCH = 0x3039` (from R0049's own
`0x2039`).

Cross-checked against Musashi's own general "move 8/16 d ." catch-all
rows (legend confirms absolute-long `L` as a legal source letter at
both sizes), and the explicitly-named write-direction rows
`move 8 al d` (`0x13C0`) / `move 16 al d` (`0x33C0`), fetched as a
byproduct for a future write-direction byte/word Release (R0052).

## Re-confirmed, not assumed: no new mechanism

Per the standing "reason the facts, don't assume from a same-shaped
precedent" discipline (R0039, reapplied R0043/R0047): checked the
actual facts for Absolute Long specifically rather than pattern-
matching R0047's own conclusion (reached for Absolute SHORT, a
different mechanism):

- `am_memory_read8`/`read16` already exist (R0027) — no new Memory
  primitive needed.
- Absolute Long has NO A7 exception at any width, on EITHER
  direction, because it has no register operand at all (confirmed
  R0049/R0050).

Neither prior precedent's own underlying NEED is present, so this
Release introduces NOTHING new: a three-way combination of R0049's
own single-32-bit-address-read computation, already-existing
`am_memory_read8`/`read16`, and R0009's own two-sided partial-width
write idiom.

## PC advancement

`pc += 6`, identical to R0049/R0050 — the 32-bit ADDRESS is always
read in full regardless of the FETCHED VALUE's own width.

## A7 aliasing: not applicable, by construction

Same reasoning as R0049/R0050.

## Two sequential fallible Memory reads

Reapplies R0049's own two-step-fallible-read discipline unchanged.

## Non-collision with SEVEN prior sibling rows — the project's first
seven-sibling proof

Source-mode-111/register-001 is distinct from mode-010 (R0027),
mode-011 (R0031), mode-100 (R0035), mode-101 (R0039), mode-110
(R0043), AND mode-111/register-000 at BOTH byte and word size (R0047,
Absolute Short's own byte/word read rows — now real implemented
siblings) — one more sibling than R0049's own six-sibling proof, since
this Release must also avoid colliding with Absolute Short's own
byte/word rows in addition to the original five.

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027): N/Z data-dependent from
the fetched (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 46th consecutive
Release.

## What remains deferred

`MOVE.B/W Dn,(xxx).L` (the write-direction byte/word wave); PC-
relative displacement and indexed forms; immediate addressing; JMP,
JSR.
