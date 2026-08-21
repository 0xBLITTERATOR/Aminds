# Technical Specification — Accuracy Classification
Release: R0241_CPU_Lea

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this genuinely new instruction family
requires relative to every prior Release.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0241 reproduces `LEA <ea>,An`'s
correct documented *effect* — a computed address stored into An, no
Memory access for the destination, no CCR effect — across all seven
valid addressing submodes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Seven new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — the first instruction with zero CCR effect, and the first with a guaranteed-success submode

**LEA is the first instruction in this project's own history that
touches NO condition code bit at all** — proven by a dedicated test
that poisons the entire SR before execution and confirms it is
bit-for-bit unchanged afterward, rather than merely relying on the
absence of `cpu->sr` writes in the handler body being read correctly
by inspection alone.

**LEA's own Address Register Indirect submode is the first decode
path in this project's own history where success is GUARANTEED** — no
fallible Memory operation exists at all (no extension word, no
destination access), a genuinely different risk profile from every
prior mechanism.

**PC-relative base re-confirmed, not assumed from Displacement's own
plain-register base** — PCDI/PCIX use `cpu->pc + 2` (the address of
the extension word itself) as their own base, re-derived by direct
inspection of `handle_move_l_pcdi_dn`'s/`handle_move_l_pcix_dn`'s own
R0053/R0055 source rather than assumed to resemble DI's/IX's own
address-register base.

**A7 correctness proven in BOTH of its distinct roles separately** —
as a read-only source register (aliasing to usp/ssp, never written
back) and as the write-only destination register (aliasing to usp/ssp
via `write_address_register`), each with its own dedicated test.

**Zero test-authoring bugs despite opening an entirely new instruction
family** — every test address was pre-planned into a sequential range
before any test was written, continuing the discipline established at
R0234 onward.

## Sec 20.1 / 20.4 — unchanged

LEA's own extension-word reads go through `am_memory_read16`/
`am_memory_read32`, ADR-0005's "CPU↔Memory only" scope unchanged
(LEA never reads/writes the computed destination address itself
through Memory — only its own extension words). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`PEA`; every other `0100`-prefixed instruction; Dn/An-direct,
Postincrement, Predecrement, and Immediate as a LEA source
(permanently invalid).
