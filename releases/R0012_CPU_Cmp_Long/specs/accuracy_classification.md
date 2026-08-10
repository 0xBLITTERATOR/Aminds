# Technical Specification — Accuracy Classification
Release: R0012_CPU_Cmp_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0011.

## Selected level: Functional Accuracy

Unchanged from R0003-R0011. R0012 reproduces CMP.L Dn,Dn's correct
documented *effect*, including its full CCR computation — not real
bus-cycle timing (unconfirmed, same posture as every prior Release).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row is an internal decode extension - ADR-0006
stands (10th consecutive Release re-verifying `am_machine.c`/
`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — a genuinely new instruction-accuracy fact

**A handler that computes a result and never stores it, for the first
time.** Every prior instruction (back to MOVEQ, R0005) wrote to at
least one register. CMP.L Dn,Dn writes to none — a data-flow shape
this project has never exercised, documented in `cmp_semantics.md` and
given the most prominent tests in `test_cpu_cmp.c` (register-
unchanged assertions come before the flag assertions, not after).

**Two distinct non-hazard reasons, stated separately** (CMPA's
different-opmode argument, mirroring ADD/SUB; CMPM's addressing-mode-
restriction argument, structurally different and stronger) — see
`cmp_semantics.md`.

**V/C formulas reused verbatim from SUB.L, independently re-verified**
rather than trusted by inheritance — the one genuine difference (X not
affected) is the reason this Release exists at all, per R0011's own
Section 15.

## Sec 20.1 / 20.4 — unchanged

CMP.L Dn,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

CMP.B/CMP.W; CMPA.L/CMPA.W; CMPM; CMPI; any memory-addressing form of
CMP; odd-`pc` Address Error checking.
