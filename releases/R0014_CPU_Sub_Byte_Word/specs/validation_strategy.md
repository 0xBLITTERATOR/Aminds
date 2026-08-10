# Technical Specification — Validation Strategy
Release: R0014_CPU_Sub_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` (extended, 85 new checks, 132 total in
this suite) — same dependency-free `[PASS]`/`[FAIL]` style, per size
(`.B`/`.W`):

- basic difference, source unchanged, source's stale upper bits don't
  leak, destination's upper bits preserved;
- register-field extraction both directions, full isolation
  (`poison_registers`);
- same-register **always-zero** (not doubling - explicit contrast with
  R0013's ADD.B/W self-doubling case);
- N/Z at the narrow width's own boundaries;
- **V/C boundary matrix per size** (4 cases each), independently
  hand/script-verified, mirroring SUB.L's matrix shape at each
  narrower width;
- X mirrors C at each width;
- system byte unaffected;
- misdecode regression: a SUBA.W-shaped opcode does not match SUB.W
  (SUB.B has no equivalent - SUBA.B doesn't exist);
- determinism / repeatability.

Plus one cross-size test (`test_sub_size_field_discriminates_b_w_l`,
mirroring ADD's and MOVE's own).

**Two pre-existing tests are updated, not added fresh**:
`test_sub_does_not_misdecode_sub_b_shaped_opcode` and
`_w_shaped_opcode` now assert their opcodes produce the always-zero
real effect instead of `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - the same
update pattern R0013 established for ADD.B/W.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

The eleven OTHER pre-R0014 test files require **zero source edits** -
verified via `git diff --stat` showing no changes.
`test_cpu_sub.c` itself shows a diff - **expected and documented**,
same category R0013 established for `test_cpu_add.c`. R0011's other
20 test functions remain textually present, unmodified in logic (only
the `sub_opcode` helper's call sites were mechanically renamed to
`sub_l_opcode`).

Total: 637 checks passing across all twelve suites (552 pre-existing
+ 85 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0014 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 12th consecutive Release.

## Boundary-value hand verification

Both boundary matrices (byte and word) in `sub_semantics_bw.md` were
independently re-derived via a short Python script during Gate 4,
confirming the test suite's expected values before the suite was
trusted.
