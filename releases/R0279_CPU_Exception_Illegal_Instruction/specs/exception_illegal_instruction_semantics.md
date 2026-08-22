# Technical Specification — Exception Illegal Instruction Semantics
Release: R0279_CPU_Exception_Illegal_Instruction

## Objective

Define the exact behavior of `am_cpu_raise_exception`, `ILLEGAL`
(`0x4AFC`), and `RTE` (`0x4E73`), per Manifest Sec 4.3.1 (Motorola
MC68000 Family Programmer's Reference Manual as Authorized Technical
Ground Truth).

## `am_cpu_raise_exception(am_cpu_t *cpu, am_memory_t *memory, uint8_t vector_number)`

1. Reads the handler address from `vector_number * 4` via
   `am_memory_read32` (a direct call, ADR-0005's CPU-Memory boundary
   unchanged). If this read fails, `cpu` is completely untouched.
2. Computes `new_ssp = cpu->ssp - 6` (the 6-byte frame: 4-byte PC +
   2-byte SR).
3. Pushes `cpu->pc` (the OLD, pre-exception value) as a 32-bit write
   to `new_ssp + 2` — the higher address, matching real hardware's
   own push order. If this write fails, `cpu` AND `memory` are both
   completely untouched (the frame's own second half was never
   attempted).
4. Pushes the OLD `cpu->sr` (captured before any entry-side mutation)
   as a 16-bit write to `new_ssp + 0` — the new top of stack. If this
   write fails, `cpu` is untouched, but `memory` already holds the PC
   half of the frame from step 3 — a documented, honest partial-write
   limitation (mirroring a genuine bus-fault-mid-push on real
   hardware, which also cannot "un-write" already-placed bytes).
5. Only after both writes succeed: `cpu->ssp = new_ssp`,
   `cpu->sr = (old_sr | Supervisor) & ~Trace` (the interrupt priority
   mask and every CCR bit are left untouched), `cpu->pc =
   handler_address`.

`ssp` is targeted EXPLICITLY in every step above — never through the
current-mode-dependent `am_cpu_get_a7`/`am_cpu_set_a7` alias BSR/RTS
(R0022) use, since an exception raised from user mode must still push
onto the supervisor stack regardless of the CPU's pre-exception
privilege mode.

## `ILLEGAL` (`0100 1010 1111 1100`, fixed single-word opcode, `0x4AFC`)

`handle_illegal` ignores its own opcode operand entirely (ILLEGAL has
no operand fields) and calls `am_cpu_raise_exception(cpu, memory,
4u)` — vector 4, Illegal Instruction. Because `am_cpu_raise_exception`
captures `cpu->pc` before any mutation, and `handle_illegal` itself
never advances `pc`, the pushed PC is the address of the `ILLEGAL`
opcode itself — matching real hardware, where ILLEGAL never completes
normally to a "next instruction."

`0x4AFC` is the one MC68000 opcode the ISA itself reserves as
always-illegal-by-definition — not a judgment call about this
codebase's own decode coverage, an ISA-level fact confirmed via
research to have zero collisions anywhere in this codebase's existing
opcode space.

## `RTE` (`0100 1110 0111 0011`, fixed single-word opcode, `0x4E73`)

`handle_rte` ignores its own opcode operand entirely (RTE has no
operand fields) and reverses the frame `am_cpu_raise_exception` pushes:

1. Reads `sr` from `cpu->ssp + 0` via `am_memory_read16`. If this
   read fails, `cpu` is completely untouched.
2. Reads `pc` from `cpu->ssp + 2` via `am_memory_read32`. If this read
   fails, `cpu` is completely untouched — the SR value already read
   in step 1 is NOT partially applied.
3. Only after both reads succeed: `cpu->sr = new_sr`, `cpu->pc =
   new_pc`, `cpu->ssp = old_ssp + 6`.

RTE's own real-hardware privilege requirement (executing RTE outside
Supervisor mode should itself raise Privilege Violation, vector 8) is
explicitly NOT enforced by this Release, since no privilege-checking
machinery exists anywhere in this codebase yet — see
`specs/accuracy_classification.md` for the full treatment of this
limitation.

## Non-goal: `AM_ERROR_OPCODE_NOT_IMPLEMENTED` is unchanged

`am_cpu_execute_instruction`'s own dispatch-loop fallback (returned
when no table row matches a fetched opcode) is completely untouched
by this Release. The new `ILLEGAL`/`RTE` table rows are reachable
ONLY via their own literal, exact-match opcodes — not via the
fallback path. Every pre-R0279 regression test asserting on
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own "legal but undecoded" contract
(e.g. TRAP #0, `0x4E40`, used as a canary in
`test_cpu_instruction_cycle.c`) continues to pass unmodified.
