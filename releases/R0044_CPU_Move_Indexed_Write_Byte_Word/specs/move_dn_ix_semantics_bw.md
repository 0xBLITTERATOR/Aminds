# Technical Specification — MOVE.B/W Dn,(d8,An,Xn) Semantics
Release: R0044_CPU_Move_Indexed_Write_Byte_Word

## Objective
Derive `MOVE.B Dn,(d8,An,Xn)`'s and `MOVE.W Dn,(d8,An,Xn)`'s encoding
as R0042's own byte/word "write wave" — Indexed addressing's own
write direction at narrow widths, mirroring R0026→R0028's own
pattern. Completing this Release closes the FULL read/write ×
byte/word/long matrix for Indexed addressing.

## Encoding

```
MOVE.B Dn,(d8,An,Xn): 0001 AAA 110 000 SSS
MOVE.W Dn,(d8,An,Xn): 0011 AAA 110 000 SSS
```
each followed by the same brief-format extension word R0041 already
established.

Derived by substituting the byte/word size markers into R0042's own
already-verified `.L` write formula (`0x2180`) — the same algebra
R0028/R0032/R0036/R0040 each used for their own mechanism's write-
direction byte/word waves.

`AM_CPU_OPCODE_MOVE_B_DN_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_DN_IX_MATCH = 0x1180`. Verified: `MOVE.B
D0,(4,A1,D2.L) = 0x1380` (`& 0xF1F8 == 0x1180`).
`AM_CPU_OPCODE_MOVE_W_DN_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_DN_IX_MATCH = 0x3180`. Verified: `MOVE.W
D0,(4,A1,D2.L) = 0x3380` (`& 0xF1F8 == 0x3180`).

## Ground-truth note

Like R0042's own `.L` direction, both sizes genuinely ARE explicitly
named by Musashi's own generator — `move 8 ix d`/`move 16 ix d`,
already fetched and confirmed during R0041's own AND R0043's own Gate
0 research, reused here and re-verified rather than re-derived from
scratch (per the "reuse findings, re-verify before trusting"
discipline established R0042/R0043).

## No new mechanism: confirmed a sixth time for byte/word write waves

`handle_move_b_dn_ix` and `handle_move_w_dn_ix` combine R0028's own
source-side narrowing write idiom with R0042's own extension-word-
decode-plus-three-term-sum computation, applied to the destination
address. No new Memory primitive (`am_memory_write8` exists since
R0028), no A7 exception at any width/role/direction for Indexed
addressing (confirmed R0041-R0043). This is the sixth "byte/word write
wave" Release in this project (after R0028/R0032/R0036/R0040), each
independently confirming "no new mechanism" for its own mechanism —
and the second time this specific finding has been confirmed for
Indexed addressing (R0042 for `.L`, this Release for `.B`/`.W`).

## Two sequential fallible Memory operations, the second a WRITE,
reapplied at narrow widths

Exactly as R0042's own `.L` form already established, now reapplied at
byte/word widths.

## Index-size and displacement sign-extension, reapplied on write-back
at narrow widths

Both dedicated directed-contrast pairs (data-register index W/L,
address-register index W/L) and the 8-bit displacement's own sign-
extension are each re-verified on the write side at byte and word
widths.

## Non-collision with FOUR prior sibling rows, at both sizes — the
write-direction byte/word sibling set

Destination-mode-`110` is distinct from mode-`010` (R0028's own
already-real `MOVE.B/W Dn,(An)`), mode-`011` (R0032's own already-real
`MOVE.B/W Dn,(An)+`), mode-`100` (R0036's own already-real
`MOVE.B/W Dn,-(An)`), and mode-`101` (R0040's own already-real
`MOVE.B/W Dn,(d16,An)`) — distinct from R0043's own read-direction
byte/word sibling set.

## CCR effects

Identical shape to `MOVE.B/W Dn,(An)` (R0028) and
`MOVE.L Dn,(d8,An,Xn)` (R0042): N/Z data-dependent from the moved
value at its own narrow width, V/C unconditionally cleared, X
unaffected.

## The full read/write × byte/word/long matrix for Indexed addressing
is now complete

|                | Indexed |
|----------------|---------|
| Read (`.L`)    | R0041   |
| Write (`.L`)   | R0042   |
| Read (`.B/.W`) | R0043   |
| Write (`.B/.W`)| R0044   |

Combined with the already-complete plain-indirect, postincrement,
predecrement, and Displacement matrices, this is the FIFTH addressing-
mode mechanism to reach full completion.

## What remains deferred

Absolute short/long addressing; PC-relative addressing (including
`(d8,PC,Xn)`, a natural reuse of Indexed addressing's own machinery);
immediate addressing; JMP, JSR; every non-MOVE instruction family's
own addressing-mode support; odd-address checking.
