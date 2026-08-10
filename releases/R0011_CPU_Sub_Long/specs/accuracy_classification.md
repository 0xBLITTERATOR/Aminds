# Technical Specification — Accuracy Classification
Release: R0011_CPU_Sub_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0010.

## Selected level: Functional Accuracy

Unchanged from R0003-R0010. R0011 reproduces SUB.L Dn,Dn's correct
documented *effect*, including its full, data-dependent CCR
computation — not real bus-cycle timing (unconfirmed, same posture as
every prior Release).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row is an internal decode extension - ADR-0006
stands (9th consecutive Release re-verifying `am_machine.c`/
`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — two genuinely new instruction-accuracy facts

**A discarded web-search claim, corrected before it could propagate**:
an initial search summarized SUB as leaving X unaffected - that is
CMP's behavior, not SUB's, caught via a direct-source cross-check.
Documented explicitly in `sub_semantics.md` per Manifest Sec 4.2, not
silently fixed and left unremarked - a future Release adding CMP must
not assume "SUB and CMP behave the same," and this record prevents
that.

**Different overflow/borrow formulas from ADD.L's, stated precisely,
not assumed to mirror**: C is a plain unsigned comparison (no 64-bit
widening needed, unlike ADD.L's carry); V's bit-trick omits the `~`
ADD.L's formula has. Both are hand-verified with a boundary matrix
distinct from ADD.L's own, proving the independence property holds
for subtraction too rather than assuming it transfers.

## Sec 20.1 / 20.4 — unchanged

SUB.L Dn,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

SUB.B/SUB.W; SUBA.L/SUBA.W; any memory-addressing form of SUB; SUBX;
CMP (correctly distinguished from SUB re: X, but not implemented this
Release); odd-`pc` Address Error checking.
