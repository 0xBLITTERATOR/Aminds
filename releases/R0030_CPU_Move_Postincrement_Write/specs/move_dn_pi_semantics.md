# Technical Specification — MOVE.L Dn,(An)+ Semantics
Release: R0030_CPU_Move_Postincrement_Write

## Objective
Derive `MOVE.L Dn,(An)+`'s encoding as the mirror image of R0029's own
`MOVE.L (An)+,Dn`, confirm this Release introduces no new mechanism,
and re-verify the order-of-operations discipline on the write side.

## Encoding

```
MOVE.L Dn,(An)+: 0010 AAA 011 000 SSS
```

Destination mode `011` (postincrement) replaces R0026's own `010`
(plain indirect) - the mirror-image substitution of R0029's own
read-side change. `AM_CPU_OPCODE_MOVE_L_DN_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_DN_PI_MATCH = 0x20C0`. Verified: `MOVE.L
D0,(A1)+ = 0x22C0` (`& 0xF1F8 == 0x20C0`).

## Ground-truth note

Unlike R0029's own read-direction match, this write direction
genuinely IS explicitly named by Musashi's own opcode-table generator:
`move 32 pi d 0010...011000...` decodes, with wildcards zeroed, to
exactly `0x20C0` - directly confirming this Release's own encoding.
The same correctly-named-row situation R0028 already found when it
confirmed the plain-indirect write direction (`move 32 ai d`) relative
to R0027's own read direction.

## No new mechanism: a pure combination, confirmed explicitly

`handle_move_l_dn_pi` combines two already-proven pieces:

1. **R0026's own write-path discipline** (`handle_move_l_dn_ai`):
   value and address computed into locals, the write attempted via
   `am_memory_write32`, `cpu` touched only on success, the local
   `const`-discard idiom for the shared handler signature.
2. **R0029's own `write_address_register`** (the A7-aware write-back
   helper), called here on the DESTINATION side (mirroring how R0026
   already called `read_address_register` on the destination side for
   the plain-indirect write direction).

Every fact either piece depends on (A7 aliasing on read AND write-
back, write-failure atomicity checked via full `memcmp` on both `cpu`
and `memory`) was already established and tested by R0025, R0026, and
R0029. This Release exercises the identical combination once more, at
a size/direction (postincrement, write) not yet jointly exercised -
confirmed explicitly during Gate 0 rather than assumed, the same
"no new mechanism" verification R0028 performed for its own
combination of plain-indirect write + byte/word narrowing.

## Order of operations, reapplied to the write side

The address used for the Memory write is An's value BEFORE any
increment; the register is incremented by 4 ONLY AFTER a successful
write - the direct mirror of R0029's own read-side ordering.
`test_move_l_dn_pi_stores_to_original_address_and_increments_by_four_
after` proves both facts in one test (store correctness at the
original address, increment amount), the same sharp-single-test shape
R0029's own equivalent test used.

## Failure posture: reapplied from R0026's own write path

On a failed write, `cpu` AND `memory` are both left completely
unmodified (full `memcmp` on each) - the address register is
explicitly NOT incremented. This combines R0026's own memory-side
atomicity check with R0029's own register-side non-increment-on-
failure posture, both already established, now jointly exercised for
the first time.

## No adjacency hazard, and a new non-collision proof

Destination-mode-`011` is structurally distinct from mode-`010`
(R0026's own already-real `MOVE.L Dn,(An)`) and mode-`001` (MOVEA,
already excluded). `test_move_l_dn_pi_does_not_misdecode_movea_
shaped_opcode` proves the MOVEA exclusion (reusing R0008's own
`OPCODE_MOVEA_L_D0_A0` constant directly).
`test_move_l_dn_pi_does_not_misdecode_plain_indirect_shape` is the
write-side mirror of R0029's own non-collision proof: it confirms
R0026's own already-real opcode (mode `010`) continues to decode
correctly, unaffected by this Release's own new mode-`011` row, and
that R0026's own "no side effect on An" fact remains true for its own
row (A1 stays unchanged when R0026's opcode executes, in contrast to
this Release's own postincrement form).

## CCR effects

Identical shape to `MOVE.L Dn,(An)` (R0026) and `MOVE.L (An)+,Dn`
(R0029): N/Z data-dependent from the moved value, V/C unconditionally
cleared, X unaffected.

## What remains deferred

MOVE.B/W (An)+,Dn / Dn,(An)+ (byte/word second wave, including the A7
byte-size +2 exception); predecrement addressing; displacement,
indexed, absolute, and PC-relative addressing modes; JMP, JSR;
odd-address checking.
