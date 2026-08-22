# R0305 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_divu_divs.c`, extended in place with 60 new
checks across 21 new test functions (121 checks total):

- DIVU.W AI: full coverage (basic result confirming unsigned
  interpretation of the memory word, address-register unchanged,
  read-failure-leaves-state-unchanged, a memory-sourced zero divisor
  still trapping correctly).
- DIVU.W PI/PD/DI/IX/AW/AL/PCDI/PCIX/IMM: one basic correctness test
  each, confirming address computation and `pc` advancement (mirrors
  MULU's/MULS's own R0303 depth for their own nine remaining forms).
- DIVS.W AI: dedicated test confirming signed interpretation of the
  memory word (contrasted directly against DIVU's own unsigned
  result at the identical bit pattern).
- DIVS.W PI/PD/DI/IX/AW/AL/PCDI/PCIX/IMM: one basic correctness test
  each, plus the IMM form additionally confirms signed interpretation
  of an immediate operand.
- Misdecode regression: DIVU's vs DIVS's own new memory-form rows,
  and against OR's own opcode.

## Self-Caught Address-Range Bug

The new memory-form tests initially used addresses `>= 0x400`,
exceeding `AM_MEMORY_INTERIM_SIZE` (1024 bytes) — every one of the 60
new checks failed on the first run. Rather than assume the newly-
written implementation was at fault, a standalone debug program was
built and run directly against the freshly-built `libaminds_machine.a`
using an in-bounds address, confirming the SAME opcode decoded and
executed correctly (`status == AM_OK`, the right quotient/remainder,
the right `pc` advancement). This isolated the bug to the test file's
own address choices. Corrected by reusing the exact `0x200`-`0x2C4`
address range MULU's/MULS's own R0303 memory-form tests already
proved safe (each test function creates a fresh `am_cpu_init`/
`am_memory_init` pair, so address reuse across DIVU's and DIVS's own
ten forms carries no collision risk).

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `0x80C8` (DIVU's own
permanently-excluded An-direct slot) canary opcode.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (69 test executables including
`test_cpu_divu_divs` itself), confirming no prior Release's behavior
changed beyond the two intentional canary-opcode corrections.
