# Technical Specification — ADDQ/SUBQ #<data>,(An)+ Byte/Word Semantics
Release: R0233_CPU_Addq_Subq_Postincrement_Byte_Word

## Objective
Derive ADDQ.B/W and SUBQ.B/W #<data>,(An)+'s encoding and CCR effects
precisely enough to implement and test them without ambiguity, per
Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding

Same general format as R0232's own `.L` forms - only the size field
differs:

```
ADDQ.B #<data>,(An)+: 0101 ddd 000 011 AAA
ADDQ.W #<data>,(An)+: 0101 ddd 001 011 AAA
SUBQ.B #<data>,(An)+: 0101 ddd 100 011 AAA
SUBQ.W #<data>,(An)+: 0101 ddd 101 011 AAA
```

`AM_CPU_OPCODE_ADDQ_B_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_B_PI_MATCH = 0x5018`.
`AM_CPU_OPCODE_ADDQ_W_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_PI_MATCH = 0x5058`.
`AM_CPU_OPCODE_SUBQ_B_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_B_PI_MATCH = 0x5118`.
`AM_CPU_OPCODE_SUBQ_W_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_PI_MATCH = 0x5158`.

Each R0231's own AI byte/word MATCH `+0x0008` (mode `011` instead of
`010`), the same mode-step arithmetic R0232 established at `.L` size.

## CCR — reuses R0231's own AI byte/word formula

Same narrow-width computation `handle_addq_b_ai`/`handle_addq_w_ai`
(and the SUBQ equivalents) already established, just now with the
write-back-only-on-success postincrement side effect layered on top -
the same combination R0232 itself is: two already-proven idioms
combined, not a new one.

## GENUINELY NEW: A7's own postincrement-by-2 byte-width exception, first observable for ADDQ/SUBQ

Reuses `postincrement_byte_amount` (defined at R0031, reused unchanged
by every Postincrement-capable mnemonic since) directly:
`(reg == 7u) ? 2u : 1u`. At BYTE width, A0-A6 advance by exactly 1;
A7 (aliased to usp/ssp) advances by exactly 2, to preserve the stack
pointer's own word alignment. At WORD width, every register (including
A7) advances by exactly 2 - already a multiple of 2, no exception
applies. This was RE-DERIVED by direct inspection of
`handle_eor_b_dn_pi`'s own R0214 usage of the same helper, not assumed
to apply merely because the helper exists.

Proven by two dedicated tests per mnemonic: one confirming a
non-A7 register (A3) advances by exactly 1 at byte width, and one
confirming A7 specifically advances by exactly 2 at byte width, in
BOTH privilege modes (usp in user mode, ssp in supervisor mode).

## TWO fallible Memory operations per size

Destination read, then destination write - matching R0232's own `.L`
finding and EOR's own R0214 finding at this identical mechanism.

## Non-collision with the AI shape

Confirmed by dedicated regressions: an ADDQ.B/SUBQ.B `#<data>,(An)`-
shaped opcode (R0231's own real encoding, mode `010`) still decodes
through its OWN no-auto-modify handler, not misrouted through this
Release's new Postincrement handlers - and does NOT increment its own
An, proving the AI handler (not the PI one) actually ran.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## What this closes

Postincrement is now CLOSED entirely for both ADDQ and SUBQ, at all
three sizes (R0232-R0233) - the SECOND of ADDQ's/SUBQ's own seven
expected `<ea>` mechanisms to reach full closure (after Address
Register Indirect, R0230-R0231), mirroring EOR's own R0213-R0214
closure of this identical mechanism.

## What remains deferred

Every other addressing-mode mechanism (Predecrement, Displacement,
Indexed, Absolute Short, Absolute Long); PC-relative and Immediate
forms (permanently invalid as a destination); odd-`pc` Address Error
checking.
