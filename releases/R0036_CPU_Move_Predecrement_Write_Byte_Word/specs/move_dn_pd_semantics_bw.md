# Technical Specification — MOVE.B/W Dn,-(An) Semantics
Release: R0036_CPU_Move_Predecrement_Write_Byte_Word

## Objective
Derive `MOVE.B Dn,-(An)`'s and `MOVE.W Dn,-(An)`'s encoding as
R0034's own byte/word second wave (predecrement's own write
direction), reapplying R0035's own `predecrement_byte_amount` helper
UNCHANGED on the write-back side — the write-side mirror of R0032's
own reuse of `postincrement_byte_amount`.

## Encoding

```
MOVE.B Dn,-(An): 0001 AAA 100 000 SSS
MOVE.W Dn,-(An): 0011 AAA 100 000 SSS
```

Derived by substituting the byte (`0001`) and word (`0011`) size
markers into R0034's own already-verified `.L` formula (destination
mode fixed at `100`) — the same algebra R0035 used for predecrement's
own read-direction byte/word second wave, mirrored to the write side.

`AM_CPU_OPCODE_MOVE_B_DN_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_DN_PD_MATCH = 0x1100`. Verified: `MOVE.B
D0,-(A1) = 0x1300` (`& 0xF1F8 == 0x1100`).
`AM_CPU_OPCODE_MOVE_W_DN_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_DN_PD_MATCH = 0x3100`. Verified: `MOVE.W
D0,-(A1) = 0x3300` (`& 0xF1F8 == 0x3100`).

## Ground-truth note

Like R0034's own `.L` direction, this write direction genuinely IS
explicitly named by Musashi's own opcode-table generator: `move 8 pd
d` and `move 16 pd d` decode, with wildcards zeroed, to exactly
`0x1100` and `0x3100` — directly confirming this Release's own
encoding. The same correctly-named-row situation R0030/R0032/R0034
each already found for their own write directions.

## No new mechanism: a pure combination, confirmed explicitly

`handle_move_b_dn_pd` and `handle_move_w_dn_pd` combine three
already-proven pieces:

1. **R0022's own handler-initiated Memory write discipline**: value
   and address computed into locals, the write attempted via
   `am_memory_write8`/`write16`, `cpu` touched only on success.
2. **R0034's own decrement-before-access ordering, reapplied to the
   write side**: the new (already-decremented) address is computed
   first and IS the address the write happens at.
3. **R0035's own `predecrement_byte_amount` helper, reused UNCHANGED**
   at byte size — the write-side reuse mirroring R0032's own reuse of
   `postincrement_byte_amount`. Unlike R0033→R0035's own
   naming-clarity argument (which governed introducing a NEW,
   separate helper for the opposite MECHANISM), reusing the SAME
   helper on the WRITE side of the SAME mechanism (predecrement) is
   the correct call: both call sites decrement the SAME register
   using the SAME real MC68000 rule, just at different points in that
   one mechanism's own read/write pair. This is exactly the shape
   R0031→R0032 already established for postincrement, applied here on
   its mirror image.

Word size needs no equivalent helper: word's own decrement (2) is
already even for every register, so `handle_move_w_dn_pd` hardcodes a
flat `-2` directly, mirroring `handle_move_w_dn_pi`'s own established
style (R0032).

Every fact each piece depends on was already established and tested
by R0022, R0025, R0027, R0029, R0031, R0032, R0034, and R0035. This
Release exercises the identical combination once more, at a
size/direction (predecrement, write, byte/word) not yet jointly
exercised — confirmed explicitly during Gate 0 rather than assumed,
mirroring R0032's own "no new mechanism" finding for postincrement's
own write-byte/word wave.

## Decrement-before-access, reapplied to byte/word write

The new (already-decremented) address is computed first via
`read_address_register` minus `predecrement_byte_amount(reg)` (byte)
or a flat `2` (word); the write is attempted AT THE NEW ADDRESS; only
on success is the address register (via `write_address_register`)
committed with that same new value. Each size's own
`stores_to_new_decremented_address_not_original` test proves this with
a poison value at the ORIGINAL address, which must remain untouched.

## The A7 byte-size exception, reapplied on write-back

`predecrement_byte_amount(reg)` (R0035, reused unchanged) returns `2`
for `reg == 7`, `1` otherwise. `handle_move_b_dn_pd` calls it exactly
as `handle_move_b_pd_dn` (R0035) already does — the only difference
between the two handlers is WHICH side of the read/write pair the
decrement result feeds into. `test_move_b_dn_pd_uses_usp_for_a7_in_
user_mode_and_decrements_by_two` and `..._uses_ssp_for_a7_in_
supervisor_mode_and_decrements_by_two` both assert the exact `-2`
decrement on write-back, in BOTH privilege modes — the write-side
mirror of R0035's own read-side coverage, itself mirroring R0032's own
write-side reapplication of R0031's postincrement exception.

## Failure posture: reapplied from R0026/R0030/R0034

On a failed write, `cpu` AND `memory` are both left completely
unmodified (full `memcmp` on each) — the address register is
explicitly NOT decremented. The failure test uses the same
overflow-wraparound address shape R0033/R0034/R0035 each already
introduced (an address whose decrement wraps below zero in `uint32_t`
arithmetic), exercising `am_memory_write8`'s/`write16`'s own
overflow-aware bounds check specifically.

## Non-collision with TWO prior sibling rows, at both sizes

Destination-mode-`100` is distinct from mode-`010` (R0028's own
already-real `MOVE.B/W Dn,(An)`), mode-`011` (R0032's own already-real
`MOVE.B/W Dn,(An)+`), and mode-`001` (MOVEA-shaped, still excluded).
`does_not_misdecode_plain_indirect_shape` and `does_not_misdecode_
postincrement_shape` each confirm one of the two already-real sibling
opcodes continues to decode correctly and is unaffected by this
Release's own new rows — the byte/word mirror of R0034's own dual
non-collision proof at long size.

## CCR effects

Identical shape to `MOVE.B/W Dn,(An)` (R0028) and `MOVE.L Dn,-(An)`
(R0034): N/Z reflect the moved value at its own narrow width, V/C
unconditionally cleared, X unaffected.

## The full read/write × byte/word/long matrix, for every addressing
mode built so far, is now complete

|                | Plain Indirect | Postincrement | Predecrement |
|----------------|-----------------|-----------------|----------------|
| Read (`.L`)    | R0025           | R0029           | R0033          |
| Write (`.L`)   | R0026           | R0030           | R0034          |
| Read (`.B/.W`) | R0027           | R0031           | R0035          |
| Write (`.B/.W`)| R0028           | R0032           | **R0036**      |

This is the first time all twelve cells of this matrix are filled.

## What remains deferred

Displacement, indexed, absolute, and PC-relative addressing modes for
MOVE; the reverse An-direct-as-source form; every non-MOVE
instruction family's own addressing-mode support; JMP, JSR, MOVEM,
MOVEP, LEA, PEA; odd-address checking.
