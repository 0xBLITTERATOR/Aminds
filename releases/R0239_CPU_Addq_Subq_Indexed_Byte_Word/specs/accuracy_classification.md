# Technical Specification — Accuracy Classification
Release: R0239_CPU_Addq_Subq_Indexed_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0238.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0239 reproduces ADDQ.B/W's/
SUBQ.B/W's `#<data>,(d8,An,Xn)` correct documented *effect*, including
the confirmed absence of an A7 byte-width exception in either register
role.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely completed instruction-accuracy surface

**Indexed is now CLOSED entirely for both ADDQ and SUBQ, at all three
sizes** — the fifth of ADDQ's/SUBQ's own seven expected `<ea>`
mechanisms to reach full closure.

**NO A7 byte-width exception, re-confirmed in BOTH register roles** —
matching Displacement's own R0237 finding rather than Postincrement's
R0233 or Predecrement's R0235 finding. Four dedicated tests (base/
user, base/supervisor, index/user, index/supervisor) prove the address
register is bit-for-bit unchanged after execution at byte width,
whichever role A7 occupies.

**The address-register-as-index proof re-confirmed at byte width** —
extending R0238's own `.L`-size proof that A3 (not just a data
register) correctly serves as the index.

**Zero test-authoring bugs, continuing R0235's own, R0236's own,
R0237's own, and R0238's own proactive application of R0234's
lesson** — every test address in this Release was chosen from a
pre-planned, strictly separated opcode+extension-word/data range
before any test was written.

## Sec 20.1 / 20.4 — unchanged

ADDQ.B/W's/SUBQ.B/W's `#<data>,(d8,An,Xn)` reads and writes through
`am_memory_read16`/`read8`/`write8`/`write16`, ADR-0005's "CPU↔Memory
only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other addressing-mode mechanism (Absolute Short, Absolute
Long); PC-relative and Immediate forms; odd-`pc` Address Error
checking.
