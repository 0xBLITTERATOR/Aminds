# Technical Specification — Accuracy Classification
Release: R0231_CPU_Addq_Subq_Address_Register_Indirect_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0230.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0231 reproduces ADDQ.B/W's/
SUBQ.B/W's `#<data>,(An)` correct documented *effect*, including full,
data-dependent CCR computation at each narrow width.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely completed instruction-accuracy surface

**Address Register Indirect is now CLOSED entirely for both ADDQ and
SUBQ, at all three sizes** — the first of ADDQ's/SUBQ's own seven
expected `<ea>` mechanisms to reach full closure. No genuinely new
structural fact this Release (combines two already-proven idioms:
R0230's own `<ea>` shape, R0226's/R0228's own byte/word CCR idiom),
consistent with the pattern every prior mnemonic's own byte/word wave
followed.

**Proactive cross-file check found zero collisions this time** —
worth recording as a data point that the proactive-check discipline
doesn't always find something to fix; it is a genuine check, not
theater, and an empty result is itself informative (this mechanism's
own byte/word opcode values were never speculatively referenced
elsewhere).

## Sec 20.1 / 20.4 — unchanged

ADDQ.B/W's/SUBQ.B/W's `#<data>,(An)` reads and writes through
`am_memory_read8`/`read16`/`write8`/`write16`, ADR-0005's "CPU↔Memory
only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other addressing-mode mechanism; PC-relative and Immediate
forms; odd-`pc` Address Error checking.
