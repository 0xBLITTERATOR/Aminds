# Technical Specification — MOVE.L Dn,(d16,An) Semantics
Release: R0038_CPU_Move_Displacement_Write

## Objective
Derive `MOVE.L Dn,(d16,An)`'s encoding as the reverse direction of
R0037's own `MOVE.L (d16,An),Dn` — mirroring R0025→R0026's own
"read direction first, write direction second" pattern for every
prior addressing-mode mechanism.

## Encoding

```
MOVE.L Dn,(d16,An): 0010 AAA 101 000 SSS
```
followed by a SEPARATE 16-bit extension word holding a signed
displacement, exactly as R0037's own read direction.

Derived TWO ways:

1. **Algebraic substitution on the DESTINATION mode field**: R0034's
   own already-verified `MOVE.L Dn,-(An)` (destination mode 100,
   `MATCH=0x2100`) plus one destination-mode step. A destination-mode
   step is worth `2^6 = 0x40` (NOT `0x8`, which is only correct for
   the SOURCE-mode field R0037's own read-direction formula used —
   this distinction was re-derived carefully this time, not pattern-
   matched blindly from R0037's own recent work): `0x2100 +
   (0b101-0b100)*0x40 = 0x2140`.
2. **Direct decoding of Musashi's own raw opcode-table row**
   `move 32 di d` (`0010...101000...`, fetched directly via `curl`,
   per R0037's own established discipline). Per R0027's own column-
   order finding (col1=DESTINATION, col2=SOURCE), `di d` names
   col1=displacement (the destination), col2=Dn direct (the source) —
   EXACTLY this direction, genuinely explicitly named this time
   (unlike R0037's own unnamed read direction, which lived in a
   general catch-all row instead). Decoding this row's own bits with
   a concrete register example reproduces `0x2140` exactly,
   independently confirming (1).

`AM_CPU_OPCODE_MOVE_L_DN_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_DN_DI_MATCH = 0x2140`. Verified: `MOVE.L
D0,(4,A1) = 0x2340` (`& 0xF1F8 == 0x2140`).

## No new mechanism: a pure combination, confirmed explicitly

`handle_move_l_dn_di` combines two already-proven pieces:

1. **R0026's own handler-initiated write-path discipline**
   (`handle_move_l_dn_ai`): value and address computed into locals,
   the write attempted via `am_memory_write32`, `cpu` touched only on
   success.
2. **R0037's own extension-word-read-then-sign-extend-then-add
   computation** (`handle_move_l_di_dn`): reused verbatim, just
   applied to compute the DESTINATION address (via `reg_dst_an`)
   instead of the source address.

Every fact either piece depends on was already established and tested
by R0022, R0025, R0026, R0037. This Release exercises the identical
combination once more — confirmed explicitly during Gate 0 rather than
assumed, the same "first vs mirror" finding R0026/R0030/R0034 each
already reached for their own mechanism's write-direction release.

## Two sequential fallible Memory operations, the second now a WRITE

The extension-word read (at `pc+2`) and the effective-address WRITE
(`am_memory_write32`) are each independently fallible. On EITHER
failure, `cpu` AND `memory` are both left completely unmodified — `pc`
is NOT advanced even if the extension word was already read, since
nothing commits until BOTH operations succeed. This reapplies R0037's
own two-step-fallible-operation discipline with the second step now a
WRITE instead of a READ — the failure test for the write step uses the
same out-of-range-address shape R0026's own write-failure test
established, combined with R0037's own "displacement=0, extension word
succeeds" setup to isolate the second failure point specifically.

## An is only READ, never written back

Exactly as R0037's own read direction already established for
Displacement addressing's own lack of an auto-modifying side effect —
`read_address_register` is reused unchanged, no
`write_address_register` call is needed (unlike postincrement/
predecrement's own write-direction handlers).

## Non-collision with THREE prior sibling rows — the second three-way check

Destination-mode-`101` is distinct from mode-`010` (R0026's own
already-real `MOVE.L Dn,(An)`), mode-`011` (R0030's own already-real
`MOVE.L Dn,(An)+`), mode-`100` (R0034's own already-real
`MOVE.L Dn,-(An)`), and mode-`001` (MOVEA, already excluded). Four
dedicated regression tests (one not-yet-implemented shape plus three
already-real siblings) confirm all three prior write-direction rows
continue to decode correctly and are unaffected by this Release's own
new row — the second three-sibling non-collision proof in this
project, after R0037's own read-direction one.

## CCR effects

Identical shape to `MOVE.L Dn,(An)` (R0026): N/Z data-dependent from
the moved value, V/C unconditionally cleared, X unaffected.

## The `.L` matrix for Displacement addressing

|                | Displacement |
|----------------|--------------|
| Read (`.L`)    | R0037        |
| Write (`.L`)   | R0038        |

Byte/word remains open for Displacement addressing, as does Indexed,
absolute, PC-relative, and immediate addressing for any size.

## What remains deferred

MOVE.B/W (d16,An),Dn and MOVE.B/W Dn,(d16,An) (the byte/word second
wave, both directions); Indexed addressing `(d8,An,Xn)`; absolute
short/long; PC-relative; immediate addressing; JMP, JSR; odd-address
checking.
