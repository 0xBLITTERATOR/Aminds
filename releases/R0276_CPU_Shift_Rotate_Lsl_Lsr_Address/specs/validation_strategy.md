# Technical Specification — Validation Strategy
Release: R0276_CPU_Shift_Rotate_Lsl_Lsr_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_lsl.c` and `test_cpu_lsr.c` — each extended in place

Following the CLR/NOT/ASL/ASR-established convention of a full
battery on the richest form (AI) with lighter representative coverage
elsewhere:

- **AI (full battery)**: basic correctness (with an explicit
  write-back confirmation via a post-execution memory read), the
  mnemonic's own simplified V-always-clear formula reused verbatim
  on a memory destination (LSL: V clear even when sign changes; LSR:
  zero-fill confirmed, V clear), a single fallible destination read
  tested, full isolation via poisoning, system byte unaffected,
  does-not-misdecode-the-adjacent-direction-bit-or-type-field,
  determinism. 7 tests (LSL) / 8 tests (LSR, plus the
  zero-fill-specific test).
- **PI/PD/DI/IX/AW/AL**: one basic-correctness test each. 6 tests.

13 tests (LSL) / 14 tests (LSR), matching ASL's/ASR's own R0275
structure with LSL's/LSR's own simplified CCR shape.

### No pre-existing tests required updating

`grep`'d the entire test tree for all fourteen new MATCH values
before writing any test code: zero collisions with any existing
literal opcode construction.

## Address planning

New LSL.W/LSR.W memory-form tests reuse the identical `0x100`-`0x1E0`
opcode-PC range, with destination memory at `0x300`-`0x314` and
`0x2FE` for the predecrement form — the same range convention ASL's/
ASR's own R0275 test files already established.

## Regression validation

Every pre-R0276 test file OTHER than `test_cpu_lsl.c` and
`test_cpu_lsr.c` requires **zero source edits** — verified via
`git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0276 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_lsl` and `test_cpu_lsr` are each extended in place, not
forked — only the `verify` target's own descriptive `COMMENT`/echo
strings were updated to mention the new memory-form coverage.
