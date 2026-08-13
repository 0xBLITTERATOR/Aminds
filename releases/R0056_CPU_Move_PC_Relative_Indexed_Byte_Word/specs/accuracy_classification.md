# Technical Specification — Accuracy Classification
Release: R0056_CPU_Move_PC_Relative_Indexed_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0055.

## Selected level: Functional Accuracy

Unchanged from R0003-R0055. R0056 reproduces `MOVE.B/W
(d8,PC,Xn),Dn`'s correct documented *effect* at both byte and word
sizes — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes PC-relative Indexed addressing's own ENTIRE addressing-mode
coverage — all three MOVE sizes, permanently read-only. This is the
SECOND mechanism in the project to reach "complete" without ever
having a write direction, a direct consequence of R0055's own
confirmed structural finding.

## Sec 20.2 — the project's first nine-sibling non-collision proof
against the byte/word-READ sibling set

This Release's own non-collision proof checks against EIGHT prior
rows: the five byte/word-READ mode-010-through-110 rows, plus
Absolute Short's (R0047), Absolute Long's (R0051), AND PC-relative
Displacement's (R0054) own real byte/word-read rows — a DIFFERENT set
than R0055's own `.L`-read nine-sibling proof.

## Sec 20.2 — re-confirmed, not assumed, that no new mechanism is
needed

Checked the actual facts for PC-relative Indexed specifically
(am_memory_read8/read16 already exist; the mixed A7-aliasing case is
size-independent) rather than pattern-matching R0054's own "no new
mechanism" conclusion, reached for a DIFFERENT mechanism (PC-relative
Displacement, no index register at all).

## Sec 20.2 — A7-as-index re-confirmed at narrower widths

Re-run fresh at byte and word size via dedicated tests in both
privilege modes, not assumed to transfer from R0055's own `.L`-size
finding merely because the underlying decode logic is unchanged.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 51st consecutive Release). Memory access
continues through `am_memory_read8`/`read16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Immediate addressing (mode 111/100, the tenth and final MOVE
addressing-mode sub-form); JMP, JSR; every non-MOVE instruction
family's own addressing-mode support; odd-address checking;
cycle-accurate timing.
