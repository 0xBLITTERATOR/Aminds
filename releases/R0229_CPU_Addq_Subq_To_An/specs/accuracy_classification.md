# Technical Specification — Accuracy Classification
Release: R0229_CPU_Addq_Subq_To_An

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0228.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0229 reproduces ADDQ/SUBQ
`#<data>,An`'s correct documented *effect* — including the genuinely
new "zero CCR effect" behavior — not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuinely new instruction-accuracy facts

**This project's first-ever completely flag-untouched instruction** -
a real, load-bearing accuracy fact: getting this wrong (e.g.
accidentally computing N/Z as most handlers do) would silently corrupt
the CCR on every future program using ADDQ/SUBQ against an address
register, a class of bug that would be invisible until some later
conditional branch made the wrong decision. Proven by dedicated tests
using starting values chosen specifically to trip N/Z/V/C/X if the CCR
were mistakenly touched.

**The full-32-bit-update fact, re-derived from the Musashi source
rather than assumed from ADDA's own (still unimplemented) behavior** -
confirmed the size field does not restrict which bits of An are
touched, a genuinely different shape from every Dn-destination
handler in this project.

**A cross-file proactive check performed BEFORE any code was written**,
directly applying R0228's own documented lesson (search by opcode
CONCEPT, not hex literal) - found and fixed all four affected
misdecode-regression tests as part of this Release's own initial
implementation, rather than as a later Gate-4 surprise.

## Sec 20.1 / 20.4 — unchanged

ADDQ/SUBQ `#<data>,An` is register-only; the opcode fetch itself
continues through `am_memory_read16`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ADDQ.B/SUBQ.B to An; MOVEA/ADDA/SUBA; any memory-addressing form of
ADDQ/SUBQ; odd-`pc` Address Error checking.
