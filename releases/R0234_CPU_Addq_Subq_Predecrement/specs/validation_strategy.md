# Technical Specification — Validation Strategy
Release: R0234_CPU_Addq_Subq_Predecrement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 25 new checks (245 total),
`test_cpu_subq.c` extended with 25 new checks (242 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, advances PC by 2;
- **the decrement-before-access proof**: result written at the NEW
  address, the ORIGINAL address proven untouched via an explicit
  poison value, and the address register confirmed decremented by
  exactly 4;
- register-field extraction/isolation (`poison_registers`);
- V and C never both set, re-confirmed at this mechanism;
- X mirrors C;
- system byte unaffected;
- A7's own usp/ssp aliasing, exercised in both privilege modes, with
  the decrement applied to usp/ssp exactly as it would be to any
  other An register;
- destination read failure leaves `cpu` completely unchanged - the
  address register is explicitly confirmed NOT decremented;
- a dedicated non-collision regression confirming the Postincrement
  shape (R0232's own real opcode) still decodes through its own
  handler AND increments (not decrements) its own An;
- determinism / repeated-execution reproducibility, confirming both
  `cpu` state and resulting memory content.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## A genuine test-authoring bug caught and fixed during Gate 4

The initial draft of the determinism test wrote both the opcode word
and the 32-bit operand data at the same address, because the chosen
`An` value's own decremented address coincided with the opcode fetch
address. Caught by the first `./build/test_cpu_addq` run (corrupted
opcode led to a decode failure); fixed by moving the data address to
a non-overlapping location before the equivalent SUBQ test was even
written, preventing the same mistake there.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values BEFORE writing any code,
continuing R0229-R0233's own established discipline.

## Regression validation

Every pre-R0234 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0234 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.
