# Technical Specification — Accuracy Classification
Release: R0236_CPU_Addq_Subq_Displacement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0235.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0236 reproduces ADDQ.L/SUBQ.L
`#<data>,(d16,An)`'s correct documented *effect*, including the
sign-extended displacement, the extension-word read as a distinct
fallible operation, and full CCR computation.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuinely new instruction-accuracy facts

**The extension-word-first ordering** — re-derived from direct
inspection of EOR's own R0217 handler rather than assumed by analogy
to any prior ADDQ/SUBQ mechanism, none of which read an extension
word at all. A dedicated test proves an extension-word read failure
leaves `cpu` completely unchanged, with `pc` not advanced — the first
time this specific failure mode exists for ADDQ/SUBQ.

**Sign-extension of the displacement, proven by direction of effect,
not just numeric result** — a dedicated test uses a negative
displacement (`0xFFFC` = -4) and confirms the effective address is
computed by SUBTRACTING from the base, not merely checking that some
arithmetic occurred.

**No auto-modify at all** — a dedicated test confirms the address
register itself is bit-for-bit unchanged after execution, positively
distinguishing Displacement from every prior mechanism (Postincrement,
Predecrement) that DOES modify its own address register.

**Non-collision with Predecrement, proven by direction of side
effect, not just result value** — the dedicated regression confirms
the Predecrement shape DECREMENTS (not leaves unchanged) its own An,
positively distinguishing which handler ran.

## Sec 20.1 / 20.4 — unchanged

ADDQ.L/SUBQ.L `#<data>,(d16,An)` reads and writes through
`am_memory_read16`/`am_memory_read32`/`am_memory_write32`, ADR-0005's
"CPU↔Memory only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism; every other addressing-mode
mechanism; PC-relative and Immediate forms; odd-`pc` Address Error
checking.
