# Technical Specification — Accuracy Classification
Release: R0054_CPU_Move_PC_Relative_Displacement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0053.

## Selected level: Functional Accuracy

Unchanged from R0003-R0053. R0054 reproduces `MOVE.B/W (d16,PC),Dn`'s
correct documented *effect* at both byte and word sizes — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes PC-relative Displacement addressing's own ENTIRE
addressing-mode coverage — all three MOVE sizes, permanently
read-only. This is the first mechanism in the project to reach
"complete" without ever having a write direction, a direct consequence
of R0053's own confirmed structural finding.

## Sec 20.2 — the project's first eight-sibling non-collision proof
against the byte/word-READ sibling set

This Release's own non-collision proof checks against SEVEN prior
rows: the five byte/word-READ mode-010-through-110 rows, plus
Absolute Short's (R0047) AND Absolute Long's (R0051) own real byte/
word-read rows — a DIFFERENT set than R0053's own `.L`-read
eight-sibling proof.

## Sec 20.2 — re-confirmed, not assumed, that no new mechanism is
needed

Checked the actual facts for PC-relative Displacement specifically
(am_memory_read8/read16 already exist; no A7 exception since the base
is the program counter) rather than pattern-matching R0047's/R0051's
own "no new mechanism" conclusions, each reached for a DIFFERENT
mechanism.

## Sec 20.2 — sign-extension re-verified at narrower widths

Re-run fresh at byte and word size via the directed-failure idiom,
not assumed to transfer from R0053's own `.L`-size finding.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 49th consecutive Release). Memory access
continues through `am_memory_read8`/`read16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed); immediate addressing;
JMP, JSR; every non-MOVE instruction family's own addressing-mode
support; odd-address checking; cycle-accurate timing.
