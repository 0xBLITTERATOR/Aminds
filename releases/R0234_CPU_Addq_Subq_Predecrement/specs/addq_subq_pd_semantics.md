# Technical Specification — ADDQ/SUBQ #<data>,-(An) Semantics
Release: R0234_CPU_Addq_Subq_Predecrement

## Objective
Derive ADDQ.L #<data>,-(An) and SUBQ.L #<data>,-(An)'s encoding and
CCR effects precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

Mode `100` (Predecrement) instead of `011` (Postincrement):

```
ADDQ.L #<data>,-(An): 0101 ddd 010 100 AAA
SUBQ.L #<data>,-(An): 0101 ddd 110 100 AAA
```

`AM_CPU_OPCODE_ADDQ_L_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_PD_MATCH = 0x50A0`.
`AM_CPU_OPCODE_SUBQ_L_PD_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_PD_MATCH = 0x51A0`.

Each R0232's own PI MATCH `+0x0008` (mode `100` instead of `011`), the
same `mode_value * 8` step EOR's own R0215 established at this
identical mechanism — confirmed via direct inspection:
`AM_CPU_OPCODE_EOR_L_DN_PD_MATCH - AM_CPU_OPCODE_EOR_L_DN_PI_MATCH ==
0x0008`.

## Predecrement is the structural MIRROR of Postincrement — re-derived, not assumed symmetric

Confirmed via direct inspection of `handle_eor_l_dn_pd`'s own R0215
source: the decremented address is computed FIRST, into a LOCAL
variable (`An - 4`), NOT written back to An immediately. That local
address is then used for BOTH the destination read and the destination
write. Only AFTER a successful write is the decremented value
committed to An via `write_address_register`.

This ordering was explicitly re-derived rather than assumed by
mechanical mirror-image reasoning from Postincrement's own "increment
after a successful write" shape (R0232) — the two mechanisms share the
same "no partial side effect on failure" property, but arriving at
that conclusion required checking EOR's own actual implementation, not
just inverting Postincrement's own logic by inspection alone. On a
destination read OR write failure, An is NOT decremented at all — the
same "no partial side effect" guarantee Postincrement's own R0232
established, confirmed to hold for Predecrement too via this direct
check.

## CCR — reuses R0230's own full-32-bit formula

Identical to `handle_addq_l_ai`'s/`handle_subq_l_ai`'s own R0230
formula, matching every prior mechanism.

## TWO fallible Memory operations

Destination read (at the NEW, already-decremented address), then
destination write (at the SAME new address) — matching every prior
mechanism.

## A7's own predecrement-by-2 byte-width exception: deferred, not yet observable

`predecrement_byte_amount` (established at R0035) is NOT YET
OBSERVABLE at `.L` size (this Release's own only size), since `.L`
always advances by 4 regardless of which register is involved -
deferred explicitly to this mechanism's own byte/word wave, the same
posture R0232 established for the postincrement exception.

## Non-collision with the Postincrement shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L
`#<data>,(An)+`-shaped opcode (R0232's own real encoding, mode `011`)
still decodes through its OWN handler, not misrouted through this
Release's new Predecrement handlers — and critically, INCREMENTS (not
decrements) its own An, proving the PI handler (not the PD one)
actually ran.

## A genuine test-authoring bug caught and fixed during Gate 4

The initial draft of `test_addq_l_pd_is_deterministic_across_instances`
wrote both the opcode word AND the 32-bit operand data at the SAME
address, because the chosen `An` value's own decremented address
happened to coincide with the opcode fetch address - the data write
silently corrupted the just-written opcode. This is a genuinely new
failure mode specific to Predecrement: the address used for the memory
operation is `An - 4`, not `An` itself, so a test author picking `An`
"nearby" the opcode address (a habit that was safe for every
non-auto-modify or postincrement mechanism, where the operand address
equals `An` directly) can accidentally alias with the opcode. Caught
immediately by the first build/test run; fixed by choosing a
sufficiently separated data address.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (a natural "second wave",
mirroring EOR's own R0215→R0216 precedent, and the mechanism where A7's
own predecrement-by-2 byte-width exception first becomes observable
for ADDQ/SUBQ); every other addressing-mode mechanism (Displacement,
Indexed, Absolute Short, Absolute Long); PC-relative and Immediate
forms; odd-`pc` Address Error checking.
