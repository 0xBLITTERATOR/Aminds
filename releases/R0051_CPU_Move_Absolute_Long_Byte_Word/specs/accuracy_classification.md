# Technical Specification — Accuracy Classification
Release: R0051_CPU_Move_Absolute_Long_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0050.

## Selected level: Functional Accuracy

Unchanged from R0003-R0050. R0051 reproduces `MOVE.B/W (xxx).L,Dn`'s
correct documented *effect* at both byte and word sizes — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes the READ direction of Absolute Long addressing at all three
MOVE sizes (`.L` R0049, `.B`/`.W` R0051). Re-confirms, via fresh
fact-checking rather than pattern-matching, that Absolute Long's own
first byte-sized Release does not automatically introduce new
machinery — the determining factor is always the actual unmet need at
that specific width for that specific mechanism.

## Sec 20.2 — the project's first seven-sibling non-collision proof

This Release's own non-collision proof checks against SEVEN prior
sibling rows: the five byte/word-READ mode-010-through-110 rows, plus
Absolute Short's own now-real mode-111/register-000 byte AND word read
rows (R0047) — one more sibling than R0049's own six-sibling proof,
since a mode-111 addressing mode must now avoid colliding with
ANOTHER already-real mode-111 sub-form's own byte/word rows, not just
its own `.L` row.

## Sec 20.2 — A7 aliasing: not applicable by construction

Same reasoning as R0049/R0050 — no register operand contributes to the
address at all.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 46th consecutive Release). Memory access
continues through `am_memory_read8`/`read16`/`read32`, all already
existing. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.B/W Dn,(xxx).L` (write-direction byte/word wave); PC-relative
displacement and indexed forms; immediate addressing; JMP, JSR; every
non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
