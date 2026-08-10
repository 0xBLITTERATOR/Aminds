# Technical Specification — Accuracy Classification
Release: R0013_CPU_Add_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0012.

## Selected level: Functional Accuracy

Unchanged from R0003-R0012. R0013 reproduces ADD.B/W Dn,Dn's correct
documented *effect*, including full, width-correct CCR computation —
not real bus-cycle timing (unconfirmed, same posture as every prior
Release).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows are an internal decode extension -
ADR-0006 stands (11th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — a genuinely new instruction-accuracy fact, plus a
documented planned correction

**Carry/overflow computed narrower than 32 bits, for the first time.**
Every prior V/C computation (ADD.L, SUB.L, CMP.L) operated on full
32-bit values. ADD.B/W compute both at their own width - a real
combination of three previously-separate idioms, documented precisely
in `add_semantics_bw.md` rather than assumed to "just work" by
analogy.

**Two R0010 tests are corrected, not silently changed.** Their
premise (that `0xD000`/`0xD040` are unimplemented) becomes false this
Release; both are updated in place, following the exact precedent
`test_cpu_swap.c` set in R0007 for EXT's opcodes - named explicitly in
this Release's own docs so the pattern is recognized, not mistaken for
an accidental regression.

## Sec 20.1 / 20.4 — unchanged

Both instructions are register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

SUB.B/W, CMP.B/W; ADDA.W (ADDA.B doesn't exist); ADDX; any
memory-addressing form of ADD; odd-`pc` Address Error checking.
