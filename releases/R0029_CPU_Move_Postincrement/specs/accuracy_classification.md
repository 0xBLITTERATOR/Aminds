# Technical Specification — Accuracy Classification
Release: R0029_CPU_Move_Postincrement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0028.

## Selected level: Functional Accuracy

Unchanged from R0003-R0028. R0029 reproduces `MOVE.L (An)+,Dn`'s
correct documented *effect*, including its defining side effect (the
address register's own post-read increment) - not real bus-cycle
timing.

## Sec 20.2 — the highest-risk fact this Release introduces

The write-back correctness risk (`write_address_register`'s own
`reg == 7` handling) is this Release's own direct analogue of R0025's
own read-side risk, examined with the same weight: verified in BOTH
user mode and supervisor mode, not assumed to generalize from one.
Additionally, the ORDER of the read-then-increment sequence is this
Release's own genuinely new risk beyond R0025's own read-only shape -
a plausible, easy mistake (incrementing before reading, or reading
from the post-increment address) is explicitly guarded against by a
test using DISTINCT poison values at the pre- and post-increment
addresses, not merely checking the two facts (fetched value, new
register value) independently, since independent checks could each
individually pass under a reversed-order bug if the two addresses
happened to hold the same test value.

## Sec 20.2 — a real hardware fidelity gap, documented rather than
silently generalized

The A7 byte-size postincrement/predecrement exception (increment by 2,
not 1, to preserve stack pointer word-alignment) is a genuine,
well-documented MC68000 hardware behavior this Release does NOT yet
implement (this Release is `.L`-only, where the exception does not
apply). This is recorded explicitly in `move_pi_dn_semantics.md` as a
known, deliberate gap for the future `.B` Release to close correctly -
not something silently assumed to "just work" by extending this
Release's own uniform-4 logic to a narrower width later.

## Sec 20.2 — failure-path register-increment posture, a genuine
design choice

Real MC68000 hardware's own exact fault-time register state (does a
failed bus access still commit the address register's own increment?)
is a deeper hardware-fidelity question this project's Functional
Accuracy classification does not model. This Release's own choice -
no partial commit on failure, matching every prior handler-initiated
Memory access in this codebase - is stated explicitly as a design
choice consistent with existing precedent, not researched as
hardware-accurate fault behavior (which would require Cycle-Accurate
classification, out of scope).

## Sec 20.2 — non-collision with a sibling addressing-mode row,
proven directly

This Release is the first to add a SECOND source-mode row for the same
destination-mode/mnemonic combination that ALREADY has a real, frozen
sibling row (R0025's own mode-`010`). `test_move_l_pi_dn_does_not_
misdecode_plain_indirect_shape` proves the two rows coexist correctly
in the dispatch table's linear scan - the direct, concrete instance of
the general property ADR-0007's own dispatch design is supposed to
guarantee, verified here rather than merely assumed from the design.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 27th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

`MOVE.L (An)+,Dn`'s own Memory access continues through
`am_memory_read32`, ADR-0005's "CPU↔Memory only" scope unchanged. Sec
20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W (An)+,Dn (including the A7 byte-size exception); MOVE.L
Dn,(An)+; predecrement addressing; displacement, indexed, absolute,
and PC-relative addressing modes; JMP, JSR; odd-address checking;
cycle-accurate timing; hardware-accurate fault-time register state.
