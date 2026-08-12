# Technical Specification — MOVE.B/W (xxx).W,Dn Semantics
Release: R0047_CPU_Move_Absolute_Short_Byte_Word

## Objective
Derive `MOVE.B (xxx).W,Dn` / `MOVE.W (xxx).W,Dn`'s encoding as R0045's
own byte/word second wave for the read direction, mirroring
R0025->R0027/R0037->R0039/R0041->R0043's own analogous patterns.

## Encoding

```
MOVE.B (xxx).W,Dn: 0001 DDD 000 111 000
MOVE.W (xxx).W,Dn: 0011 DDD 000 111 000
```
followed by a single 16-bit extension word holding the signed absolute
address (identical to R0045's own extension word).

## Same MASK shape as R0045, only the size field substituted

`AM_CPU_OPCODE_MOVE_B_AW_DN_MASK = AM_CPU_OPCODE_MOVE_W_AW_DN_MASK =
0xF1FF` - the exact same shape R0045 established (only the destination
register wildcarded, the source's own sub-mode field fixed at 000).
Only the SIZE field (bits 13-12) changes: `10` (long) becomes `01`
(byte) or `11` (word), the standard top-nibble size-marker
substitution kind already used by every prior byte/word second wave
(R0027, R0031, R0035, R0039, R0043).

`AM_CPU_OPCODE_MOVE_B_AW_DN_MATCH = 0x1038`,
`AM_CPU_OPCODE_MOVE_W_AW_DN_MATCH = 0x3038` (from R0045's own
`0x2038`, changing only the top nibble: `0x2`->`0x1`/`0x3`).

Cross-checked against Musashi's own general "move 8/16 d ." catch-all
rows - the same unnamed-read-direction situation R0037/R0045 both
already found for their own `.L` reads (the legend confirms
absolute-short as a legal source letter at both sizes).

## Re-confirmed, not assumed: no new mechanism

Per R0039's own standing discipline (re-applied fresh at R0043 for a
different mechanism), this Release re-checks the actual facts for
Absolute Short specifically rather than pattern-matching prior
byte-sized-second-wave conclusions:

- `am_memory_read8` already exists (R0027) - no new Memory primitive
  needed.
- Absolute Short has NO A7 exception at any width, on EITHER
  direction, because it has no register operand at all (confirmed
  R0045/R0046) - unlike Postincrement's/Predecrement's own real A7
  byte-size exception (R0031/R0035), there is no register write-back
  of any kind here to have an exception in the first place.

Neither prior precedent's own underlying NEED is present, so this
Release introduces NOTHING new: a three-way combination of R0045's own
sign-extend-as-address computation, already-existing
`am_memory_read8`/`read16`, and R0009's own two-sided partial-width
write idiom, jointly exercised for the first time on this mechanism
but none individually new.

## PC advancement

`pc += 4`, identical to R0045 (one extension word, regardless of the
fetched value's own width).

## A7 aliasing: not applicable, by construction

Same reasoning as R0045/R0046 - no register operand contributes to the
address at all.

## Two sequential fallible Memory reads

Reapplies R0037's/R0045's own two-step-fallible-read discipline
unchanged.

## Non-collision with FIVE prior byte/word-read sibling rows - a
DIFFERENT sibling set than R0045's own

Source-mode-111/register-000 is distinct from mode-010 (R0027),
mode-011 (R0031), mode-100 (R0035), mode-101 (R0039), and mode-110
(R0043) - the byte/word-READ sibling set, explicitly distinguished
from R0045's own `.L`-read sibling set (R0025/R0029/R0033/R0037/R0041),
per the standing "sibling sets are per-size, not universal" discipline
(R0043's own lesson).

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027): N/Z data-dependent from
the fetched (narrow, then sign-extended for N) value, V/C
unconditionally cleared, X unaffected.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 - the 42nd consecutive
Release.

## What remains deferred

`MOVE.B/W Dn,(xxx).W` (the write-direction byte/word wave); Absolute
Long; PC-relative displacement and indexed forms; immediate
addressing; JMP, JSR.
