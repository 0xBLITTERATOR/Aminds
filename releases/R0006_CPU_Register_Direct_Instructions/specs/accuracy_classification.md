# Technical Specification — Accuracy Classification
Release: R0006_CPU_Register_Direct_Instructions

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0005.

## Selected level: Functional Accuracy

Unchanged from R0003-R0005. R0006 reproduces CLR.L/NOT.L/SWAP's
correct documented *effect* (register value, CCR bits, PC advance) —
not real bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The three new table rows and handlers are an internal decode
extension, not a timing or scheduling change — ADR-0006 stands,
`am_machine.c`/`am_machine.h` git diff verified empty for R0006 too.

## Sec 20.2 — a new distinction: fixed vs. data-dependent flags

R0005 (MOVEQ) and this Release's NOT.L/SWAP all have genuinely
data-dependent N/Z outcomes. **CLR.L is the first instruction in this
project whose CCR outcome is architecturally fixed** — N=0, Z=1,
always, regardless of input (see `clr_semantics.md`). Sec 20.2's
"status register effects must be preserved" requires getting this
distinction right, not just reusing the same `set_nz_flags` call
mechanically: `clr_semantics.md` and `test_cpu_clr.c`'s
`test_clr_l_n_is_always_clear_and_z_is_always_set` (run against
several distinct prior register values) make this fixed-vs-
data-dependent property explicit and tested, not merely implied by
code-path reuse.

## Sec 20.1 / 20.4 — unchanged

All three instructions are register-only; the opcode fetch itself
continues through `am_memory_read16`, ADR-0005's "CPU↔Memory only"
scope unchanged (no new caller of Memory is introduced — none of the
three new handlers touch `memory` at all). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

EXT.W/EXT.L; CLR.B/W, NOT.B/W and the partial-register-access
mechanism they'd require; any memory-addressing-mode instruction; CLR's
real memory-destination phantom-read bus-cycle nuance; `AM_CPU_SR_X`;
odd-`pc` Address Error checking.
