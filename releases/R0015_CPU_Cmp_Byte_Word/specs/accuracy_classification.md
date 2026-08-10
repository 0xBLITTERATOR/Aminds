# Technical Specification — Accuracy Classification
Release: R0015_CPU_Cmp_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0014.

## Selected level: Functional Accuracy

Unchanged from R0003-R0014. R0015 reproduces CMP.B/W Dn,Dn's correct
documented *effect*, including full, width-correct CCR computation and
the never-stores/X-unaffected properties — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows are an internal decode extension -
ADR-0006 stands (13th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — a genuinely new fact, plus the third occurrence of a
documented planned correction

**A four-idiom combination** - one more than R0013/R0014's three,
since CMP's partial-width idiom needs only a read, never a
masked-preserve store - documented precisely rather than assumed.

**Two R0012 tests are corrected, not silently changed** - the third
occurrence of this exact category (after R0013/ADD.B-W and R0014/
SUB.B-W). The new assertion here is the sharpest of the three: CMP.B/W
D0,D0 sets Z and modifies absolutely nothing, not even a computed
value the way SUB's always-zero case still involved a write.

**X-unaffected re-verified at narrow width, not assumed** - CMP.L's
own defining distinction from SUB (X never mirrors C) is retested at
both byte and word width with both starting states (set/clear), the
same rigor R0012 applied at 32 bits.

## Sec 20.1 / 20.4 — unchanged

Both instructions are register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

CMPA.B (doesn't exist)/CMPA.W; CMPM; CMPI; any memory-addressing form
of CMP; odd-`pc` Address Error checking. With this Release, ADD, SUB,
and CMP Dn,Dn are all complete at all three sizes.
