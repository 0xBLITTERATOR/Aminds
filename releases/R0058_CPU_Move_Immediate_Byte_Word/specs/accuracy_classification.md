# Technical Specification — Accuracy Classification
Release: R0058_CPU_Move_Immediate_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0057.

## Selected level: Functional Accuracy

Unchanged from R0003-R0057. R0058 reproduces `MOVE.B/W #imm,Dn`'s
correct documented *effect* at both byte and word sizes — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes MOVE's own ENTIRE addressing-mode surface — all TEN
mechanisms, at every size each supports, for the first time in the
milestone's history. Satisfies the EXPLICIT SEQUENCING DECISION's own
precondition (in effect since R0044's own freeze).

## Sec 20.2 — the one genuinely new fact this byte-sized wave
introduces

Unlike every recent mode-111 sub-form's own byte/word wave (R0047/
R0051/R0054/R0056, all of which introduced nothing new), this Release
DOES introduce a genuinely new mechanism-specific fact: the byte
immediate is read via `am_memory_read16` (a full 16-bit word) and
masked to its own low byte, per Musashi's own `m68ki_read_imm_8` —
not via `am_memory_read8` at an effective address, the pattern every
other byte-sized MOVE handler follows.

## Sec 20.2 — the project's FINAL non-collision proof for MOVE

Checked against NINE prior byte/word-READ sibling rows — the last
non-collision proof MOVE's own addressing-mode surface will ever
require.

## Sec 20.2 — A7 aliasing and single-fallible-operation shape,
re-confirmed at these sizes

Both properties established at R0057's own `.L` size are re-confirmed
fresh here, not assumed to transfer merely because the underlying
mechanism is unchanged.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 53rd consecutive Release). Memory access
continues through `am_memory_read16`, already existing since R0004.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every non-MOVE instruction family's own addressing-mode support — the
milestone's own next phase; JMP, JSR; odd-address checking;
cycle-accurate timing.
