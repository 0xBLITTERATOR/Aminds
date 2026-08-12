# Technical Specification — Accuracy Classification
Release: R0047_CPU_Move_Absolute_Short_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0046.

## Selected level: Functional Accuracy

Unchanged from R0003-R0046. R0047 reproduces `MOVE.B/W (xxx).W,Dn`'s
correct documented *effect*, including sign-extension of the 16-bit
absolute address at both byte and word sizes - not real bus-cycle
timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes the READ direction of Absolute Short addressing at all three
MOVE sizes (`.L` R0045, `.B`/`.W` R0047). Re-confirms, via fresh
fact-checking rather than pattern-matching, that a mechanism's own
first byte-sized Release does not automatically introduce new
machinery - the determining factor is always the actual unmet need at
that specific width for that specific mechanism, checked fresh every
time (R0039's own standing methodological lesson, reapplied a third
time here after R0043).

## Sec 20.2 — non-collision sibling set explicitly distinguished

This Release's own five-sibling non-collision proof checks against the
byte/word-READ sibling set (R0027/R0031/R0035/R0039/R0043) - a
genuinely DIFFERENT set of rows than R0045's own `.L`-read five-sibling
proof (R0025/R0029/R0033/R0037/R0041), even though both are "five
siblings." Sibling sets are per-size, never universal across a
mechanism's own whole matrix (R0043's own lesson, reapplied here for
the sixth mechanism).

## Sec 20.2 — A7 aliasing: not applicable by construction

Same reasoning as R0045/R0046 - no register operand contributes to the
address at all, so there is no A7-specific byte-size exception to
check for, unlike Postincrement's/Predecrement's own real hardware
exception at this same "first byte-sized Release" position.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 42nd consecutive Release). Memory access
continues through `am_memory_read8`/`read16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.B/W Dn,(xxx).W` (write-direction byte/word wave); Absolute Long;
PC-relative displacement and indexed forms; immediate addressing; JMP,
JSR; every non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
