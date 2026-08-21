# Technical Specification — Accuracy Classification
Release: R0235_CPU_Addq_Subq_Predecrement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0234.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0235 reproduces ADDQ.B/W's/
SUBQ.B/W's `#<data>,-(An)` correct documented *effect*, including the
A7 byte-width predecrement exception.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely completed instruction-accuracy surface

**Predecrement is now CLOSED entirely for both ADDQ and SUBQ, at all
three sizes** — the third of ADDQ's/SUBQ's own seven expected `<ea>`
mechanisms to reach full closure.

**A7's own predecrement-by-2 byte-width exception, observable for the
first time in ADDQ's/SUBQ's own history** — re-derived by direct
inspection of `handle_eor_b_dn_pd`'s own R0216 usage of
`predecrement_byte_amount`, not assumed merely because R0233's own
postincrement-by-2 exception already confirmed the general pattern
for these two mnemonics. Proven by dedicated tests confirming both the
A3-decrements-by-1 case and the A7-decrements-by-2 case, in both
privilege modes.

**Zero test-authoring bugs, the R0234 lesson applied proactively
rather than rediscovered** — every test address in this Release was
chosen from a pre-planned, strictly separated address range before any
test was written, directly preventing the class of bug R0234 caught
reactively.

## Sec 20.1 / 20.4 — unchanged

ADDQ.B/W's/SUBQ.B/W's `#<data>,-(An)` reads and writes through
`am_memory_read8`/`read16`/`write8`/`write16`, ADR-0005's "CPU↔Memory
only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other addressing-mode mechanism; PC-relative and Immediate
forms; odd-`pc` Address Error checking.
