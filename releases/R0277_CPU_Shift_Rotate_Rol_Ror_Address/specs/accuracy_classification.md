# Technical Specification — Accuracy Classification
Release: R0277_CPU_Shift_Rotate_Rol_Ror_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0277 reproduces `ROL.W/ROR.W
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 14 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — fresh templates chosen deliberately over transformation, for a CCR-safety reason

R0276 transformed ASL's/ASR's own frozen source into LSL/LSR because
the two families share the same CCR-clear mask shape
(`V | C | X`), differing only in which flags get conditionally
re-set. ROL/ROR's own mask is structurally different: X is omitted
from the clear mask ENTIRELY, not merely left unset by a conditional.
A transformation script correct for R0276's own shape would not
automatically produce this correctly for ROL/ROR — it could easily
leave a stray `AM_CPU_SR_X` in the clear mask, silently reintroducing
Shift-family behavior into a Rotate-family handler. Rather than write
a bespoke, single-use transformation rule to handle this one
divergence, this Release generated fresh per-form templates that
reuse R0247's own already-proven `cpu->sr & ~(uint16_t)(AM_CPU_SR_V |
AM_CPU_SR_C)` mask verbatim — removing the risk by construction. This
is a deliberate, reasoned choice, not an oversight: the addressing
computation and read-modify-write shape were still directly modeled
on R0275's own established pattern; only the compute step and CCR
formula were written fresh, and cross-checked against ROL's/ROR's own
already-frozen Dn-only handlers rather than assumed to follow
automatically from the family's own shared rotate mechanics.

**Deliberately scoped to ROL/ROR alone**, mirroring R0247's own
Dn-form pairing precedent. ROXL/ROXR remains its own future Release —
its own X-consumed-as-an-input mechanic is structurally distinct
again (X is neither ignored, as in ROL/ROR, nor mirrored, as in ASL/
ASR/LSL/LSR, but actively CONSUMED as part of the rotate itself),
warranting its own dedicated derivation rather than reuse of either
this Release's own or R0276's own transformation approach.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ROXL/ROXR's own memory `<ea>` forms. ROL's/ROR's own `.B`/`.L`,
Dn-direct, An-direct, PC-relative, and immediate-source memory forms.
