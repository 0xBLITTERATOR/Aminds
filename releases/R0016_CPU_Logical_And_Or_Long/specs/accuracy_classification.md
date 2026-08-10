# Technical Specification — Accuracy Classification
Release: R0016_CPU_Logical_And_Or_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0015.

## Selected level: Functional Accuracy

Unchanged from R0003-R0015. R0016 reproduces AND.L/OR.L Dn,Dn's
correct documented *effect* — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows are an internal decode extension -
ADR-0006 stands (14th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — a scope correction made explicit, and a real cross-file
finding recorded for a future Release

**EOR deliberately excluded, with the reasons stated precisely.**
Unlike a silent scope narrowing, this Release's own spec documents
exactly why EOR was evaluated and deferred: no forward form, reversed
source/destination register roles - a real, verified asymmetry, not
an assumption. Per Manifest Sec 4.2, this kind of "what's genuinely
different, not just what's similar" distinction is exactly what must
be stated precisely rather than smoothed over.

**A documentation imprecision in a frozen prior Release
(R0012) identified, not silently worked around.** `test_cpu_cmp.c`'s
regression test at opcode `0xB100` is labeled "CMPM's territory" but
is actually EOR.B Dn,Dn's real future opcode. The test's conclusion
remains correct; this Release records the precise correction for
whichever future Release implements EOR, rather than leaving the
imprecision to resurface as confusion later.

## Sec 20.1 / 20.4 — unchanged

Both instructions are register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

EOR (its own future Release); AND.B/W, OR.B/W; ANDI/ORI/EORI; any
memory-addressing form of AND/OR; MULU/MULS, DIVU/DIVS; odd-`pc`
Address Error checking.
