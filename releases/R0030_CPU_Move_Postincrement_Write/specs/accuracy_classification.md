# Technical Specification — Accuracy Classification
Release: R0030_CPU_Move_Postincrement_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0029.

## Selected level: Functional Accuracy

Unchanged from R0003-R0029. R0030 reproduces `MOVE.L Dn,(An)+`'s
correct documented *effect*, including its defining side effect (the
address register's own post-write increment) - not real bus-cycle
timing.

## Sec 20.2 — no new correctness-critical mechanism this Release

Confirmed explicitly (see `specs/move_dn_pi_semantics.md`): this
Release combines R0026's own write-path discipline and R0029's own
`write_address_register` helper, both already independently verified,
with no new mechanism of its own. This mirrors R0028's own "no new
mechanism" finding for the plain-indirect matrix's own final
combination - the second time in this addressing-mode work that a
Release's own highest-value contribution is confirming a combination
works correctly, rather than introducing new machinery.

## Sec 20.2 — write-failure atomicity AND non-increment-on-failure,
jointly verified for the first time

R0026 established write-failure atomicity (full `memcmp` on `cpu` and
`memory`). R0029 established non-increment-on-failure (the address
register untouched when a read fails). This Release is the first to
require BOTH properties simultaneously on the SAME failure path (a
failed write must leave `memory` untouched AND leave the address
register un-incremented) - `test_move_l_dn_pi_write_failure_leaves_
cpu_and_memory_completely_unchanged` verifies both via full `memcmp`
on both structures, not two separate narrower checks.

## Sec 20.2 — non-collision with a sibling addressing-mode row,
reapplied

The same property R0029 first proved for the read direction
(`test_move_l_pi_dn_does_not_misdecode_plain_indirect_shape`) is
reapplied here for the write direction
(`test_move_l_dn_pi_does_not_misdecode_plain_indirect_shape`),
confirming R0026's own real opcode is unaffected by this Release's own
new row.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 28th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

`MOVE.L Dn,(An)+`'s own Memory access continues through the already-
existing `am_memory_write32`, still governed by ADR-0005's "CPU↔Memory
only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W (An)+,Dn / Dn,(An)+ (including the A7 byte-size exception);
predecrement addressing; displacement, indexed, absolute, and
PC-relative addressing modes; JMP, JSR; odd-address checking;
cycle-accurate timing.
