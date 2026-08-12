# Technical Specification — Accuracy Classification
Release: R0049_CPU_Move_Absolute_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0048.

## Selected level: Functional Accuracy

Unchanged from R0003-R0048. R0049 reproduces `MOVE.L (xxx).L,Dn`'s
correct documented *effect*, including the real 32-bit address
formation across two extension words — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's SEVENTH addressing-mode mechanism, and the
first two-extension-word addressing mode. It reuses Absolute Short's
own no-register-operand shape (R0045-R0048) at a wider extension-word
span, confirming that shape generalizes cleanly to a second, wider
instance.

## Sec 20.2 — a genuinely new fact about `am_memory_read32`'s own
byte order, discovered and verified, not assumed

`am_memory_read32` reads four bytes most-significant-byte-first — this
happens to be EXACTLY the real MC68000's own big-endian instruction-
stream word order for a 32-bit value spanning two extension words, so
a single call reconstructs the correct address with no manual
word-order assembly. This was verified by inspecting `am_memory.c`'s
own existing implementation directly, not assumed from the primitive's
own name.

## Sec 20.2 — a new `pc` advancement amount

`pc += 6` — the first addressing-mode instruction in this project to
use this amount. Every prior instruction advanced `pc` by 2 or 4 only.

## Sec 20.2 — the project's first six-sibling non-collision proof

Absolute Long (mode 111/register 001) is checked against SIX prior
sibling rows: the five `.L`-read mode-010-through-110 rows, plus
Absolute Short's own now-real mode-111/register-000 row (R0045) — the
first time a non-collision proof includes another mode-111 sub-form as
a real, implemented sibling rather than a merely-theoretical future
one.

## Sec 20.2 — A7 aliasing: not applicable by construction

Same reasoning as Absolute Short — no register operand contributes to
the address at all.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 44th consecutive Release). Memory access
continues through `am_memory_read32`, already existing. Sec 20.4
remains not-yet-applicable.

## What remains deferred

`MOVE.L Dn,(xxx).L` (write direction); `MOVE.B/W (xxx).L,Dn`/
`Dn,(xxx).L` (byte/word waves); PC-relative displacement and indexed
forms; immediate addressing; JMP, JSR; every non-MOVE instruction
family's own addressing-mode support; odd-address checking;
cycle-accurate timing.
