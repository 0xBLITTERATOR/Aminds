# Technical Specification — Accuracy Classification
Release: R0025_CPU_Move_Address_Register_Indirect

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0024.

## Selected level: Functional Accuracy

Unchanged from R0003-R0024. R0025 reproduces `MOVE.L (An),Dn`'s
correct documented *effect* — not real bus-cycle timing (a memory-
sourced MOVE takes real, different cycle counts than a register-only
one on physical hardware; not yet modeled).

## Sec 20.2 — the highest-risk fact this Release introduces

`cpu->a[]` holding only seven entries (A0-A6), with A7 resolved
separately via `am_cpu_get_a7`, creates a genuine out-of-bounds-access
risk for any instruction whose own opcode field can select register 7
for indirect addressing. This Release is the FIRST to face that risk
directly (every prior instruction using An register fields - BSR,
RTS - always resolved A7 through the established accessor, never
through an opcode-decoded, arbitrary register index). The
`read_address_register` helper is the correctness boundary this
Release establishes; both user-mode and supervisor-mode A7 selection
are independently verified, not assumed to generalize from testing
only one - the same discipline this project has applied to every
prior binary-choice risk (e.g. R0022's own BSR/RTS user/supervisor
tests).

## Sec 20.2 — the "no side effect on An" fact is deliberately proven,
not merely undocumented

Plain Address Register Indirect addressing is the ONLY one of the
five register-indirect addressing modes with literally no side effect
on the register - postincrement, predecrement, and (for some
instructions) other forms all modify An as part of their own effect.
Getting this Release's own "no side effect" fact wrong (e.g.
accidentally incrementing An out of habit, copying logic from a
not-yet-written postincrement handler) would be a believable, easy
mistake given how closely related the future addressing modes are.
`test_move_l_ai_leaves_address_register_unchanged` exists specifically
to catch that class of mistake before any sibling addressing mode
exists to be confused with.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 23rd consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff). This Release's own
Memory read is architecturally identical to R0020's and R0022's own
handler-initiated Memory access - no new facts about ADR-0005's own
boundary beyond what those Releases already established.

## Sec 20.1 / 20.4 — unchanged

`MOVE.L (An),Dn`'s own Memory access continues through
`am_memory_read32`, ADR-0005's "CPU↔Memory only" scope unchanged. Sec
20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W (An),Dn; MOVE.L Dn,(An); MOVE.L An,Dn; postincrement,
predecrement, displacement, indexed, absolute, and PC-relative
addressing modes; JMP, JSR; odd-address checking; cycle-accurate
timing.
