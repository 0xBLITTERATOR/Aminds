# ADR-0006: CPU-Level Instruction Execution — A New Primitive, Not a Redefinition of am_machine_step

**Status:** Accepted
**Release:** R0004_CPU_Instruction_Cycle
**Date:** 2026-08-09

## Context

R0002's `am_machine_step` and its `specs/execution_lifecycle.md` both
explicitly and repeatedly state that `am_machine_step`'s placeholder
step_count "has no historical meaning," is "not one CPU instruction and
not one historical bus cycle," and that its real definition "is
intentionally deferred to the Machine Timing milestone" — which comes
after CPU Architecture in the Roadmap's milestone order (Machine
Skeleton -> CPU Architecture -> Machine Timing -> ...). R0004 is the
first Release in which the CPU can genuinely execute an instruction
(NOP, opcode 0x4E71). A naive integration would make `am_machine_step`
call the new instruction-execution logic directly, redefining "one
step" as "one instruction" — but that would silently contradict R0002's
already-documented, deliberate deferral, without a recorded decision,
and would pre-empt Machine Timing's real job: defining what a
machine-wide tick actually is once the CCK clock exists (Manifest
Sec 17.2).

## Alternatives Considered

- **Redefine `am_machine_step` now to mean "execute one instruction."**
  Rejected. Contradicts R0002's own frozen documentation without a
  formal decision; also presumes the answer to a question Machine
  Timing has not yet been given the chance to answer for real (is a
  "step" one instruction, one bus cycle, one CCK tick, or something
  else entirely once DMA-stealing/interrupts exist to interleave with
  it — Manifest Sec 20.3/20.4).
- **Add a new, CPU-subsystem-local function
  (`am_cpu_execute_instruction`) that executes exactly one instruction,
  exercised directly by host-side tests, and leave `am_machine_step`
  completely untouched.** Chosen.

## Decision

R0004 introduces `am_cpu_execute_instruction(am_cpu_t*, const am_memory_t*)`
as a standalone CPU-level primitive. `am_machine_step` and
`am_machine.c`/`am_machine.h` are not modified by this Release in any
way — zero diff. Nothing wires `am_cpu_execute_instruction` into
`am_machine_step` or into any free-running/timed loop.

## Rationale

Manifest Sec 20.3 states "instruction execution must not advance
independently from the global machine timing model." No such model
exists yet (Machine Timing has not been reached). Exposing instruction
execution only as an isolated, explicitly and individually invoked,
host-test-driven primitive — never embedded in a loop that runs
repeatedly under its own control — means there is no "independent
advance" to be out of step with anything: each invocation is a single,
deliberate, externally triggered event, analogous to a bench test of a
CPU removed from its running system, not a claim about how the
finished machine will pace instruction execution once it has a clock.
This differs from R0003, where Sec 20.3 was satisfied vacuously (no
execution existed at all); R0004 must satisfy it actively, and does so
through isolation rather than absence.

## Consequences

- `am_machine_t`/`am_machine_step` are unchanged by R0004 (verified by
  the existing `test_machine_skeleton` continuing to pass unmodified —
  a regression check, not just an omission — and by `git diff` on
  `src/machine/am_machine.c`/`include/aminds/am_machine.h` being empty).
- `am_cpu_execute_instruction` is reachable today only from
  `tests/machine/test_cpu_instruction_cycle.c`, called directly against
  `am_cpu_t`/`am_memory_t` instances — never through `am_machine_t`'s
  public lifecycle functions.
- This is a deliberate, temporary asymmetry: the CPU subsystem now has
  real execution capability that the Machine coordinator does not yet
  expose or drive. It is documented here so it reads as intentional,
  not as an oversight.

## Future Implications

Revisit no later than the first Release in the Machine Timing milestone
that defines what a machine-wide "step"/tick actually corresponds to
in Amiga time (CCK-driven). That Release must either (a) make
`am_machine_step` call `am_cpu_execute_instruction` (or its
timing-aware successor) under explicit clock control, or (b) introduce
a differently-named machine-level function for "advance by one
instruction" while leaving `am_machine_step` to mean something else
(e.g. one CCK tick, which may not correspond 1:1 with one instruction
once wait states/DMA-stealing exist — Sec 20.4). This ADR takes no
position on which; it only establishes that the choice is Machine
Timing's to make, deliberately, not R0004's to make by default.
