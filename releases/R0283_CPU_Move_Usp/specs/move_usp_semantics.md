# Technical Specification — Move USP Semantics
Release: R0283_CPU_Move_Usp

## Objective

Define the exact behavior of `MOVE An,USP` and `MOVE USP,An`, per
Manifest Sec 4.3.1 (Motorola MC68000 Family Programmer's Reference
Manual as Authorized Technical Ground Truth).

## Encoding

```
MOVE An,USP: 0100 1110 0110 0rrr   (0x4E60 + An, direction bit=0)
MOVE USP,An: 0100 1110 0110 1rrr   (0x4E68 + An, direction bit=1)
```

`MASK=0xFFF8`, `MATCH=0x4E60`/`0x4E68` — the low 3 bits select the
address register, the same register-field-in-low-bits shape this
codebase's own MOVEA/CLR/NOT families already established.

## Privilege

Both directions are privileged on real MC68000 hardware — confirmed
both via Gate 0 research and via this codebase's own already-frozen
R0281 doc comment, which independently lists `MOVE USP` (both
directions) among the real MC68000's eight privileged instructions.

## `handle_move_an_usp`

1. Call `enforce_supervisor_or_raise_privilege_violation(cpu, memory,
   &status)` as the literal FIRST statement. If it returns nonzero,
   return `status` immediately — `usp` is never touched.
2. Decode `reg = opcode & 0x07`.
3. `cpu->usp = read_address_register(cpu, reg)`.
4. `cpu->pc += 2` (single fixed-length opcode word, no extension
   words at all).

## `handle_move_usp_an`

1. Same privilege check first.
2. Decode `reg = opcode & 0x07`.
3. `write_address_register(cpu, reg, cpu->usp)`.
4. `cpu->pc += 2`.

## Why `usp` is referenced directly, not through the A7 alias

`am_cpu_get_a7`/`am_cpu_set_a7` (R0022) select between `ssp`/`usp`
based on the CURRENT Supervisor bit — correct for resolving what "A7"
means as a general operand in any instruction. `MOVE An,USP`/
`MOVE USP,An` are different: `usp` here is an EXPLICITLY NAMED
register the instruction always targets, not "whichever stack pointer
A7 currently aliases to." Referencing `cpu->usp` directly is
therefore correct — using `am_cpu_get_a7`/`set_a7` here would be a
category error, conflating "the currently active stack pointer" with
"the specific USP register."

## Why `reg==7` (A7) on the An side is already correctly handled

The An-side operand, by contrast, DOES go through the existing
`read_address_register`/`write_address_register` (R0022/R0029), and
their own `reg==7` resolution is directly correct for this call site
without any new logic: since the privilege check has already
succeeded by the time either handler's own body runs, Supervisor is
GUARANTEED set, so `read_address_register(cpu, 7)`/
`write_address_register(cpu, 7, ...)` correctly resolve to `cpu->ssp`
— "A7 means the current stack pointer, which while privileged is
`ssp`." This is confirmed directly by a dedicated test per direction.

## Non-goal: the other three MOVE-SR/CCR forms

`MOVE <ea>,CCR`, `MOVE SR,<ea>`, and `MOVE <ea>,SR` are not addressed
by this Release — each requires general effective-address decoding.
See the Release Document, Section 15 ("Next Release") for the
recommended ordering of these across future Releases.
