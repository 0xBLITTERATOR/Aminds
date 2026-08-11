# Technical Specification — MOVE.B/W (d16,An),Dn Semantics
Release: R0039_CPU_Move_Displacement_Byte_Word

## Objective
Derive `MOVE.B (d16,An),Dn`'s and `MOVE.W (d16,An),Dn`'s encoding as
R0037's own byte/word second wave — Displacement addressing's own
read direction at narrow widths, mirroring R0025→R0027's own exact
pattern.

## Encoding

```
MOVE.B (d16,An),Dn: 0001 DDD 000 101 AAA
MOVE.W (d16,An),Dn: 0011 DDD 000 101 AAA
```
each followed by a second 16-bit displacement extension word, exactly
as R0037's own `.L` form.

Derived by substituting the byte (`0001`) and word (`0011`) size
markers into R0037's own already-verified `.L` formula (`0x2028`) —
the same algebra R0027/R0031/R0035 each used for their own
mechanism's byte/word read waves.

`AM_CPU_OPCODE_MOVE_B_DI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_DI_DN_MATCH = 0x1028`. Verified: `MOVE.B
(4,A0),D1 = 0x1228` (`& 0xF1F8 == 0x1028`).
`AM_CPU_OPCODE_MOVE_W_DI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_DI_DN_MATCH = 0x3028`. Verified: `MOVE.W
(4,A0),D1 = 0x3228` (`& 0xF1F8 == 0x3028`).

## Ground-truth note

Like R0037's own `.L` direction, neither byte nor word size has a
specifically-named Musashi row for this direction — both live inside
the general `move 8 d .`/`move 16 d .` catch-all rows (fetched
directly via `curl`, per the now-established discipline), whose own
legend (`A+-DXWLdxI`) confirms displacement (`d`) as a legal source
choice at both sizes. The WRITE direction genuinely IS explicitly
named at both sizes (`move 8 di d`/`move 16 di d`) — a future
Release's own territory, mirroring R0038's own `.L` write direction.

## No new mechanism: a three-way combination, confirmed explicitly

`handle_move_b_di_dn` and `handle_move_w_di_dn` combine three
already-proven pieces:

1. **R0037's own extension-word-read-then-sign-extend-then-add
   computation**, reused unchanged.
2. **R0027's own `am_memory_read8` / R0004's own `am_memory_read16`**,
   reused unchanged — no new Memory primitive needed.
3. **R0009's own two-sided partial-width write idiom** — the fetched
   byte/word value is written into only the destination Dn's own low
   bits, with stale upper bits preserved.

This is the first Release to jointly exercise all three, but none of
the three is itself new. Unlike R0027's own byte-size second wave
(which introduced `am_memory_read8` for the first time) or R0031's own
(which introduced the real A7 byte-size exception), this Release
introduces nothing new: Displacement addressing has no A7 exception at
any width (An is only ever read, confirmed R0037/R0038), and
`am_memory_read8` already exists since R0027. This was reasoned
through explicitly during Gate 0 rather than assumed either way —
the "first byte-sized Release in its own family" pattern does NOT
automatically imply new machinery; it depends on what that family's
mechanism actually still needs, and Displacement's own needs were
already fully met by R0037/R0038's own prior work.

## Two sequential fallible Memory reads, reapplied at narrow widths

The extension-word read (at `pc+2`) and the effective-address read
(`am_memory_read8`/`read16`) are each independently fallible, exactly
as R0037's own `.L` form already established. Each size gets its own
dedicated pair of failure tests.

## Sign-extension, reapplied at narrow widths

Both handlers sign-extend the 16-bit displacement to `int32_t` before
adding it to An's own value — the identical mechanism R0037 already
proved at `.L` size, now exercised at byte/word widths too. Tested
with explicit positive- and negative-displacement contrast at each
size.

## Non-collision with THREE prior sibling rows, at both sizes

Source-mode-`101` is distinct from mode-`010` (R0027's own already-real
`MOVE.B/W (An),Dn`), mode-`011` (R0031's own already-real
`MOVE.B/W (An)+,Dn`), mode-`100` (R0035's own already-real
`MOVE.B/W -(An),Dn`), and mode-`001` (still-excluded/MOVEA). Dedicated
regression tests at each size confirm all three already-real siblings
continue to decode correctly — the third and fourth three-sibling
non-collision proofs in this project (after R0037's and R0038's own
`.L`-size ones).

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027) and `MOVE.L (d16,An),Dn`
(R0037): N/Z reflect the fetched value at its own narrow width, V/C
unconditionally cleared, X unaffected.

## What remains deferred

`MOVE.B/W Dn,(d16,An)` (the write direction's own byte/word second
wave); Indexed addressing `(d8,An,Xn)`; absolute short/long;
PC-relative; immediate addressing; JMP, JSR; odd-address checking.
