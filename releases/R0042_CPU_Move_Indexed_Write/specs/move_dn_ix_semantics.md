# Technical Specification — MOVE.L Dn,(d8,An,Xn) Semantics
Release: R0042_CPU_Move_Indexed_Write

## Objective
Derive `MOVE.L Dn,(d8,An,Xn)`'s encoding as the reverse direction of
R0041's own `MOVE.L (d8,An,Xn),Dn` — mirroring R0025→R0026's own
"read direction first, write direction second" pattern, now applied
to Indexed addressing.

## Encoding

```
MOVE.L Dn,(d8,An,Xn): 0010 AAA 110 000 SSS
```
followed by the same brief-format extension word R0041 already
established (index register type/number, W/L size, 8-bit
displacement).

Derived TWO ways:

1. **Algebraic substitution on the DESTINATION mode field**: R0038's
   own already-verified `MOVE.L Dn,(d16,An)` (destination mode 101,
   `MATCH=0x2140`) plus one destination-mode step (`0x40`, R0038's own
   corrected step size): `0x2140 + (0b110-0b101)*0x40 = 0x2180`.
2. **Direct decoding of Musashi's own raw opcode-table row**
   `move 32 ix d` (`0010...110000...`) — genuinely explicitly named
   for this direction. This cross-check was ALREADY performed during
   R0041's own Gate 0 research (recorded in
   `releases/R0041_CPU_Move_Indexed/specs/move_ix_dn_semantics.md`)
   and is reused here, independently re-verified rather than
   re-derived from scratch.

`AM_CPU_OPCODE_MOVE_L_DN_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_DN_IX_MATCH = 0x2180`. Verified: `MOVE.L
D0,(4,A1,D2.L) = 0x2380` (`& 0xF1F8 == 0x2180`).

## No new mechanism: a pure combination, confirmed explicitly

`handle_move_l_dn_ix` combines two already-proven pieces:

1. **R0026's own handler-initiated write-path discipline**
   (`handle_move_l_dn_ai`): value and address computed into locals,
   the write attempted via `am_memory_write32`, `cpu` touched only on
   success.
2. **R0041's own brief-extension-word-decode-plus-three-term-sum
   computation** (`handle_move_l_ix_dn`): reused verbatim, just
   applied to compute the DESTINATION address instead of the source.

Every fact either piece depends on was already established and tested
by R0022, R0025, R0026, R0041. This Release exercises the identical
combination once more, confirmed explicitly during Gate 0 — the "first
vs mirror" finding R0026/R0030/R0034/R0038/R0040 each already reached
for their own mechanism's write-direction release, now a sixth time.
The read/write DIRECTION is a different axis from the MECHANISM's own
inherent complexity — R0041's own genuine complexity (extension-word
sub-field decoding) is a property of the MECHANISM, already fully
solved and reused unchanged; only the DIRECTION differs here, and
direction changes have consistently needed no new mechanism across
every prior addressing mode in this project.

## Two sequential fallible Memory operations, the second now a WRITE

The extension-word read (at `pc+2`) and the effective-address WRITE
(`am_memory_write32`) are each independently fallible. On EITHER
failure, `cpu` AND `memory` are both left completely unmodified —
reapplying R0038's own write-direction discipline, now combined with
R0041's own three-term address computation.

## Both registers only READ, neither written back

The base register (An) and index register (Xn) are both only READ
(`read_address_register`, reused unchanged for both roles exactly as
R0041 already established) — neither is modified. Verified with
dedicated "leaves X register unchanged" tests for both roles.

## Non-collision with FOUR prior sibling rows

Destination-mode-`110` is distinct from mode-`010` (R0026's own
already-real `MOVE.L Dn,(An)`), mode-`011` (R0030's own already-real
`MOVE.L Dn,(An)+`), mode-`100` (R0034's own already-real
`MOVE.L Dn,-(An)`), and mode-`101` (R0038's own already-real
`MOVE.L Dn,(d16,An)`) — the write-direction mirror of R0041's own
four-sibling read-direction proof.

## CCR effects

Identical shape to `MOVE.L Dn,(An)` (R0026): N/Z data-dependent from
the moved value, V/C unconditionally cleared, X unaffected.

## What remains deferred

`MOVE.B/W (d8,An,Xn),Dn` and `MOVE.B/W Dn,(d8,An,Xn)` (the byte/word
waves, both directions); absolute short/long addressing; PC-relative
addressing (including `(d8,PC,Xn)`, a natural reuse of this
mechanism's own index-decoding machinery); immediate addressing; JMP,
JSR; odd-address checking.
