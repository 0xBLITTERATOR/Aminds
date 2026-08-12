# Technical Specification — MOVE.B/W Dn,(xxx).W Semantics
Release: R0048_CPU_Move_Absolute_Short_Write_Byte_Word

## Objective
Derive `MOVE.B Dn,(xxx).W` / `MOVE.W Dn,(xxx).W`'s encoding as R0046's
own byte/word second wave for the write direction, mirroring
R0026->R0028/R0038->R0040/R0042->R0044's own analogous patterns.
Completing this closes the FULL read/write x byte/word/long matrix
for Absolute Short addressing — the SIXTH addressing-mode mechanism to
reach that state (after plain indirect, postincrement, predecrement,
displacement, indexed).

## Encoding

```
MOVE.B Dn,(xxx).W: 0001 000 111 000 SSS
MOVE.W Dn,(xxx).W: 0011 000 111 000 SSS
```
followed by a single 16-bit extension word holding the signed absolute
address (identical to R0045's/R0046's own extension word).

## Same MASK shape as R0046, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_DN_AW_MASK = AM_CPU_OPCODE_MOVE_W_DN_AW_MASK =
0xFFF8` - the exact same shape R0046 established (both destination
fields entirely fixed, since Absolute Short as a destination has no
register operand of any kind to vary; only the source register
wildcarded). Only the SIZE field (bits 13-12) changes.

`AM_CPU_OPCODE_MOVE_B_DN_AW_MATCH = 0x11C0`,
`AM_CPU_OPCODE_MOVE_W_DN_AW_MATCH = 0x31C0` (from R0046's own
`0x21C0`, changing only the top nibble: `0x2`->`0x1`/`0x3`).

## No `read_address_register`/`write_address_register` call at all,
on EITHER side, at EITHER size

The write-address computation is byte-for-byte identical to R0046's
own: sign-extend(16-bit extension word) to 32 bits, with no register
read of any kind.

## Re-confirmed, not assumed: no new mechanism

Per the standing "reason the facts, don't assume from a same-shaped
precedent" discipline (R0039, reapplied R0043, R0047): checked the
actual facts for this specific direction/width combination rather
than pattern-matching R0040's/R0044's own conclusions (each reached
for a DIFFERENT mechanism):

- `am_memory_write8` already exists (R0028) - no new Memory primitive
  needed.
- Absolute Short has NO A7 exception at any width, on EITHER
  direction, because it has no register operand at all (confirmed
  R0045-R0047).

Neither prior precedent's own underlying NEED is present, so this
Release introduces NOTHING new: a three-way combination of R0046's own
sign-extend-as-write-address computation, already-existing
`am_memory_write8`/`write16`, and the narrow-value-extraction half of
R0009's own two-sided partial-width idiom.

## PC advancement

`pc += 4`, identical to R0045-R0047.

## A7 aliasing: not applicable, by construction

Same reasoning as R0045-R0047.

## Two sequential fallible Memory operations, second now a WRITE

Reapplies R0038's/R0046's own established shape.

## Non-collision with FIVE prior byte/word-write sibling rows - a
DIFFERENT sibling set than every prior Absolute Short release's own

Destination-mode-111/register-000 is distinct from mode-010 (R0028),
mode-011 (R0032), mode-100 (R0036), mode-101 (R0040), and mode-110
(R0044) - the byte/word-WRITE sibling set, distinct from R0045's own
`.L`-read set, R0046's own `.L`-write set, and R0047's own byte/word-
READ set.

## CCR effects

Identical shape to `MOVE.B/W Dn,(An)` (R0028): N/Z data-dependent from
the moved (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 - the 43rd consecutive
Release.

## What remains open for MOVE's own addressing-mode coverage

With this Release, Absolute Short addressing is FULLY COMPLETE (all
three sizes, both directions) - the sixth mechanism to reach that
state. What remains: Absolute Long; PC-relative displacement and
indexed forms; immediate addressing; JMP, JSR.
