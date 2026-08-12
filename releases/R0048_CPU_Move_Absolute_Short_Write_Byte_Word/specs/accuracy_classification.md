# Technical Specification — Accuracy Classification
Release: R0048_CPU_Move_Absolute_Short_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0047.

## Selected level: Functional Accuracy

Unchanged from R0003-R0047. R0048 reproduces `MOVE.B/W Dn,(xxx).W`'s
correct documented *effect*, including sign-extension of the 16-bit
absolute address at both byte and word sizes on the write side - not
real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes the FULL read/write x byte/word/long matrix for Absolute
Short addressing - the SIXTH addressing-mode mechanism in this project
to reach that state, and the first whose own matrix required zero
register reads across all six of its own cells (three sizes, two
directions), a genuinely simpler completion shape than any of the
five prior mechanisms' own matrices (each of which needed at least a
base-register read in every cell).

## Sec 20.2 — fourth distinct non-collision sibling set for this
mechanism

R0045 (`.L` read), R0046 (`.L` write), R0047 (byte/word read), and now
R0048 (byte/word write) have each required their own distinct sibling
set for non-collision proofs - `.L`-read, `.L`-write, byte/word-read,
byte/word-write respectively. No two of Absolute Short's own four
Releases have reused the same sibling set, reinforcing the "sibling
sets are per-size, per-direction" discipline at its most exhaustive
demonstration yet within a single mechanism.

## Sec 20.2 — A7 aliasing: not applicable by construction, confirmed
a fourth time

Same reasoning as R0045-R0047 - no register operand contributes to
the address at all, confirmed once more for this specific direction/
width combination rather than assumed to transfer.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 43rd consecutive Release). Memory access
continues through `am_memory_write8`/`write16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Absolute Long; PC-relative displacement and indexed forms; immediate
addressing; JMP, JSR; every non-MOVE instruction family's own
addressing-mode support; odd-address checking; cycle-accurate timing.
