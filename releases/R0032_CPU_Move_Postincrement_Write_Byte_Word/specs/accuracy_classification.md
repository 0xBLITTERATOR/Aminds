# Technical Specification — Accuracy Classification
Release: R0032_CPU_Move_Postincrement_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0031.

## Selected level: Functional Accuracy

Unchanged from R0003-R0031. R0032 reproduces `MOVE.B Dn,(An)+`'s and
`MOVE.W Dn,(An)+`'s correct documented *effect*, including the A7
byte-size exception on write-back - not real bus-cycle timing.

## Sec 20.2 — reused correctness-critical helper, not a new one

`postincrement_byte_amount` (R0031) is reused unchanged from a new
call site. The risk examined explicitly: reusing a helper originally
written for a SOURCE-side call (`handle_move_b_pi_dn`) at a
DESTINATION-side call site (`handle_move_b_dn_pi`) could plausibly go
wrong if the helper had silently assumed something about its caller's
own context beyond the plain register index it takes as a parameter.
It does not - `postincrement_byte_amount(reg)` is a pure function of
`reg` alone - and this Release's own test suite reconfirms the
A7-only, byte-only scoping via the same contrast-based test design
R0031 established, now applied to the write-back side.

## Sec 20.2 — write-failure atomicity AND non-increment-on-failure,
reapplied jointly

The same dual requirement R0030 first established (full `memcmp` on
both `cpu` and `memory`, with the address register confirmed un-
incremented) is reapplied here at both byte and word widths.

## Sec 20.2 — non-collision with a sibling addressing-mode row,
reapplied

The same property R0030 and R0031 each proved for their own
directions is reapplied here: `test_move_b_dn_pi_does_not_misdecode_
plain_indirect_shape` and its word sibling confirm R0028's own real
opcodes are unaffected by this Release's own new rows.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 30th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

Memory access continues through the already-existing
`am_memory_write8`/`write16`, both still governed by ADR-0005's
"CPU↔Memory only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Predecrement addressing (its own, different A7 decrement exception);
displacement, indexed, absolute, and PC-relative addressing modes;
JMP, JSR; odd-address checking; cycle-accurate timing.
