# Technical Specification — MOVE.B/W Dn,(An)+ Semantics
Release: R0032_CPU_Move_Postincrement_Write_Byte_Word

## Objective
Derive `MOVE.B Dn,(An)+`'s and `MOVE.W Dn,(An)+`'s encoding as R0030's
own byte/word second wave, and confirm the A7 byte-size exception
reapplies correctly on the write-back side, closing the full
read/write × byte/word/long matrix for Postincrement addressing.

## Encoding

```
MOVE.B Dn,(An)+: 0001 AAA 011 000 SSS
MOVE.W Dn,(An)+: 0011 AAA 011 000 SSS
```

Derived by substituting the byte/word size markers into R0030's own
already-verified `.L` formula (`0x20C0`) - the same algebra R0031 used
for the read direction.

`AM_CPU_OPCODE_MOVE_B_DN_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_B_DN_PI_MATCH = 0x10C0`. Verified: `MOVE.B
D0,(A1)+ = 0x12C0` (`& 0xF1F8 == 0x10C0`).
`AM_CPU_OPCODE_MOVE_W_DN_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_MOVE_W_DN_PI_MATCH = 0x30C0`. Verified: `MOVE.W
D0,(A1)+ = 0x32C0` (`& 0xF1F8 == 0x30C0`).

## Ground-truth note

Both sizes genuinely ARE explicitly named by Musashi's own generator:
`move 8 pi d 0001...011000...` and `move 16 pi d 0011...011000...`
decode, with wildcards zeroed, to exactly these values - the same
correctly-named-row situation R0030 already found for the long-size
write direction.

## The A7 byte-size exception, reused (not re-derived) on write-back

`handle_move_b_dn_pi` calls `postincrement_byte_amount` (R0031)
unchanged, now with the DESTINATION register (the one being written
to and then incremented). This is the first REUSE of that helper from
a different call site than the one it was introduced for
(`handle_move_b_pi_dn`'s own source-side call) - a direct confirmation
that the helper's own signature (`uint8_t reg -> uint32_t`, with no
assumption baked in about which OPCODE FIELD the register came from)
was general enough, mirroring the exact same confirmation R0026 gave
for `read_address_register`'s own destination-side reuse and R0030
gave for `write_address_register`'s own combination reuse.

`handle_move_w_dn_pi` hardcodes a flat `+2`, exactly as
`handle_move_w_pi_dn` (R0031) already does on the read side - word
needs no exception at all, regardless of which side of the instruction
(source or destination) the postincremented register sits on.

## Dedicated, contrast-based test coverage, reapplied

The same test-design discipline R0031 established for the read side is
reapplied here: `test_move_b_dn_pi_uses_usp_for_a7_in_user_mode_and_
increments_by_two` and `..._uses_ssp_for_a7_in_supervisor_mode_and_
increments_by_two` both assert the exact `+2` increment on write-back,
in BOTH privilege modes, directly contrasted against
`test_move_b_dn_pi_targets_correct_registers_and_memory_only`'s own
non-A7 register (A2) asserting the ordinary `+1` - proving the
exception is correctly scoped to A7 alone, not merely present. The
word-size sibling tests confirm A7 write-back at word size is the
SAME `+2` any other register gets, proving the exception's absence at
that width is preserved on the write-back side too.

## No new mechanism, confirmed explicitly

This Release combines only already-proven pieces: R0030's own write-
path discipline, R0028's own source-side narrowing, and R0031's own
`postincrement_byte_amount`. No new Memory primitive, no new address-
register helper, no new exception logic - only a new REUSE of an
existing one. The same "no new mechanism" shape R0028 and R0030 each
already demonstrated for their own matrix-completing combinations.

## Order of operations and failure posture, reapplied from R0030

The address used for the Memory write is An's value BEFORE any
increment; the register is incremented ONLY AFTER a successful write.
On a failed write, `cpu` AND `memory` are both left completely
unmodified (full `memcmp` on each) - the address register is
explicitly NOT incremented.

## No adjacency hazard

Destination-mode-`011` is distinct from mode-`010` (R0028's own
already-real `MOVE.B/W Dn,(An)`) and mode-`001` (MOVEA, already
excluded) at both sizes. Dedicated regression tests confirm R0028's
own real opcodes remain unaffected by this Release's own new rows.

## CCR effects

Identical shape to `MOVE.B/W Dn,(An)` (R0028) and `MOVE.L Dn,(An)+`
(R0030): N/Z data-dependent from the moved value at its own narrow
width, V/C unconditionally cleared, X unaffected.

## The full matrix is now complete

|          | Read (`(An)+,Dn`) | Write (`Dn,(An)+`) |
|----------|--------------------|----------------------|
| `.L`     | R0029              | R0030                |
| `.B`/`.W`| R0031              | R0032 (this Release)  |

## What remains deferred

Predecrement addressing (its own, different A7 decrement exception -
A7 decrements by 2 for byte operands, symmetric in spirit but a fresh
implementation, not a reuse of `postincrement_byte_amount`);
displacement, indexed, absolute, and PC-relative addressing modes;
JMP, JSR; odd-address checking.
