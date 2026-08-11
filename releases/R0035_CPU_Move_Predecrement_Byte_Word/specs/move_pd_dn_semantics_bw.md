# Technical Specification — MOVE.B/W -(An),Dn Semantics
Release: R0035_CPU_Move_Predecrement_Byte_Word

## Objective
Derive `MOVE.B -(An),Dn`'s and `MOVE.W -(An),Dn`'s encoding as R0033's
own byte/word second wave, and implement the real MC68000 A7 byte-size
predecrement exception with its own fresh helper, per R0033's own
explicit reasoning.

## Encoding

```
MOVE.B -(An),Dn: 0001 DDD 000 100 AAA
MOVE.W -(An),Dn: 0011 DDD 000 100 AAA
```

Derived by substituting the byte (`0001`) and word (`0011`) size
markers into R0033's own already-verified `.L` formula (source mode
fixed at `100`) - the same algebra R0031 used for postincrement's own
byte/word second wave.

`AM_CPU_OPCODE_MOVE_B_PD_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_PD_DN_MATCH = 0x1020`. Verified: `MOVE.B
-(A0),D1 = 0x1220` (`& 0xF1F8 == 0x1020`).
`AM_CPU_OPCODE_MOVE_W_PD_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_PD_DN_MATCH = 0x3020`. Verified: `MOVE.W
-(A0),D1 = 0x3220` (`& 0xF1F8 == 0x3020`).

## Ground-truth note

Like R0033's own `.L` direction, neither byte nor word size has a
specifically-named Musashi row - both live inside the general
`move 8 d .`/`move 16 d .` catch-all rows, whose own legend
(`A+-DXWLdxI`) lists `-` as a legal source addressing choice at both
sizes.

## The A7 byte-size predecrement exception, implemented with its own
fresh helper

Real MC68000 hardware requires A7 to always remain even. Byte-sized
predecrement of A7 is the mirror image of R0031's own postincrement
exception: A7 decrements by 2, not 1. Every other address register
(A0-A6) always decrements by exactly 1 for a byte operand.

`predecrement_byte_amount(reg)` is a NEW, SEPARATE helper: returns `2`
for `reg == 7`, `1` otherwise - an identical magnitude to R0031's own
`postincrement_byte_amount`, but a genuinely distinct function.
R0033's own specification document explicitly warned against reusing
`postincrement_byte_amount` here: calling a function named for the
opposite mechanism from a predecrement handler would read as a
copy-paste error at the call site, undermining the Manifest's own "no
magic, explainable behavior" principle (Sec 4.2) even where the
returned value happens to be numerically correct. This Release makes
good on that warning - `predecrement_byte_amount` is a fresh, one-line
function, not an alias, wrapper, or call-through to
`postincrement_byte_amount`.

`handle_move_w_pd_dn` needs NO equivalent - word's own decrement (2)
is already even for every register, identical to what A7's own
byte-size exception produces, so there is no actual conditional to
express at word width; the word handler hardcodes a flat `-2`
directly, mirroring `handle_move_w_pi_dn`'s own established style.

## Dedicated, contrast-based test coverage for the exception, reapplied

The same test-design discipline R0031 established for postincrement is
reapplied here, on the decrement side:
`test_move_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two`
and `..._uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two`
both assert the exact `-2` decrement for A7 at byte size, in BOTH
privilege modes.
`test_move_b_pd_dn_fetches_from_new_decremented_address_not_original`
and `test_move_b_pd_dn_targets_correct_registers_only` both use a
NON-A7 register (A0, A3) and assert the ordinary `-1` decrement
explicitly - establishing the baseline "no exception" case directly
alongside the A7-specific tests. The word-size sibling tests confirm
A7 decrements by the SAME `-2` any other register would at word width
- proving the exception does NOT apply there.

## `read_address_register`/`write_address_register` reused unchanged

Both handlers reuse R0025's and R0029's own helpers exactly as R0033's
own `.L` form does - the A7 exception lives entirely in the decrement-
AMOUNT computation (`predecrement_byte_amount`), not in either
helper's own A7-resolution logic, which remains untouched.

## Decrement-before-access and two-sided partial-width write, reapplied

Both handlers compute the new (already-decremented) address FIRST and
fetch at that new address - the same ordering R0033's own `.L` form
established. The fetched value is then written into ONLY the
destination Dn's own low byte/word - the identical two-sided partial-
width idiom `MOVE.B/W (An),Dn` (R0027) already established for plain
indirect's own byte/word read side.

## Order of operations and failure posture, reapplied from R0033

On a failed read, `cpu` is completely unmodified - the address
register is NOT decremented. The failure test uses an address (`A0 =
0x00000000`) whose own decremented value wraps below zero, exercising
the same overflow-aware bounds-check branch R0033's own failure test
introduced.

## Non-collision with TWO prior sibling rows, at both sizes

Source-mode-`100` is distinct from mode-`010` (R0027's own already-
real `MOVE.B/W (An),Dn`), mode-`011` (R0031's own already-real
`MOVE.B/W (An)+,Dn`), and mode-`001` (still-excluded `MOVE.B/W
An,Dn`). Dedicated regression tests at each size confirm BOTH already-
real sibling opcodes continue to decode correctly, unaffected by this
Release's own new rows - the byte/word mirror of R0033's own dual
non-collision proof at long size.

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027) and `MOVE.L -(An),Dn`
(R0033): N/Z reflect the fetched value at its own narrow width, V/C
unconditionally cleared, X unaffected.

## What remains deferred

MOVE.B/W Dn,-(An) (write direction, byte/word - including the SAME A7
exception applying on write-back); displacement, indexed, absolute,
and PC-relative addressing modes; JMP, JSR; odd-address checking.
