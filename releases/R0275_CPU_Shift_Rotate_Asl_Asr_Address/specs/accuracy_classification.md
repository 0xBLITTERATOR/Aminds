# Technical Specification — Accuracy Classification
Release: R0275_CPU_Shift_Rotate_Asl_Asr_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0275 reproduces `ASL.W/ASR.W
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 14 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — a genuinely different opcode sub-format, verified by dedicated Gate 0 research rather than offset-ladder derivation

Every memory-form Release since R0264 derived its own MATCH values by
applying an already-proven offset ladder to an already-implemented
Dn-only base. This Release could not: the Shift/Rotate memory form is
a structurally distinct opcode sub-table, not an offset-ladder
extension. Rather than attempt to reverse-engineer the bit layout
from the four already-established Dn-only hex values alone (a method
that risks silent misplacement of the type/direction fields, since
the memory form relocates the type field to a different bit position
than the register form uses), a dedicated background research
subagent was tasked with deriving the encoding from first principles
and cross-checking it against Musashi's own opcode-info table before
any code was written. This is the first Release in the memory-form
sequence (R0264, R0267, R0269-R0274) to require this kind of dedicated
pre-implementation research rather than a direct application of an
already-proven derivation formula — reflecting the CPU Architecture
Release Optimization Protocol's own explicit guidance to "scope
conservatively when genuinely new architecture is introduced."

**This is also the family's own first fallible-Memory Release** —
every Shift/Rotate Release since R0245 explicitly documents "No
fallible Memory operation." Combining three already-proven mechanisms
(extension-word ordering, read-modify-write idiom, and the Dn-only
compute/CCR formulas) for the first time within this specific family
required tracing each piece back to its own specific prior Release
and confirming none of their own assumptions conflict — the same
composition-tracing discipline every combined-mechanism Release since
R0267 has applied.

**Deliberately scoped to ASL/ASR alone**, mirroring R0245's own
Dn-form pairing precedent for these two mnemonics specifically
(shared `tt=00` "arithmetic" type). LSL/LSR, ROL/ROR, and ROXL/ROXR
each remain their own future Release.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

LSL/LSR, ROL/ROR, ROXL/ROXR's own memory `<ea>` forms. ASL's/ASR's
own `.B`/`.L` memory forms (structurally nonexistent — the size field
is repurposed as the memory-form marker itself, leaving no room for a
size distinction). ASL's/ASR's own An-direct, PC-relative, and
immediate-source memory forms (illegal shift/rotate targets).
