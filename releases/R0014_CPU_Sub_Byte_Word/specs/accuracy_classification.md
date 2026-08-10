# Technical Specification — Accuracy Classification
Release: R0014_CPU_Sub_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0013.

## Selected level: Functional Accuracy

Unchanged from R0003-R0013. R0014 reproduces SUB.B/W Dn,Dn's correct
documented *effect*, including full, width-correct CCR computation —
not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows are an internal decode extension -
ADR-0006 stands (12th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — a genuinely new fact, plus a documented planned
correction, both direct mirrors of R0013's own

**Carry/overflow computed at byte/word width using SUB.L's own
formulas** (not ADD's) - documented precisely rather than assumed to
"just work" by analogy from R0013.

**Two R0011 tests are corrected, not silently changed** - the same
category R0013 established (a planned, Gate-0-anticipated correction
to this Release's own mnemonic's own prior test file, distinct from
both R0007's unplanned correction and R0009's pure addition). The new
assertion is notably clean: `SUB.B/W D0,D0` is always exactly zero,
regardless of D0's value - a sharper, more mechanically obvious result
than ADD.B/W's self-doubling case.

## Sec 20.1 / 20.4 — unchanged

Both instructions are register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

CMP.B/W; SUBA.W (SUBA.B doesn't exist); SUBX; any memory-addressing
form of SUB; odd-`pc` Address Error checking.
