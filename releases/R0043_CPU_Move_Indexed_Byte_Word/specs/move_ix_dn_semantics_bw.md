# Technical Specification — MOVE.B/W (d8,An,Xn),Dn Semantics
Release: R0043_CPU_Move_Indexed_Byte_Word

## Objective
Derive `MOVE.B (d8,An,Xn),Dn`'s and `MOVE.W (d8,An,Xn),Dn`'s encoding
as R0041's own byte/word "read wave" — Indexed addressing's own read
direction at narrow widths, mirroring R0025→R0027's own pattern (and
R0037→R0039's own analogous pattern for Displacement addressing).

## Encoding

```
MOVE.B (d8,An,Xn),Dn: 0001 DDD 000 110 AAA
MOVE.W (d8,An,Xn),Dn: 0011 DDD 000 110 AAA
```
each followed by the same brief-format extension word R0041 already
established.

Derived by substituting the byte/word size markers into R0041's own
already-verified `.L` formula (`0x2030`) — the same simple top-nibble
substitution R0027/R0031/R0035/R0039 each already used for their own
mechanism's byte/word waves. This is explicitly a DIFFERENT, simpler
kind of substitution than R0038's own dest/source-mode-field step
arithmetic — the two are kept deliberately distinct in this project's
own Precedent Library.

`AM_CPU_OPCODE_MOVE_B_IX_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_IX_DN_MATCH = 0x1030`. Verified: `MOVE.B
(4,A0,D1.L),D2 = 0x1430` (`& 0xF1F8 == 0x1030`).
`AM_CPU_OPCODE_MOVE_W_IX_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_IX_DN_MATCH = 0x3030`. Verified: `MOVE.W
(4,A0,D1.L),D2 = 0x3430` (`& 0xF1F8 == 0x3030`).

## Ground-truth note

Like R0041's own `.L` direction, neither byte nor word size has a
specifically-named Musashi row for this direction — both live inside
the general `move 8 d .`/`move 16 d .` catch-all rows, legend
`A+-DXWLdxI` confirming Indexed addressing (`x`) as a legal source
choice at both sizes. The WRITE direction genuinely IS explicitly
named at both sizes (`move 8 ix d`/`move 16 ix d`, decoding to
`0x1180`/`0x3180`) — a future Release's own territory, mirroring
R0042's own `.L` write direction.

## No new mechanism: a four-way combination, confirmed explicitly

`handle_move_b_ix_dn` and `handle_move_w_ix_dn` combine four already-
proven pieces:

1. **R0041's own extension-word-decode-plus-three-term-sum
   computation**, reused unchanged.
2. **R0027's own `am_memory_read8` / R0004's own `am_memory_read16`**,
   reused unchanged — no new Memory primitive.
3. **R0009's own two-sided partial-width write idiom** — the fetched
   byte/word value is written into only the destination Dn's own low
   bits.
4. **A7 aliasing at both the base and index register roles**
   (`read_address_register`, reused unchanged for both), already
   proven at `.L` size (R0041/R0042) and confirmed here to generalize
   to narrower widths without change.

This "no new mechanism" finding was explicitly re-verified against
Indexed addressing's own facts during Gate 0, NOT assumed from R0039's
own same-shaped conclusion for Displacement addressing (a DIFFERENT
mechanism): `am_memory_read8` already exists (R0027), and no A7
exception applies to Indexed addressing at any width or register role
(confirmed R0041/R0042) — the same underlying facts that made R0039's
own finding true for Displacement also hold here, but this was
checked, not inferred by analogy alone.

## Two sequential fallible Memory reads, reapplied at narrow widths

Exactly as R0041's own `.L` form already established.

## Index-size and displacement sign-extension, reapplied at narrow
widths

Both dedicated directed-contrast pairs (data-register index W/L,
address-register index W/L) and the 8-bit displacement's own sign-
extension are each re-verified at byte and word widths, confirming
R0041's own mechanism generalizes cleanly with zero modification.

## Non-collision with FOUR prior sibling rows, at both sizes — a
DIFFERENT sibling set than R0041's own

Source-mode-`110` is distinct from mode-`010` (R0027's own already-
real `MOVE.B/W (An),Dn`), mode-`011` (R0031's own already-real
`MOVE.B/W (An)+,Dn`), mode-`100` (R0035's own already-real
`MOVE.B/W -(An),Dn`), and mode-`101` (R0039's own already-real
`MOVE.B/W (d16,An),Dn`) — the byte/word-size sibling set, distinct
from R0041's/R0042's own `.L`-size sibling set (R0025/R0029/R0033/
R0037/R0038).

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027) and
`MOVE.L (d8,An,Xn),Dn` (R0041): N/Z reflect the fetched value at its
own narrow width, V/C unconditionally cleared, X unaffected.

## What remains deferred

`MOVE.B/W Dn,(d8,An,Xn)` (the write direction's own byte/word wave,
with encodings `0x1180`/`0x3180` already independently derived);
absolute short/long addressing; PC-relative addressing; immediate
addressing; JMP, JSR; odd-address checking.
