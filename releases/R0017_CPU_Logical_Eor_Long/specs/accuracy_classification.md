# Technical Specification — Accuracy Classification
Release: R0017_CPU_Logical_Eor_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0016.

## Selected level: Functional Accuracy

Unchanged from R0003-R0016. R0017 reproduces EOR.L Dn,Dn's correct
documented *effect* — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row is an internal decode extension - ADR-0006
stands (15th consecutive Release re-verifying `am_machine.c`/
`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — the most novel-feeling instruction-accuracy fact since
the arithmetic trio's own new-mechanism Releases

**Register roles are reversed, proven not assumed.** EOR's `Dn` field
(bits 11-9) is the source; its `<ea>` field (bits 2-0 for the Dn,Dn
case) is the destination that receives the write - the opposite of
MOVE/ADD/SUB/CMP/AND/OR. Confirmed via direct fetch ("Source XOR
Destination -> Destination," `Dn` named the source), not inferred
from surface similarity to AND/OR. Two dedicated tests
(`test_eor_writes_to_ea_register_not_dn_register`,
`test_eor_field_order_is_not_accidentally_symmetric`) exist
specifically to fail if this were implemented backwards - a stronger
verification posture than "the value comes out right," since XOR's
own commutativity at the value level could otherwise mask a
role-order bug.

**A same-register fact restated precisely, not conflated with SUB's
own.** `EOR.L D3,D3`'s always-zero result and `SUB.L D3,D3`'s
always-zero result look identical on the surface but arise from
different underlying properties (bit-level XOR identity vs.
arithmetic subtraction identity) - stated separately in
`logical_eor_semantics.md` rather than assumed to be "the same fact
again."

## Sec 20.1 / 20.4 — unchanged

EOR.L Dn,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

EOR.B/W (including the `test_cpu_cmp.c` correction that Release will
need to make); ANDI/ORI/EORI; any memory-addressing form of EOR;
CMPM; odd-`pc` Address Error checking.
