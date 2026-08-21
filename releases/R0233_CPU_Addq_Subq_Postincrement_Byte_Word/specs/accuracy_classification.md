# Technical Specification — Accuracy Classification
Release: R0233_CPU_Addq_Subq_Postincrement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0232.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0233 reproduces ADDQ.B/W's/
SUBQ.B/W's `#<data>,(An)+` correct documented *effect*, including the
A7 byte-width postincrement exception.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely completed instruction-accuracy surface

**Postincrement is now CLOSED entirely for both ADDQ and SUBQ, at all
three sizes** — the second of ADDQ's/SUBQ's own seven expected `<ea>`
mechanisms to reach full closure.

**A7's own postincrement-by-2 byte-width exception, observable for the
first time in ADDQ's/SUBQ's own history** — re-derived by direct
inspection of `handle_eor_b_dn_pi`'s own R0214 usage of
`postincrement_byte_amount`, not assumed to apply merely because the
helper already exists in the codebase. Proven, not merely asserted, by
dedicated tests confirming both the A3-advances-by-1 case and the
A7-advances-by-2 case, in both privilege modes.

## Sec 20.1 / 20.4 — unchanged

ADDQ.B/W's/SUBQ.B/W's `#<data>,(An)+` reads and writes through
`am_memory_read8`/`read16`/`write8`/`write16`, ADR-0005's "CPU↔Memory
only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other addressing-mode mechanism; PC-relative and Immediate
forms; odd-`pc` Address Error checking.
