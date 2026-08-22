# R0303 — Validation Strategy

## Refactor-First Discipline

Before any new coverage was added, `handle_mulu_w`/`handle_muls_w`
were refactored to call the new `mulu_w_finish`/`muls_w_finish`
helpers, and R0302's own frozen `test_cpu_mulu_muls` suite (34
checks) was re-run UNCHANGED to confirm the refactor was behavior-
preserving. All 34 checks passed before any new test function was
written — the same "prove the refactor first, build on top of it
second" discipline R0299 established for `chk_check_bounds`.

## Host-Side Automated Validation

`tests/machine/test_cpu_mulu_muls.c`, extended in place with 67 new
checks across 21 new test functions (101 checks total):

- MULU.W AI: full coverage (basic result confirming unsigned
  interpretation of the memory word, address-register unchanged,
  read-failure-leaves-state-unchanged).
- MULU.W PI/PD/DI/IX/AW/AL/PCDI/PCIX/IMM: one basic correctness test
  each, confirming address computation and `pc` advancement (mirrors
  CHK's own R0299 depth for its own nine remaining forms).
- MULS.W AI: dedicated test confirming signed interpretation of the
  memory word (contrasted directly against MULU's own unsigned
  result at the identical bit pattern).
- MULS.W PI/PD/DI/IX/AW/AL/PCDI/PCIX/IMM: one basic correctness test
  each, plus the IMM form additionally confirms signed interpretation
  of an immediate operand.
- Misdecode regression: MULU's vs MULS's own new memory-form rows,
  and against AND's own opcode.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (68 test executables), confirming no prior
Release's behavior changed. No canary-opcode correction was needed
this Release (the twenty new opcode values were confirmed collision-
free against the entire test tree via a proactive grep before the
first build attempt).
