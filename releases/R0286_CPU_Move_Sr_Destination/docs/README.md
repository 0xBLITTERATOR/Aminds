# R0286 — Release-Specific Documentation

R0286 introduces **no new ADR**. Eight more `k_opcode_table` rows,
reusing CLR's own already-established destination-`<ea>` decode
mechanism (minus its own discarded read, resolved differently — see
below).

## Closing a family this project committed to across three Releases

R0283's own Gate 0 laid out a concrete three-Release plan for the
remaining `MOVE to/from SR/CCR` forms. This Release executes the
third and final step, completing the entire five-form `MOVE to/from
SR/CCR/USP` family opened at R0283 (`MOVE An,USP`/`MOVE USP,An`) and
carried through R0284 (`MOVE <ea>,CCR`) and R0285 (`MOVE <ea>,SR`).
No batching decision needs to be discussed here, per this project's
own established practice of stating explicitly when a family-closing
Release has no remaining sibling to weigh against (mirroring R0273's
own closure of the immediate memory-form family and R0278's own
closure of the Shift/Rotate memory-form family).

## Resolving the question the family's own Gate 0 line explicitly left open

R0283's own Gate 0 research, while proposing the overall three-
Release plan, explicitly declined to resolve one specific question
with confidence: does `MOVE SR,<ea>` share CLR's own documented
discarded-read-before-write bus quirk? Rather than let this question
sit unresolved into implementation, or default to blindly copying
CLR's pattern out of caution, this Release dispatched dedicated Gate
0 research specifically to answer it. The conclusion (no shared quirk
— MOVE-class instructions have their own dedicated data-transfer
pathway, distinct from the read-modify-write pathway CLR/NEGX/NEG/NOT
share) is reasoned from first principles about WHY CLR's own quirk
exists in the first place, not merely asserted. This is the same
"state the reasoning behind an architectural decision explicitly, not
just the decision itself" discipline R0264's own original CLR
Release already established for the discarded-read finding itself.

## A stronger cross-check than either of this family's own prior two Releases had

R0284 and R0285 each verified their own opcode's own base value
against exactly one already-frozen sibling constant. This Release's
own base value (`0x40C0`) is confirmed as the FOURTH member of a
four-instruction encoding-space family whose other three members
(NEGX unimplemented, CLR frozen since R0264, and the two prior
Releases' own `SS=11` repurposings) are all already independently
established in this codebase — three independent confirmed data
points converging on the same conclusion, not one assumption checked
twice.

## Getting the destination set right required recognizing a role reversal

`MOVE <ea>,CCR` and `MOVE <ea>,SR` (R0284/R0285) both read from a
general source, legally any of twelve addressing modes. `MOVE
SR,<ea>` reverses this: it WRITES to `<ea>`, so only the eight
data-alterable forms are legal, matching CLR's own destination set
instead. Correctly identifying this role reversal - rather than
naively continuing the twelve-form pattern the two prior sibling
Releases both used - was the key structural decision this Release's
own Gate 0 made explicitly, not left to be caught by a test failure
later.

See `specs/move_sr_destination_semantics.md` for the full instruction-
semantics treatment, including the complete discarded-read reasoning.
