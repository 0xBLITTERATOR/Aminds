# Technical Specification — Validation Strategy
Release: R0007_CPU_Sign_Extension

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_ext.c` (new, one combined file for both forms
— see the Release Document, Section 9, for why one file rather than
one per opcode) — 44 checks, mirroring `test_cpu_swap.c`'s structure
and rigor:

- **EXT.W**: positive and negative byte sign-extension (proving genuine
  sign- not zero-extension); the upper word preserved byte-for-byte
  (the defining EXT.W correctness property); N/Z at their boundaries;
  V/C unconditionally cleared; X unaffected both directions; system
  byte unaffected; register-targeting isolation; determinism;
  repeatability.
- **EXT.L**: positive and negative word sign-extension; N/Z at
  boundaries; V/C cleared; X unaffected both directions; system byte
  unaffected; register-targeting isolation; determinism; repeatability.
- **Shared**: `test_ext_w_ext_l_swap_do_not_misdecode_each_other` —
  seeds `Dn = 0x12345678` and verifies SWAP's, EXT.W's, and EXT.L's
  real opcodes each produce their own distinct, correct effect
  (`0x56781234`, `0x12340078`, `0x00005678` respectively) — the
  concrete dispatch-level regression R0006's own SWAP test anticipated
  but couldn't fully exercise since EXT wasn't implemented yet.

NULL/uninitialized-argument handling not duplicated — already fully
covered, opcode-independent, by `test_cpu_instruction_cycle.c`.

## Regression validation

`test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`
and `test_cpu_not.c` require **zero source edits**; all four suites'
existing checks continue to pass unmodified — verified both by the
suites passing and by `git diff --stat` showing no changes.

**`test_cpu_swap.c` is a deliberate, narrow exception** to this
pattern — see the Release Document, Section 9, "Deviation from
standard zero-diff regression discipline," for the full explanation.
In short: its `test_swap_does_not_misdecode_ext_opcodes` asserted
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` for EXT's opcodes, an assumption this
Release's entire purpose (implementing EXT for real) necessarily
invalidates. The test is updated, not removed, to prove the same
underlying property (SWAP's mask doesn't over-match EXT's opcodes)
against the new reality.

`test_machine_skeleton` and `test_cpu_reset` also continue to pass
unmodified.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0007 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 5th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files.
