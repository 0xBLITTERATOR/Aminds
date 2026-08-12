# Technical Specification — Accuracy Classification
Release: R0043_CPU_Move_Indexed_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0042.

## Selected level: Functional Accuracy

Unchanged from R0003-R0042. R0043 reproduces `MOVE.B (d8,An,Xn),Dn`'s
and `MOVE.W (d8,An,Xn),Dn`'s correct documented *effect* — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the READ direction's own full byte/word/long
coverage for Indexed addressing (R0041 `.L`, R0043 `.B`/`.W`).

## Sec 20.2 — reuse verified against Indexed addressing's own facts,
not inferred from Displacement's own analogous conclusion

R0039 found that Displacement addressing's own byte-sized read wave
needed no new machinery. This Release explicitly re-derived the same
question for Indexed addressing specifically, rather than treating
R0039's own conclusion (about a DIFFERENT mechanism) as automatically
applicable: does `am_memory_read8` need to be introduced? No — exists
since R0027. Does an A7 exception apply to Indexed addressing at byte
size? No — confirmed at `.L` size (R0041/R0042) that no such exception
exists at any width for this mechanism. The answer matches R0039's own
shape, but was reached by checking Indexed addressing's own facts.

## Sec 20.2 — combinatorial complexity, exercised jointly for the
first time

This Release is the first to jointly combine FOUR previously-separate
pieces in one handler: extension-word sub-field decoding, a three-term
address sum, narrow-width Memory access, and two-sided partial-width
register writes. Each piece was independently proven before (R0041,
R0027/R0004, R0009 respectively); this Release confirms they compose
without interaction effects, verified by the same directed-contrast
index-size tests R0041 already established, now repeated at both
narrower widths.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 41st consecutive Release). Memory access
continues through `am_memory_read8`/`read16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.B/W Dn,(d8,An,Xn)` (write direction's own byte/word wave);
absolute short/long; PC-relative; immediate addressing; JMP, JSR;
every non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
