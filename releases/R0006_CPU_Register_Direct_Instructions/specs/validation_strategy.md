# Technical Specification — Validation Strategy
Release: R0006_CPU_Register_Direct_Instructions

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Three new files, one per instruction, mirroring `test_cpu_moveq.c`'s
structure and rigor:

- `tests/machine/test_cpu_clr.c` (29 checks) — basic effect, register
  targeting isolation, the fixed N=0/Z=1 property across several prior
  values, V/C unconditionally cleared, X unaffected (both directions),
  system byte unaffected, determinism, repeatability, and two real
  misdecode regressions: adjacent CLR.W/CLR.B size variants, and a
  nonzero-mode-field (memory-destination) form.
- `tests/machine/test_cpu_not.c` (29 checks) — basic effect, genuine
  bitwise-complement correctness (four representative bit patterns),
  data-dependent N/Z at both boundaries, register targeting isolation,
  V/C/X/system-byte behavior, determinism, repeatability, and the same
  two misdecode regression categories as CLR.
- `tests/machine/test_cpu_swap.c` (25 checks) — basic halfword
  exchange, the "SWAP twice returns the original value" correctness
  property, register targeting isolation, data-dependent N/Z, V/C/X/
  system-byte behavior, determinism, repeatability, and a misdecode
  regression against EXT.W/EXT.L's adjacent (currently undecoded)
  opcodes, which share SWAP's top byte.

Files are split per instruction, not combined, so a failure in one
instruction's tests never obscures another's, and each file stays
close to `test_cpu_moveq.c`'s comfortable size (Manifest Sec 6.5 —
isolated, minimal diffs per concern).

NULL/uninitialized-argument handling is not duplicated in any of the
three files — opcode-independent, already fully covered by
`test_cpu_instruction_cycle.c`.

## Regression validation (central claim of this Release)

`tests/machine/test_cpu_instruction_cycle.c` and
`tests/machine/test_cpu_moveq.c` require **zero source edits**; both
suites' existing checks (26 and 27 respectively) continue to pass
unmodified. Verified two ways: the suites passing, and `git diff --stat`
on both files showing no changes.

`test_machine_skeleton` and `test_cpu_reset` also continue to pass
unmodified.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0006 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files.
