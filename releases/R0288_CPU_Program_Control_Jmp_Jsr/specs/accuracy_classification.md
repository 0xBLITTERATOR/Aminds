# Technical Specification — Accuracy Classification
Release: R0288_CPU_Program_Control_Jmp_Jsr

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0288 reproduces `JMP`'s and
`JSR`'s correct documented *effect* across all seven control-
addressing forms each.

## Why bundling JMP and JSR was the right call, not just convenient

The two mnemonics share 100% of their own `<ea>`-computation code
shape (reusable verbatim from `handle_lea_*`/`handle_pea_*`) and
differ only in the trailing pc-assignment step. Splitting them into
separate Releases would have duplicated Gate 0/1 overhead for two
families whose only real difference is one already-proven push
sequence — the same reasoning BSR+RTS (R0022) and ILLEGAL+RTE (R0279)
already established for bundling complementary halves of one
mechanism.

## JMP's own pc-replacement mechanism: recognized as a combination of two already-proven shapes, not a new one

JMP does not require any genuinely new mechanism: `handle_bra`/
`handle_bsr`/`resolve_conditional_branch` already establish "assign
`cpu->pc` directly, do not add" as a proven shape in this codebase,
and LEA's own handlers already establish the `<ea>`-computation
ladder. JMP simply combines these two already-independently-proven
pieces for the first time — recognizing this explicitly (rather than
treating JMP as requiring fresh design work) kept the Release small
and low-risk.

## JSR's own push mechanism: a real correctness distinction, stated explicitly

`am_cpu_raise_exception` (R0279) targets `ssp` explicitly, regardless
of the CPU's current privilege mode, because an exception raised from
user mode must still push onto the supervisor stack. JSR is
architecturally different: it is an ordinary subroutine call
instruction, executed at whatever privilege level the CPU currently
holds, and must push onto whichever stack (`usp` or `ssp`) is
CURRENTLY active — the same `am_cpu_get_a7`/`set_a7` alias BSR/PEA
already use. Conflating these two push mechanisms would have been a
real correctness bug (JSR executed in User mode would incorrectly
push onto the supervisor stack instead of the user stack), not a
stylistic choice — this distinction was verified explicitly during
Gate 0 by reading `am_cpu_raise_exception`'s own doc comment directly,
not assumed from the surface similarity of "both push a 4-byte value."

## Two authoring-time test-data bugs, caught and fixed, not hidden

The first test run surfaced two bugs, both confined to `tests/machine/
test_cpu_jmp_jsr.c`'s own data, not to `am_cpu.c`/`am_cpu.h`:

1. Six JSR basic-correctness tests used `ssp = 0x500` (1280 decimal),
   exceeding Memory's own 1024-byte range — the push itself
   (`new_a7 = ssp - 4`, then a 4-byte write) failed, causing every
   assertion in those six tests to fail.
2. The round-trip test's own subroutine target address (`0x400`,
   exactly at Memory's own 1024-byte boundary) is a valid bare `pc`
   value everywhere else in this file (JMP/JSR targets are simply
   assigned to `pc`, never subsequently fetched from within the same
   test) — but the round-trip test's own SECOND `am_cpu_execute_
   instruction` call genuinely fetches an opcode FROM that address,
   which requires it to be a valid in-range Memory address, not just
   a valid 32-bit integer. This is the same class of off-address-
   planning bug this project's own history has already encountered
   (R0279's own `0x00000400` fetch-address correction) — recognized
   and corrected using the same pattern (move to a smaller, safely
   in-bounds address) rather than rediscovering the underlying
   Memory-bound rule from scratch.

Both were caught by the first test run and corrected before freeze —
no production-code rework was required in either case.

## What remains deferred, stated honestly

- **`LINK`/`UNLK`.** Distinct stack-frame instructions with a
  different shape, deliberately left for their own future Release —
  named explicitly in `CPU_MILESTONE_STATE.md`'s own standing
  candidate list alongside JMP/JSR, but not bundled here since their
  own mechanism (allocating/deallocating a stack frame via a
  displacement, not an `<ea>` computation) is genuinely different.
- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds fourteen internal decode extensions.
Re-verified via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
