# Technical Specification — ADDQ/SUBQ #<data>,(An)+ Semantics
Release: R0232_CPU_Addq_Subq_Postincrement

## Objective
Derive ADDQ.L #<data>,(An)+ and SUBQ.L #<data>,(An)+'s encoding and
CCR effects precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

Mode `011` (Postincrement) instead of `010` (Address Register
Indirect):

```
ADDQ.L #<data>,(An)+: 0101 ddd 010 011 AAA
SUBQ.L #<data>,(An)+: 0101 ddd 110 011 AAA
```

`AM_CPU_OPCODE_ADDQ_L_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_PI_MATCH = 0x5098`.
`AM_CPU_OPCODE_SUBQ_L_PI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_PI_MATCH = 0x5198`.

Each R0230's own AI MATCH `+0x0008` (mode `011` instead of `010`), the
same `mode_value * 8` step EOR's own R0213 established at this
identical mechanism — confirmed via direct inspection:
`AM_CPU_OPCODE_EOR_L_DN_PI_MATCH - AM_CPU_OPCODE_EOR_L_DN_AI_MATCH ==
0x0008`. Verified concretely: `ADDQ.L #1,(A3)+` (data field=001,
An=011) = `0101 001 010 011 011` = `0x529B`.
`0x529B & 0xF1F8 == 0x5098`. Y.

## Write-back-only-on-success ordering — re-confirmed, not assumed

Mirrors `handle_eor_l_dn_pi`'s own R0213 shape exactly: the
destination is read and written at the PRE-increment address; the
address register is incremented by 4 ONLY AFTER the write succeeds.
A destination read failure leaves the address register completely
untouched. This was explicitly re-derived by direct inspection of
`handle_eor_l_dn_pi`'s own source, not assumed to extend Address
Register Indirect's own (no auto-modify at all) shape by analogy.

## CCR — reuses R0230's own full-32-bit formula

Identical to `handle_addq_l_ai`'s/`handle_subq_l_ai`'s own R0230
formula (which itself reuses `handle_add_l_dn_dn`'s/
`handle_sub_l_dn_dn`'s own R0010/R0011 shape) — full CCR computation,
not the flag-untouched An-direct shape.

## TWO fallible Memory operations

Destination read, then destination write — the write-back to the
address register itself cannot fail, matching EOR's own R0213 finding
at this identical mechanism exactly.

## A7's own byte-width exception: deferred, not yet observable

MOVE's own R0033 established that A7 always postincrements by 2 (not
1) at byte width, to preserve word alignment. This exception is NOT
YET OBSERVABLE at `.L` size (this Release's own only size) since `.L`
always advances by 4 regardless of which register is involved -
deferred explicitly to this mechanism's own byte/word wave, where
A0-A6 will advance by 1 (byte)/2 (word) but A7 will need the same
+2-at-byte-width exception every prior Postincrement-capable mnemonic
in this project has already established.

## Non-collision with the Address Register Indirect shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L `#<data>,(An)`-
shaped opcode (R0230's own real encoding, mode `010`) still decodes
through its OWN no-auto-modify handler, not misrouted through this
Release's new Postincrement handlers — and critically, does NOT
increment its own An, proving the AI handler (not the PI one) actually
ran.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values (`0x5098`, `0x5198`) before
writing any code. Found zero existing misdecode-regression tests using
these shapes.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (a natural "second wave",
mirroring EOR's own R0213→R0214 precedent, and the mechanism where
A7's own byte-width exception first becomes observable); every other
addressing-mode mechanism (Predecrement, Displacement, Indexed,
Absolute Short, Absolute Long); PC-relative and Immediate forms;
odd-`pc` Address Error checking.
