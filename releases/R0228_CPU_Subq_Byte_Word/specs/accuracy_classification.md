# Technical Specification — Accuracy Classification
Release: R0228_CPU_Subq_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0227.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0228 reproduces SUBQ.B/W
#<data>,Dn's correct documented *effect*, including full,
data-dependent CCR computation at each narrow width.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuinely new instruction-accuracy facts

**The byte-width "SUBQ to An" adjacency is RESERVED/ILLEGAL, not a
real mnemonic** - re-derived from the Motorola PRM/Musashi source
rather than assumed from ADDQ.B's own R0226 finding (the underlying
fact is a property of the `An` register file, not specific to
addition vs. subtraction, but re-verified per this project's own
per-mnemonic discipline anyway).

**The "V and C never both set" structural fact (R0227) is
re-confirmed at byte and word width** - proven by two additional
dedicated boundary-sweep regression tests.

**A cross-file consequence caught by the full `verify` target, not
fully anticipated in advance**: this Release's new opcodes invalidated
misdecode regressions in TWO prior files (`test_cpu_subq.c` AND
`test_cpu_addq.c`), not one. Both corrected in place. Worth recording
as a concrete instance of Gate 4's own value beyond Gate 0's own
best-effort anticipation.

## Sec 20.1 / 20.4 — unchanged

SUBQ.B/W #<data>,Dn is register-only; the opcode fetch itself
continues through `am_memory_read16`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

SUBQ to An at either size; any memory-addressing form of SUBQ;
odd-`pc` Address Error checking.
