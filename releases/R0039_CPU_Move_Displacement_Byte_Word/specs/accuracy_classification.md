# Technical Specification — Accuracy Classification
Release: R0039_CPU_Move_Displacement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0038.

## Selected level: Functional Accuracy

Unchanged from R0003-R0038. R0039 reproduces `MOVE.B (d16,An),Dn`'s
and `MOVE.W (d16,An),Dn`'s correct documented *effect*, including
sign-extension of the displacement — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the READ direction's own full byte/word/long
coverage for Displacement addressing (R0037 `.L`, R0039 `.B`/`.W`).

## Sec 20.2 — the "does a byte-sized second wave need new machinery"
question, answered by reasoning, not pattern-matching

R0027 (plain indirect's own byte-size second wave) introduced
`am_memory_read8` for the first time. R0031 (postincrement's own)
introduced the real A7 byte-size exception. Both are genuine
precedents that a "first byte-sized Release in its own family"
Release CAN introduce new machinery. R0039 explicitly checked whether
either applies here: `am_memory_read8` already exists (since R0027,
reused by three mechanisms already); Displacement addressing has no
A7 exception at ANY width (confirmed R0037/R0038, since An is never
written back). Neither precedent's own underlying NEED is present
here, so — reasoned through rather than assumed either way — R0039
introduces no new mechanism, a genuine (not rote) finding.

## Sec 20.2 — sign-extension and two-step-fallible-read, reapplied at
narrower widths

Both already-proven at `.L` size (R0037). This Release confirms they
reapply cleanly at byte/word widths without modification — the same
"does the established mechanism generalize to a narrower width without
change" confirmation R0031/R0035 each already performed for their own
mechanisms' auto-modifying deltas.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 37th consecutive Release). Memory access
continues through `am_memory_read8`/`read16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.B/W Dn,(d16,An)` (write direction's own byte/word second wave);
Indexed, absolute, PC-relative, and immediate addressing modes; JMP,
JSR; every non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
