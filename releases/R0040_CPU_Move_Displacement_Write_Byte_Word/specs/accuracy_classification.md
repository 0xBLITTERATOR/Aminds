# Technical Specification — Accuracy Classification
Release: R0040_CPU_Move_Displacement_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0039.

## Selected level: Functional Accuracy

Unchanged from R0003-R0039. R0040 reproduces `MOVE.B Dn,(d16,An)`'s
and `MOVE.W Dn,(d16,An)`'s correct documented *effect* — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the full read/write × byte/word/long matrix
for Displacement addressing — the FOURTH addressing-mode mechanism to
reach this state, after plain indirect, postincrement, and
predecrement.

## Sec 20.2 — the "no new machinery" question, reasoned fresh a second
time rather than assumed from R0039's own recent finding

R0039 established that Displacement's own READ-direction byte/word
wave needs nothing new (no A7 exception, `am_memory_read8` already
exists). This Release checked the identical question for the WRITE
direction rather than assuming the answer carries over automatically:
`am_memory_write8` already exists (R0028), and no A7 exception applies
to Displacement addressing on ANY direction at ANY width (confirmed
across R0037/R0038/R0039). The answer is the same, but arrived at by
checking the write-specific facts, not by pattern-matching R0039's own
conclusion.

## Sec 20.2 — the dest-mode step-size lesson (R0038), reused correctly

This Release's own encoding was derived from R0038's `.L` write
formula (`0x2140`) using the byte/word SIZE-marker substitution (top
nibble only), NOT the dest-mode-field step-size arithmetic R0038's own
Gate 0 had to correct — a different kind of substitution entirely,
correctly distinguished this time.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 38th consecutive Release). Memory access
continues through `am_memory_write8`/`write16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Indexed addressing `(d8,An,Xn)`; absolute short/long; PC-relative;
immediate addressing; JMP, JSR; every non-MOVE instruction family's
own addressing-mode support; odd-address checking; cycle-accurate
timing.
