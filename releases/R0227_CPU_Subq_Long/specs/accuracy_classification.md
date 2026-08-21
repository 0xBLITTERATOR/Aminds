# Technical Specification — Accuracy Classification
Release: R0227_CPU_Subq_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0226.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0227 reproduces SUBQ.L
#<data>,Dn's correct documented *effect*, including its full,
data-dependent CCR computation — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row is an internal decode extension — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuinely new instruction-accuracy facts

**The operand order (`Dn - data -> Dn`) was explicitly re-verified
against the Musashi source, not assumed by analogy with ADDQ's own
commutative operation** — subtraction has a real operand-order
question addition does not.

**A genuinely new, symmetric CCR structural fact: V and C can never
both be set by SUBQ.L**, re-derived (not merely assumed to mirror
R0225's own ADDQ.L finding) from SUBQ's own overflow/borrow formulas,
and proven by a dedicated boundary-sweep regression test at the
opposite boundary (very-negative destination, rather than ADDQ's
near-maximum-positive destination).

**A real Gate-4-caught regression, corrected via the established
planned-correction pattern**: `test_cpu_addq.c`'s own
`OPCODE_SUBQ_L_SHAPE` misdecode regression became invalidated by this
Release's own new real opcode, exactly as R0013's own correction to
`test_cpu_add.c` was invalidated by ADD.B/W becoming real. Updated in
place, not silently left inconsistent.

## Sec 20.1 / 20.4 — unchanged

SUBQ.L #<data>,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

SUBQ.B/SUBQ.W; SUBQ to An; any memory-addressing form of SUBQ;
odd-`pc` Address Error checking.
