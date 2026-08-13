# Technical Specification — Accuracy Classification
Release: R0057_CPU_Move_Immediate

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0056.

## Selected level: Functional Accuracy

Unchanged from R0003-R0056. R0057 reproduces `MOVE.L #imm,Dn`'s
correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's TENTH and FINAL MOVE addressing-mode mechanism.
It is the first addressing-mode handler with NO effective address to
compute at all — verified via Musashi's own C decode logic
(`OPER_I_32()` expands directly to `m68ki_read_imm_32()`, never
through any `m68ki_get_ea_*` function) — and the first with only ONE
fallible Memory operation total.

## Sec 20.2 — the third distinct reason for "no write direction" in
this project's own history

Confirmed via Musashi's own opcode table (destination spec-ea column
never contains `i`) that an immediate value has no address at all to
write back to — a genuinely different reason than either PC-relative
mechanism's own "forbidden by hardware convention" finding (where a
well-formed address exists but real hardware refuses to use it as a
destination).

## Sec 20.2 — the project's largest and final non-collision proof

Checked against NINE prior sibling rows: the five mode-010-through-110
`.L`-read rows, plus all four already-real mode-111 sub-forms
(Absolute Short R0045, Absolute Long R0049, PC-relative Displacement
R0053, PC-relative Indexed R0055).

## Sec 20.2 — A7 aliasing: not applicable, for a third distinct reason

Unlike Absolute (no register operand for the address) or PC-relative
(base is the program counter), Immediate has no register operand of
ANY role whatsoever, not even an index.

## Sec 20.2 — the genuinely new single-fallible-operation handler
shape, reasoned through explicitly rather than assumed to need a new
ADR

Confirmed this does not cross either ADR-0005 or ADR-0007's own
boundary — see `docs/README.md` for the full argument.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 52nd consecutive Release). Memory access
continues through `am_memory_read32`, already existing since R0004.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.B/W #imm,Dn` (Immediate's own byte/word wave, the LAST Release
needed to close MOVE's own entire addressing-mode surface); JMP, JSR;
every non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
