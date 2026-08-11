# Technical Specification — MOVE.B/W (An)+,Dn Semantics
Release: R0031_CPU_Move_Postincrement_Byte_Word

## Objective
Derive `MOVE.B (An)+,Dn`'s and `MOVE.W (An)+,Dn`'s encoding as R0029's
own byte/word second wave, and implement the real MC68000 A7 byte-size
postincrement exception correctly, closing a gap explicitly deferred
by both R0029 and R0030.

## Encoding

```
MOVE.B (An)+,Dn: 0001 DDD 000 011 AAA
MOVE.W (An)+,Dn: 0011 DDD 000 011 AAA
```

Derived by substituting the byte (`0001`) and word (`0011`) size
markers into R0029's own already-verified `.L` formula (source mode
fixed at `011`) - the same algebra R0027 used for plain indirect's
own byte/word second wave.

`AM_CPU_OPCODE_MOVE_B_PI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_PI_DN_MATCH = 0x1018`. Verified: `MOVE.B
(A0)+,D1 = 0x1218` (`& 0xF1F8 == 0x1018`).
`AM_CPU_OPCODE_MOVE_W_PI_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_PI_DN_MATCH = 0x3018`. Verified: `MOVE.W
(A0)+,D1 = 0x3218` (`& 0xF1F8 == 0x3018`).

## Ground-truth note

Like R0029's own `.L` direction, neither byte nor word size has a
specifically-named Musashi row - both live inside the general
`move 8 d .`/`move 16 d .` catch-all rows, whose own legend
(`A+-DXWLdxI`) lists `+` as a legal source addressing choice at both
sizes.

## The A7 byte-size postincrement exception, implemented

Real MC68000 hardware requires A7 (the stack pointer) to always remain
even - the processor never allows an odd stack pointer value. Every
OTHER addressing-mode instruction so far either operates at a width
whose own increment is already even (word: 2, long: 4) or doesn't
touch A7's own alignment at all. Byte-sized postincrement of A7 is the
FIRST case where the "natural" increment (1) would produce an odd
value - real hardware special-cases exactly this: A7 advances by 2,
not 1, when the operand is a byte. Every other address register
(A0-A6) always advances by exactly 1 for a byte operand, with no
exception.

This was explicitly identified as a real, documented hardware fact
during R0029's own Gate 0 research, and deliberately deferred (not
silently generalized) since R0029/R0030 were both `.L`-only, where the
exception does not apply. This Release is where it is implemented.

`postincrement_byte_amount(reg)` is a new, small, private helper:
returns `2` for `reg == 7`, `1` otherwise. `handle_move_b_pi_dn` calls
it to compute the increment amount passed to `write_address_register`.
`handle_move_w_pi_dn` needs NO equivalent - word's own increment (2)
is already even for every register, identical to what A7's own
byte-size exception produces, so there is no actual conditional to
express at word width; the word handler hardcodes a flat `+2` directly
rather than introducing an unnecessary abstraction.

## Dedicated, explicit test coverage for the exception

`test_move_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two`
and `..._uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two`
both assert the exact `+2` increment for A7 at byte size, in BOTH
privilege modes - not assumed to generalize from testing only one, the
same discipline every prior A7-aliasing test in this project has
applied.
`test_move_b_pi_dn_fetches_from_original_address_and_increments_by_
one_after` and `test_move_b_pi_dn_targets_correct_registers_only` both
use a NON-A7 register (A0, A3) and assert the ordinary `+1` increment
explicitly - establishing the baseline "no exception" case directly
alongside the A7-specific tests, so the exception's own presence is
proven by CONTRAST within the same test suite, not merely asserted in
isolation. The word-size sibling tests
(`test_move_w_pi_dn_uses_usp_for_a7_in_user_mode`, `..._uses_ssp_...`)
confirm A7 advances by the SAME `+2` any other register would at word
width - proving the exception does NOT apply at this size, rather than
leaving that fact untested.

## `read_address_register`/`write_address_register` reused unchanged

Both handlers reuse R0025's and R0029's own helpers exactly as R0029's
own `.L` form does - the A7 exception lives entirely in the increment-
AMOUNT computation (`postincrement_byte_amount`), not in either
helper's own A7-resolution logic, which remains untouched.

## Two-sided partial-width write, reused from R0027

Both handlers write the fetched value into ONLY the destination Dn's
own low byte/word; the destination's stale upper bits survive
untouched - the identical idiom R0027's own `MOVE.B/W (An),Dn`
already established for plain indirect's own byte/word read side.

## Order of operations and failure posture, reapplied from R0029

The address used for the Memory read is An's value BEFORE any
increment; the register is incremented ONLY AFTER a successful read.
On a failed read, `cpu` is completely unmodified - the address
register is NOT incremented.

## No adjacency hazard

Source-mode-`011` is distinct from mode-`010` (R0027's own already-
real `MOVE.B/W (An),Dn`) and mode-`001` (still-excluded `MOVE.B/W
An,Dn`) at both sizes. Dedicated regression tests at both sizes
confirm R0027's own real opcodes remain unaffected by this Release's
own new rows.

## CCR effects

Identical shape to `MOVE.B/W (An),Dn` (R0027) and `MOVE.L (An)+,Dn`
(R0029): N/Z reflect the fetched value at its own narrow width, V/C
unconditionally cleared, X unaffected.

## What remains deferred

MOVE.B/W Dn,(An)+ (write direction - the SAME A7 exception applies on
the write-back increment, not yet implemented); predecrement
addressing (its own, DIFFERENT A7 exception, on the decrement side -
A7 decrements by 2 for byte operands, symmetric but not identical
logic); displacement, indexed, absolute, and PC-relative addressing
modes; JMP, JSR; odd-address checking.
