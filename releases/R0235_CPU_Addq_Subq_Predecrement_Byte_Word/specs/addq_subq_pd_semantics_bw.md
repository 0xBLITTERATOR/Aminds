# Technical Specification — ADDQ/SUBQ #<data>,-(An) Byte/Word Semantics
Release: R0235_CPU_Addq_Subq_Predecrement_Byte_Word

## Objective
Derive ADDQ.B/W and SUBQ.B/W #<data>,-(An)'s encoding and CCR effects
precisely enough to implement and test them without ambiguity, per
Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding

Same general format as R0234's own `.L` forms - only the size field
differs:

```
ADDQ.B #<data>,-(An): 0101 ddd 000 100 AAA
ADDQ.W #<data>,-(An): 0101 ddd 001 100 AAA
SUBQ.B #<data>,-(An): 0101 ddd 100 100 AAA
SUBQ.W #<data>,-(An): 0101 ddd 101 100 AAA
```

`AM_CPU_OPCODE_ADDQ_B_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_B_PD_MATCH = 0x5020`.
`AM_CPU_OPCODE_ADDQ_W_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_PD_MATCH = 0x5060`.
`AM_CPU_OPCODE_SUBQ_B_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_B_PD_MATCH = 0x5120`.
`AM_CPU_OPCODE_SUBQ_W_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_PD_MATCH = 0x5160`.

Each R0233's own PI byte/word MATCH `+0x0008` (mode `100` instead of
`011`), the same mode-step arithmetic R0234 established at `.L` size.

## CCR — reuses R0233's own PI byte/word formula

Same narrow-width computation `handle_addq_b_pi`/`handle_addq_w_pi`
(and the SUBQ equivalents) already established, just now with the
decrement-before-access side effect layered on top - the same
combination R0234 itself is: two already-proven idioms combined, not
a new one.

## GENUINELY NEW: A7's own predecrement-by-2 byte-width exception, first observable for ADDQ/SUBQ

Reuses `predecrement_byte_amount` (defined at R0035, reused unchanged
by every Predecrement-capable mnemonic since) directly:
`(reg == 7u) ? 2u : 1u`. At BYTE width, A0-A6 decrement by exactly 1;
A7 (aliased to usp/ssp) decrements by exactly 2, to preserve the stack
pointer's own word alignment. At WORD width, every register decrements
by exactly 2. Re-derived by direct inspection of `handle_eor_b_dn_pd`'s
own R0216 usage of the same helper, not assumed to apply merely
because the helper exists and R0233's own postincrement-by-2 exception
already confirmed the general pattern for ADDQ/SUBQ.

Proven by two dedicated tests per mnemonic: one confirming a
non-A7 register (A3) decrements by exactly 1 at byte width, and one
confirming A7 specifically decrements by exactly 2 at byte width, in
BOTH privilege modes.

## TWO fallible Memory operations per size

Destination read (at the NEW, already-decremented address), then
destination write - matching R0234's own `.L` finding and EOR's own
R0216 finding.

## Non-collision with the Postincrement shape

Confirmed by dedicated regressions: an ADDQ.B/SUBQ.B `#<data>,(An)+`-
shaped opcode (R0233's own real encoding, mode `011`) still decodes
through its OWN handler, not misrouted through this Release's new
Predecrement handlers - and INCREMENTS (not decrements) its own An,
proving the PI handler (not the PD one) actually ran.

## Zero test-authoring bugs — the R0234 lesson applied proactively

Every test address in this Release was chosen from a pre-planned,
strictly separated opcode range (`0x2B0`-`0x360`) and data range
(`0x3D0`+) BEFORE any test was written. R0234's own address-collision
bug (opcode and 32-bit operand data landing at the same address by
coincidence) was a REACTIVE discovery; this Release applied the same
lesson PROACTIVELY, and no equivalent bug occurred.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## What this closes

Predecrement is now CLOSED entirely for both ADDQ and SUBQ, at all
three sizes (R0234-R0235) - the THIRD of ADDQ's/SUBQ's own seven
expected `<ea>` mechanisms to reach full closure (after Address
Register Indirect, R0230-R0231, and Postincrement, R0232-R0233),
mirroring EOR's own R0215-R0216 closure of this identical mechanism.

## What remains deferred

Every other addressing-mode mechanism (Displacement, Indexed,
Absolute Short, Absolute Long); PC-relative and Immediate forms
(permanently invalid as a destination); odd-`pc` Address Error
checking.
