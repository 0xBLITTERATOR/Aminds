# Technical Specification — Accuracy Classification
Release: R0238_CPU_Addq_Subq_Indexed

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0237.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0238 reproduces ADDQ.L/SUBQ.L
`#<data>,(d8,An,Xn)`'s correct documented *effect*, including correct
index-register selection, index-size sign-extension, and the 8-bit
displacement.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuinely new instruction-accuracy facts

**The brief extension word's own three-field layout**, re-derived from
direct inspection of EOR's own R0219 handler rather than assumed to
resemble Displacement's own simpler single-field extension word. A
dedicated test proves an address REGISTER (not just a data register)
can serve as the index, positively distinguishing the register-file
selector bit's own effect.

**Both registers proven unchanged, not just one** — a dedicated test
confirms BOTH the base register AND the index register are completely
unchanged after execution, extending Displacement's own single-
register proof to Indexed's own two-register shape.

**A7 in either role, proven separately** — four dedicated tests (base/
user, base/supervisor, index/user, index/supervisor) confirm A7
aliases correctly to usp/ssp whether it appears as the base register
or the index register, a genuinely new combinatorial surface no prior
mechanism exercised (every prior mechanism had only one register that
could be A7).

**The fallible-operation count re-confirmed to stay at three**, not
assumed to grow despite the extension word's own greater internal
complexity — the additional decoding is register/immediate arithmetic,
never a Memory access.

**Non-collision with Displacement, proven by decode routing, not just
result value** — the dedicated regression confirms the Displacement
shape still decodes through its own handler.

## Sec 20.1 / 20.4 — unchanged

ADDQ.L/SUBQ.L `#<data>,(d8,An,Xn)` reads and writes through
`am_memory_read16`/`am_memory_read32`/`am_memory_write32`, ADR-0005's
"CPU↔Memory only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism; every other addressing-mode
mechanism; PC-relative and Immediate forms; odd-`pc` Address Error
checking.
