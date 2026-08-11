# Technical Specification — MOVE.B/W Dn,(An) Semantics
Release: R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word

## Objective
Derive `MOVE.B Dn,(An)`'s and `MOVE.W Dn,(An)`'s encoding as R0026's
own byte/word second wave, confirm the correctly-named Musashi ground
truth for this direction, and establish that no new Memory primitive
is needed - the full read/write × byte/word/long matrix for plain
Address Register Indirect MOVE closes with this Release.

## Encoding

```
MOVE.B Dn,(An): 0001 AAA 010 000 SSS
MOVE.W Dn,(An): 0011 AAA 010 000 SSS
```

Derived by substituting the byte (`0001`) and word (`0011`) size
markers into R0026's own already-verified formula (dest mode fixed at
`010`, source mode fixed at `000`) - the same bit-layout algebra
R0027 used for the read direction, applied here to the write
direction.

`AM_CPU_OPCODE_MOVE_B_DN_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_DN_AI_MATCH = 0x1080`. Verified: `MOVE.B
D0,(A1) = 0x1280` (`& 0xF1F8 == 0x1080`).
`AM_CPU_OPCODE_MOVE_W_DN_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_DN_AI_MATCH = 0x3080`. Verified: `MOVE.W
D0,(A1) = 0x3280` (`& 0xF1F8 == 0x3080`).

## Ground-truth note: a correctly-named Musashi row this time

R0027's own spec document (`move_ai_dn_semantics_bw.md`) recorded a
research finding: Musashi's own opcode-table generator names rows by
`col1 = DESTINATION addressing class, col2 = SOURCE restriction`, and
the `(An),Dn` direction (R0025's and R0027's own) has no specifically-
named row under that convention - it lives inside a general catch-all.

This Release's own direction is different: `Dn,(An)` genuinely IS
named explicitly, at every size, as `move <size> ai d` (destination
class = Address Register Indirect, source restricted to Data Register
Direct). Decoding `move 8 ai d 0001...010000...` and `move 16 ai d
0011...010000...` with wildcards zeroed gives exactly `0x1080` and
`0x3080` - directly confirming this Release's own encoding, and
retroactively re-confirming R0026's own already-frozen `MOVE.L
Dn,(An)` encoding (`0x2080`) at the row's long-size sibling
(`move 32 ai d`), independent of the earlier citation-precision
finding.

## No new Memory primitive required

`am_memory_write8` (R0027) and `am_memory_write16` (R0004) already
exist and are reused unchanged - a fact worth stating explicitly since
every OTHER Release in this addressing-mode family added something new
(R0025: `read_address_register`; R0026: the handler-initiated-write
pattern for MOVE; R0027: `am_memory_read8`/`write8`). This Release is
the first to combine only already-proven pieces at already-existing
widths, with no new mechanism of its own beyond the encoding itself.

## `read_address_register` is reused unchanged, on the destination side

Both handlers call `read_address_register(cpu, reg)` with the
destination register field (bits 11-9), identically to R0026's own
`MOVE.L Dn,(An)`. This is the fourth and fifth concrete confirmation
of the helper's own general design (after R0026's own long-size
destination-side use and R0027's two source-side byte/word uses).

## Source-side narrowing, no destination-side partial width

Both handlers extract only the source Dn's own low byte/word (the
"widen-for-flags-only" idiom's read side, `MOVE.B/W Dn,Dn`'s own,
R0009) and write EXACTLY that many bytes to Memory. Unlike R0027's own
`(An),Dn` direction (where the destination is a register with stale
upper bits to preserve), Memory has no "stale bits": the byte/word
write fully determines every byte it touches, so there is no two-sided
partial-width idiom here - only the source-side narrowing, mirroring
R0026's own `.L` shape exactly, just narrower.

## Non-partial-update discipline, reapplied

Value and address are both computed into local variables before the
write is attempted; `cpu` is touched only after the write succeeds -
the same discipline R0026's own `MOVE.L Dn,(An)` already established,
reapplied unchanged at both narrower sizes. The write-failure test at
each size `memcmp`s both `cpu` and `memory` in full, the same
requirement R0026's own write-path test first introduced.

## No adjacency hazard

MOVE's own destination-mode-`001` (MOVEA) exclusion is unaffected at
either size - both matches fix destination mode at `010`. Source-
mode-`010` (memory-to-memory) is also excluded - source mode remains
fixed at `000`. `OPCODE_MOVE_B_RESERVED_D0_A0` (R0009's own byte-
size MOVEA-shaped reserved-encoding constant) and `OPCODE_MOVEA_W_
D0_A0` (R0009's own legitimate word-size MOVEA constant) are both
reused directly for the destination-mode-001 regression at each size;
new `OPCODE_MOVE_B_AI_AI_SHAPE`/`OPCODE_MOVE_W_AI_AI_SHAPE` constants
prove the memory-to-memory exclusion, the byte/word siblings of
R0026's own `OPCODE_MOVE_L_AI_AI_SHAPE`.

## The address register is never modified

Identical fact to R0026's own `MOVE.L Dn,(An)`: plain Address Register
Indirect addressing has no side effect on the register used to compute
the destination address, regardless of the size of the value written.

## CCR effects

Identical shape to `MOVE.B/W Dn,Dn` (R0009) and `MOVE.L Dn,(An)`
(R0026): N/Z data-dependent from the MOVED value at its own narrow
width, V/C unconditionally cleared, X unaffected.

## The full matrix is now complete

|          | Read (`(An),Dn`) | Write (`Dn,(An)`) |
|----------|-------------------|---------------------|
| `.L`     | R0025             | R0026               |
| `.B`/`.W`| R0027             | R0028 (this Release) |

## What remains deferred

MOVE.L/B/W (An),(An) (memory-to-memory); MOVE.L/B/W Dn,An / An,Dn-
reversed forms; postincrement, predecrement, displacement, indexed,
absolute, and PC-relative addressing modes; JMP, JSR; odd-address
checking.
