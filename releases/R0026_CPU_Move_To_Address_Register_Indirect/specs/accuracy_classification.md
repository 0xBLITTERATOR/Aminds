# Technical Specification — Accuracy Classification
Release: R0026_CPU_Move_To_Address_Register_Indirect

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0025.

## Selected level: Functional Accuracy

Unchanged from R0003-R0025. R0026 reproduces `MOVE.L Dn,(An)`'s
correct documented *effect* — not real bus-cycle timing (a memory-
destined MOVE takes real, different cycle counts than a register-only
one on physical hardware; not yet modeled).

## Sec 20.2 — the highest-risk fact this Release introduces

`am_memory_write32`'s own bounds-check-before-any-byte-write atomicity
is the property this Release depends on most directly: if that
guarantee did not hold, a failed `MOVE.L Dn,(An)` could leave a
partially-written 32-bit value in Memory while returning an error,
silently corrupting Memory state a caller would reasonably assume was
untouched on failure. This was not assumed from the fact that the
write-failure test passes — `am_memory_write32`'s own source
(`src/machine/am_memory.c`) was read directly during Gate 4 to confirm
the bounds check happens before the first byte write, the same
"don't just trust that it compiles and passes" discipline R0025's own
`read_address_register` array-bounds verification applied to a
different property.

## Sec 20.2 — reused correctness boundary, not a new one

`read_address_register`'s own A7-aliasing correctness (R0025) is
reused unchanged here on the destination side. This Release does not
introduce a new correctness-critical helper; it introduces a new
CALLER of an already-verified one, and re-verifies the specific reuse
(both user-mode and supervisor-mode destination A7 selection) rather
than assuming the source-side tests already cover it.

## Sec 20.2 — the "no side effect on An" fact, reused

Identical fact and identical test discipline to R0025's own
`test_move_l_ai_leaves_address_register_unchanged`, restated for the
write side (`test_move_l_dn_ai_leaves_address_register_unchanged`).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 24th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff). This Release's own
Memory write is architecturally identical to R0022's own `BSR` write —
no new facts about ADR-0005's own boundary beyond what that Release
already established.

## Sec 20.1 / 20.4 — unchanged

`MOVE.L Dn,(An)`'s own Memory access continues through
`am_memory_write32`, ADR-0005's "CPU↔Memory only" scope unchanged. Sec
20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W Dn,(An); MOVE.L (An),(An); MOVE.L Dn,An; postincrement,
predecrement, displacement, indexed, absolute, and PC-relative
addressing modes; JMP, JSR; odd-address checking; cycle-accurate
timing.
