# Technical Specification — MOVE.B/W Dn,(d16,An) Semantics
Release: R0040_CPU_Move_Displacement_Write_Byte_Word

## Objective
Derive `MOVE.B Dn,(d16,An)`'s and `MOVE.W Dn,(d16,An)`'s encoding as
R0038's own byte/word second wave — Displacement addressing's own
write direction at narrow widths, mirroring R0026→R0028's own exact
pattern. Completing this Release closes the FULL read/write ×
byte/word/long matrix for Displacement addressing.

## Encoding

```
MOVE.B Dn,(d16,An): 0001 AAA 101 000 SSS
MOVE.W Dn,(d16,An): 0011 AAA 101 000 SSS
```
each followed by a second 16-bit displacement extension word.

Derived by substituting the byte/word size markers into R0038's own
already-verified `.L` write formula (`0x2140`) — the same algebra
R0028/R0032/R0036 each used for their own mechanism's write-direction
byte/word waves.

`AM_CPU_OPCODE_MOVE_B_DN_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_DN_DI_MATCH = 0x1140`. Verified: `MOVE.B
D0,(4,A1) = 0x1340` (`& 0xF1F8 == 0x1140`).
`AM_CPU_OPCODE_MOVE_W_DN_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_DN_DI_MATCH = 0x3140`. Verified: `MOVE.W
D0,(4,A1) = 0x3340` (`& 0xF1F8 == 0x3140`).

## Ground-truth note

Like R0038's own `.L` direction, both sizes genuinely ARE explicitly
named by Musashi's own generator — `move 8 di d` and `move 16 di d`
(both already fetched and confirmed during R0039's own Gate 0
research; reused here rather than re-fetched, per the state file's own
explicit note) decode, with wildcards zeroed, to exactly `0x1140` and
`0x3140`.

## No new mechanism: a three-way combination, confirmed explicitly

`handle_move_b_dn_di` and `handle_move_w_dn_di` combine three already-
proven pieces:

1. **R0038's own extension-word-read-then-sign-extend-then-add
   computation**, applied to the destination address, reused
   unchanged.
2. **`am_memory_write8` (R0028) / `am_memory_write16` (R0004)**,
   reused unchanged — no new Memory primitive needed.
3. **R0028's own source-side narrowing idiom** — the source Dn's own
   low byte/word is written; the full register is otherwise untouched
   (there being no destination register to preserve upper bits of,
   since the destination is Memory).

The same "does this byte-sized wave need new machinery" question R0039
already answered NO for the read direction applies identically here,
reasoned through explicitly rather than assumed from R0039's own
recent finding alone: no A7 exception exists for Displacement
addressing at any width or direction (confirmed R0037/R0038/R0039),
and `am_memory_write8` already exists since R0028.

## Two sequential fallible Memory operations, the second a WRITE,
reapplied at narrow widths

The extension-word read (at `pc+2`) and the effective-address WRITE
are each independently fallible, exactly as R0038's own `.L` form
already established. Each size gets its own dedicated pair of failure
tests, confirming `cpu` AND `memory` are both left completely
unmodified on either failure.

## Sign-extension, reapplied at narrow widths on the write side

Both handlers sign-extend the 16-bit displacement to `int32_t` before
adding it to An's own value — the identical mechanism R0037/R0038
already proved, now exercised at byte/word widths on write-back too.

## Non-collision with THREE prior sibling rows, at both sizes

Destination-mode-`101` is distinct from mode-`010` (R0028's own
already-real `MOVE.B/W Dn,(An)`), mode-`011` (R0032's own already-real
`MOVE.B/W Dn,(An)+`), mode-`100` (R0036's own already-real
`MOVE.B/W Dn,-(An)`), and mode-`001` (MOVEA/reserved, already
excluded). Dedicated regression tests at each size confirm all three
already-real siblings continue to decode correctly — the fifth and
sixth three-sibling non-collision proofs in this project.

## CCR effects

Identical shape to `MOVE.B/W Dn,(An)` (R0028) and `MOVE.L Dn,(d16,An)`
(R0038): N/Z data-dependent from the moved value at its own narrow
width, V/C unconditionally cleared, X unaffected.

## The full read/write × byte/word/long matrix for Displacement
addressing is now complete

|                | Displacement |
|----------------|--------------|
| Read (`.L`)    | R0037        |
| Write (`.L`)   | R0038        |
| Read (`.B/.W`) | R0039        |
| Write (`.B/.W`)| R0040        |

Combined with the already-complete plain-indirect (R0025-R0028),
postincrement (R0029-R0032), and predecrement (R0033-R0036) matrices,
this is the FOURTH addressing-mode mechanism to reach full completion.

## What remains deferred

Indexed addressing `(d8,An,Xn)`; absolute short/long; PC-relative;
immediate addressing; JMP, JSR; every non-MOVE instruction family's
own addressing-mode support; odd-address checking.
