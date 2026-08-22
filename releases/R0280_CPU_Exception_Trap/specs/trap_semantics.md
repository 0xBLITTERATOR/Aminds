# Technical Specification — TRAP Semantics
Release: R0280_CPU_Exception_Trap

## Objective

Define the exact behavior of `TRAP #<vector>` (`0x4E40`-`0x4E4F`), per
Manifest Sec 4.3.1 (Motorola MC68000 Family Programmer's Reference
Manual as Authorized Technical Ground Truth).

## `TRAP #<vector>` (`0100 1110 0100 vvvv`, `0x4E40`-`0x4E4F`)

`handle_trap` extracts `vector_number = 32 + (opcode & 0x000F)` from
its own opcode argument — TRAP #0 maps to vector 32, TRAP #15 maps to
vector 47, the MC68000's own dedicated sixteen-entry user-trap vector
range.

Unlike `ILLEGAL`, TRAP always completes normally — it is a software
trap (analogous to a system call), not a fault. Real hardware
therefore pushes the address of the instruction AFTER TRAP, not
TRAP's own address. `handle_trap` implements this by:

1. Saving `original_pc = cpu->pc`.
2. Computing `return_pc = original_pc + 2` (TRAP's own fixed
   single-word length).
3. Temporarily setting `cpu->pc = return_pc`.
4. Calling `am_cpu_raise_exception(cpu, memory, vector_number)`, which
   reads `cpu->pc` (now `return_pc`) as the value to push.
5. If the call fails, restoring `cpu->pc = original_pc` before
   returning the failure status — preserving the "cpu completely
   unchanged on failure" invariant every fallible handler in this
   codebase honors, since step 3's temporary mutation would otherwise
   leak through on a failure path.
6. If the call succeeds, `cpu->pc` is already correctly set to the
   handler address by `am_cpu_raise_exception` itself — no further
   action needed.

Every other step (push frame, set Supervisor, clear Trace, jump to
handler) is identical to `ILLEGAL`'s own, reusing
`am_cpu_raise_exception` verbatim — this is the ONE genuine
behavioral difference between the two handlers.

## Regression-test impact: TRAP #0 was a canary, now real

`TRAP #0` (`0x4E40`) served as the "legally-defined-but-undecoded"
canary opcode in `test_cpu_instruction_cycle.c` (R0004) and
`test_cpu_exception.c` (R0279) — used specifically because it was, at
the time each test was written, a real MC68000 instruction this
project had not yet decoded. With TRAP now real, `0x4E40` decodes to
a genuine effect and can no longer serve that role. Both sites are
corrected in this same Release to `NBCD Dn` (`0x4800`, register 0),
confirmed via grep to be still entirely unimplemented anywhere in
this codebase. This is the second such correction in this codebase's
history — the first moved the same canary role from RTS (`0x4E75`,
made real at R0022) to TRAP #0 itself.

## Non-goal: TRAPV, CHK

`TRAPV` (`0x4E76`, traps only if V is set) and `CHK` (bounds-check
trap) are structurally distinct — condition-triggered rather than
unconditional — and are explicitly NOT bundled into this Release. See
the Release Document, Section 4 ("Excluded").
