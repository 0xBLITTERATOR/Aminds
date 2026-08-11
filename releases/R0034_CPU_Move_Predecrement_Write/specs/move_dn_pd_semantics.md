# Technical Specification — MOVE.L Dn,-(An) Semantics
Release: R0034_CPU_Move_Predecrement_Write

## Objective
Derive `MOVE.L Dn,-(An)`'s encoding as the mirror image of R0033's own
`MOVE.L -(An),Dn`, confirm the correctly-named Musashi ground truth
for this direction, and reapply decrement-before-access ordering to
the write side.

## Encoding

```
MOVE.L Dn,-(An): 0010 AAA 100 000 SSS
```

Destination mode `100` (predecrement) replaces R0026's own `010`
(plain indirect) - the mirror-image substitution of R0033's own
read-side change. `AM_CPU_OPCODE_MOVE_L_DN_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_L_DN_PD_MATCH = 0x2100`. Verified: `MOVE.L
D0,-(A1) = 0x2300` (`& 0xF1F8 == 0x2100`).

## Ground-truth note

Unlike R0033's own read-direction match, this write direction
genuinely IS explicitly named by Musashi's own opcode-table generator:
`move 32 pd d 0010...100000...` decodes, with wildcards zeroed, to
exactly `0x2100` - directly confirming this Release's own encoding.
The same correctly-named-row situation R0030 found for plain-
indirect's own write direction relative to R0029's own read direction,
and R0032 confirmed a second time for postincrement.

## No new mechanism: a pure combination, confirmed explicitly

`handle_move_l_dn_pd` combines two already-proven pieces:

1. **R0026's own write-path discipline** (`handle_move_l_dn_ai`):
   value and address computed into locals, the write attempted via
   `am_memory_write32`, `cpu` touched only on success, the local
   `const`-discard idiom for the shared handler signature.
2. **R0033's own decrement-before-access ordering**
   (`handle_move_l_pd_dn`): the new (already-decremented) address is
   computed first, via `read_address_register` minus 4, and IS the
   address the access happens at.

Every fact either piece depends on (A7 aliasing on read AND write-
back, write-failure atomicity, non-decrement-on-failure) was already
established and tested by R0025, R0026, R0029, and R0033. This
Release exercises the identical combination once more, at a
size/direction (predecrement, write) not yet jointly exercised -
confirmed explicitly during Gate 0 rather than assumed, the same "no
new mechanism" verification R0030 and R0032 each performed for their
own combinations.

## Decrement-before-access, reapplied to the write side

The new (already-decremented) address is computed first; the write is
attempted AT THE NEW ADDRESS; only on success is the address register
(via `write_address_register`) committed with that same new value.
`test_move_l_dn_pd_stores_to_new_decremented_address_not_original`
proves this with a single sharp test: a poison value is placed at the
ORIGINAL address (which must remain untouched by the write), and the
actual write is confirmed to land at the NEW address instead - the
write-side mirror of R0033's own read-side order-of-operations proof.

## Failure posture: reapplied from R0026's and R0033's own work

On a failed write, `cpu` AND `memory` are both left completely
unmodified (full `memcmp` on each) - the address register is
explicitly NOT decremented. This combines R0026's own memory-side
atomicity check with R0033's own register-side non-decrement-on-
failure posture, both already established, now jointly exercised. The
failure test itself uses the same overflow-wraparound address shape
R0033's own read-side failure test introduced (`0x00000002`,
decrementing to `0xFFFFFFFE`), exercising `am_memory_write32`'s own
overflow-aware bounds check specifically, not merely its upper-bound
check.

## No adjacency hazard, and a dual non-collision proof

Destination-mode-`100` is distinct from mode-`010` (R0026's own
already-real `MOVE.L Dn,(An)`), mode-`011` (R0030's own already-real
`MOVE.L Dn,(An)+`), and mode-`001` (MOVEA, already excluded).
`test_move_l_dn_pd_does_not_misdecode_plain_indirect_shape` and
`test_move_l_dn_pd_does_not_misdecode_postincrement_shape` each
confirm one of the two already-real sibling opcodes continues to
decode correctly and is unaffected by this Release's own new row - the
write-side mirror of R0033's own dual non-collision proof, and the
second Release in this project needing two sibling-row checks at once.

## CCR effects

Identical shape to `MOVE.L Dn,(An)` (R0026) and `MOVE.L Dn,(An)+`
(R0030): N/Z data-dependent from the moved value, V/C unconditionally
cleared, X unaffected.

## The `.L` matrix for every addressing mode built so far is now
complete

|                | Plain Indirect | Postincrement | Predecrement |
|----------------|-----------------|-----------------|----------------|
| Read (`.L`)    | R0025           | R0029           | R0033          |
| Write (`.L`)   | R0026           | R0030           | R0034          |

Byte/word remains complete for plain indirect (R0027/R0028) and
postincrement (R0031/R0032), and still open for predecrement.

## What remains deferred

MOVE.B/W -(An),Dn / Dn,-(An) (byte/word second wave, both directions,
including the A7 byte-size -2 exception, its own fresh derivation);
displacement, indexed, absolute, and PC-relative addressing modes;
JMP, JSR; odd-address checking.
