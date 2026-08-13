# Technical Specification — Accuracy Classification
Release: R0053_CPU_Move_PC_Relative_Displacement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0052.

## Selected level: Functional Accuracy

Unchanged from R0003-R0052. R0053 reproduces `MOVE.L (d16,PC),Dn`'s
correct documented *effect*, including the real MC68000 fact that the
PC-relative base is the extension word's own address — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's EIGHTH addressing-mode mechanism, and the first
whose own base is the program counter itself rather than any entry in
`cpu->d[]`/`cpu->a[]`. It also introduces the project's first
structurally READ-ONLY mechanism, confirmed and documented explicitly
rather than silently deferred.

## Sec 20.2 — a genuinely new fact about the PC-relative base,
verified via Musashi's own C source, not assumed

The exact address used as the PC-relative base (`cpu->pc + 2`, the
extension word's own address) was verified by reading Musashi's own
`m68ki_get_ea_pcdi` implementation directly, confirming that `REG_PC`
is captured BEFORE the extension-word read advances it. This resolves
what could otherwise have been an easy off-by-2 or off-by-4 trap,
since every prior base-plus-displacement computation in this project
used an address REGISTER as its own base, never the program counter.

## Sec 20.2 — the project's first structurally read-only addressing
mechanism

Confirmed via Musashi's own opcode table (checked for the ABSENCE of
any `move ... pcdi d`-shaped destination row) that PC-relative
addressing cannot be a destination `<ea>` on real MC68000 hardware.
Every prior mechanism (R0025-R0052) had — or was expected to
eventually have — both a read and a write direction; this Release's
own docs state explicitly that no write-direction Release will ever
follow, a first for this project.

## Sec 20.2 — the project's first eight-sibling non-collision proof

Checked against SEVEN prior sibling rows: the five `.L`-read
mode-010-through-110 rows, plus Absolute Short's (R0045) AND Absolute
Long's (R0049) own now-real mode-111 rows.

## Sec 20.2 — A7 aliasing: not applicable, for a new reason

Unlike Absolute Short/Long (no register operand of any kind), this
mechanism's own "not applicable" reasoning is specifically because the
base is the program counter, not any data or address register — a
distinct category of "no register" from the prior two mechanisms.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 48th consecutive Release). Memory access
continues through `am_memory_read16`/`read32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.L (d8,PC,Xn),Dn` (PC-relative Indexed); `MOVE.B/W (d16,PC),Dn`
(byte/word waves); immediate addressing; JMP, JSR; every non-MOVE
instruction family's own addressing-mode support; odd-address
checking; cycle-accurate timing.
