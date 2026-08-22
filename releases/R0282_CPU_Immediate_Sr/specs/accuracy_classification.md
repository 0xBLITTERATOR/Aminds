# Technical Specification — Accuracy Classification
Release: R0282_CPU_Immediate_Sr

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0282 reproduces `ANDI/ORI/EORI
#imm,SR`'s correct documented *effect*, including the real hardware's
own self-demotion consequence and its own privilege-violation gating.

## Sec 20.2 — closing a deferral this codebase named and tracked explicitly

R0268's own doc comment explicitly recorded why the SR forms were
excluded at the time ("this codebase has ZERO privilege-checking/
trap-on-privilege-violation machinery anywhere... Deferred together
with that future work") and R0281's own doc comment for its new
privilege-check helper explicitly named "ANDI/ORI/EORI #imm,SR" as
the anticipated second-caller extension point. This Release closes
both threads at once: it is the deferred work R0268 named, using
exactly the mechanism R0281 built for it.

## Why keeping the privilege-check helper file-local was the correct call, not a shortcut

The Gate 0 research recommended promoting `enforce_supervisor_or_
raise_privilege_violation` to a shared `am_cpu.h` declaration, citing
R0281's own doc comment language ("promote to a shared am_cpu.h
declaration if a second privileged instruction is ever implemented").
This Release deliberately does NOT do that: all four call sites
(`handle_rte` plus the three new SR handlers) live in the same
translation unit (`am_cpu.c`). Adding a header declaration for a
function with zero callers outside that one file would be pure
speculative generality — the Manifest's own engineering discipline
(and this project's own standing practice of declining unnecessary
abstraction) argues against it. The helper's own doc comment in
`am_cpu.h` is updated to state this reasoning explicitly rather than
silently diverging from what R0281's own comment seemed to invite,
so a future reader understands this was a considered choice, not an
oversight.

## Why the three new handlers live away from the CCR handlers

This codebase has never used forward declarations for any static
helper. Since `enforce_supervisor_or_raise_privilege_violation` is
defined well after the CCR handlers' own location in the file, placing
the three new SR handlers immediately adjacent to it (near RTE/TRAP)
avoids introducing that pattern for the first time, at the cost of
the SR handlers not being physically adjacent to their own CCR
siblings. This is a real, minor navigability tradeoff, stated
explicitly rather than left for a future reader to notice and wonder
about.

## The self-demotion behavior: documented as real hardware behavior, not a hazard

`ANDI #imm,SR` clearing Supervisor while executing in Supervisor mode
is architecturally valid on real MC68000 hardware — the CPU
immediately operates in User mode starting with the next fetched
instruction. This is not a special case requiring extra handler logic
in this codebase: writing all 16 bits of the combined result is
already sufficient, since every Supervisor-bit-driven mechanism
already in this codebase (the A7 alias) reads the bit fresh each time
it is needed. A dedicated test
(`test_andi_sr_can_demote_itself_out_of_supervisor_mode`) exists to
confirm the handler does not (incorrectly) special-case or reject
this, since a naive implementation might be tempted to guard against
it.

## What remains deferred, stated honestly

- **Privilege enforcement on the remaining four privileged
  instructions** (`MOVE to SR`, `RESET`-as-instruction, `STOP`,
  `MOVE USP`) — none exist in this codebase yet.
- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds three internal decode extensions. Re-verified
via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
