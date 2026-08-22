# Technical Specification — Privilege Violation Semantics
Release: R0281_CPU_Exception_Privilege_Violation

## Objective

Define the exact behavior of RTE's own newly-enforced Supervisor
requirement, per Manifest Sec 4.3.1 (Motorola MC68000 Family
Programmer's Reference Manual as Authorized Technical Ground Truth).

## The real MC68000's own privileged-instruction list

Confirmed via Gate 0 research: eight instructions are privileged on
real MC68000 hardware (each traps to vector 8, Privilege Violation,
if executed with Supervisor clear): `ANDI #imm,SR`, `ORI #imm,SR`,
`EORI #imm,SR`, `MOVE to SR`, `RESET` (the instruction, `0x4E70`),
`STOP` (`0x4E72`), `RTE` (`0x4E73`), `MOVE USP` (both directions,
`0x4E60`-`0x4E6F`). Of these eight, **only `RTE` is implemented in
this codebase** — confirmed via grep for handler names / opcode
literals corresponding to each of the other seven, zero hits for all.

## `enforce_supervisor_or_raise_privilege_violation` (file-local helper)

```c
static int enforce_supervisor_or_raise_privilege_violation(
    am_cpu_t *cpu, am_memory_t *memory, am_status_t *out_status)
```

Returns `0` (cpu completely untouched) if Supervisor is set, letting
the caller proceed with its own privileged effect. Returns `1` if
Supervisor is clear, having already called `am_cpu_raise_exception(
cpu, memory, 8u)` and stored its own return status in `*out_status`.

File-local (`static`) for now: RTE is the only caller. Should be
promoted to a shared `am_cpu.h` declaration when a second privileged
instruction (from the list above) is implemented.

## `handle_rte`'s own new first statement

```c
if (enforce_supervisor_or_raise_privilege_violation(cpu, memory, &status)) {
    return status;
}
```

This runs BEFORE `old_ssp = cpu->ssp` and before either of RTE's own
two memory reads. This ordering is correctness-critical: on real
hardware, Privilege Violation is a genuine fault — RTE never begins
executing its own effect at all, so whatever frame was already
sitting on the stack (pushed by whatever earlier exception, or
nothing) must be left completely untouched. Only the NEW Privilege
Violation frame is written, via a fresh, independent call to
`am_cpu_raise_exception`. Reversing this ordering (checking after an
already-successful pop) would double-mutate `ssp` and corrupt both
the original frame's own former location and the new frame.

## Frame shape: reused from ILLEGAL, not derived fresh

Privilege Violation uses the identical 6-byte frame shape (PC then
SR) `am_cpu_raise_exception` already implements for every vector —
no new frame logic. The pushed PC is RTE's own address, UNADVANCED —
matching ILLEGAL's own behavior (R0279), not TRAP's own (R0280),
because Privilege Violation, like Illegal Instruction, is a genuine
fault on the instruction itself: the instruction never completes, so
there is no "next instruction" to return to in the normal sense (a
real OS handler for vector 8 would typically terminate the offending
task rather than resume it).

## Non-goal: enforcement on any other instruction

The other seven privileged instructions remain entirely unimplemented
in this codebase. This Release does not implement any of them —
introducing the check only where an actual privileged instruction
(RTE) already exists to enforce it on. See the Release Document,
Section 4 ("Excluded"), and Section 15 ("Next Release") for how this
helper generalizes when the next privileged instruction is built.
