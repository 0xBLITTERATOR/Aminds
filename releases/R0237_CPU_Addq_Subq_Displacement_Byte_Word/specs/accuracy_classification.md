# Technical Specification — Accuracy Classification
Release: R0237_CPU_Addq_Subq_Displacement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0236.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0237 reproduces ADDQ.B/W's/
SUBQ.B/W's `#<data>,(d16,An)` correct documented *effect*, including
the sign-extended displacement at narrow widths and the confirmed
absence of an A7 byte-width exception.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely completed instruction-accuracy surface

**Displacement is now CLOSED entirely for both ADDQ and SUBQ, at all
three sizes** — the fourth of ADDQ's/SUBQ's own seven expected `<ea>`
mechanisms to reach full closure.

**NO A7 byte-width exception, re-confirmed rather than assumed — a
genuinely different outcome from R0233's own Postincrement finding and
R0235's own Predecrement finding, both of which DID discover an A7
exception at their own byte/word wave.** A dedicated test at byte
width proves the address register is bit-for-bit unchanged after
execution, exercised in both privilege modes for A7 specifically -
the absence of an exception here is itself a confirmed fact, not
merely an omitted test.

**Zero test-authoring bugs, continuing R0235's own and R0236's own
proactive application of R0234's lesson** — every test address in
this Release was chosen from a pre-planned, strictly separated
opcode+extension-word/data range before any test was written.

## Sec 20.1 / 20.4 — unchanged

ADDQ.B/W's/SUBQ.B/W's `#<data>,(d16,An)` reads and writes through
`am_memory_read16`/`read8`/`write8`/`write16`, ADR-0005's "CPU↔Memory
only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other addressing-mode mechanism (Indexed, Absolute Short,
Absolute Long); PC-relative and Immediate forms; odd-`pc` Address
Error checking.
