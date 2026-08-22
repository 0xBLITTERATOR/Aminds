# Technical Specification — Validation Strategy
Release: R0287_CPU_Compare_Memory

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_cmpm.c` — new file, 15 tests

- **CMPM.L (full battery, 11 tests)**: basic correctness, no write-
  back to either memory operand, both registers postincrement by 4,
  X unaffected when set, V/C boundary (0x7FFFFFFF - 0xFFFFFFFF),
  source-read failure leaves `cpu` completely unchanged, destination-
  read failure leaves the source's own postincrement standing (not
  rolled back), no Dn register touched, determinism, adjacency
  against the EOR-shaped and CMPA-shaped siblings.
- **CMPM.B (2 tests)**: basic correctness, the A7-stays-word-aligned
  exception confirmed independently on the destination side (Ax=A7)
  while the source side (Ay=A6) uses the ordinary +1 rule.
- **CMPM.W (1 test)**: basic correctness.
- **Same-register edge case (1 test)**: `CMPM.W (A3)+,(A3)+` with
  hand-verified expected values, confirming the destination read
  genuinely observes the source read's own already-incremented
  address and the register ends up advanced by twice the operand
  size.

15 tests total.

### `test_cpu_eor.c` — 24 pre-existing sites corrected

Each of the 24 `test_eor*_does_not_misdecode_cmpm_shaped_opcode`
functions (one per EOR memory-form test, covering all three sizes ×
all eight EOR destination forms) previously asserted the CMPM-shaped
opcode returned `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Each is corrected
to assert `AM_OK` (the opcode now decodes to its own real CMPM
effect) and that no Dn register was touched (proof this is genuinely
CMPM's own effect, not EOR's — EOR always writes to a Dn register,
CMPM never does). All 24 sites use register 0 for both Ax and Ay
(embedded in the pre-existing SHAPE constants), so each one also
incidentally exercises the same-register postincrement case as a
side effect, though the dedicated `test_cpu_cmpm.c` test is the one
with fully hand-verified expected values.

## No other pre-existing tests required updating

`grep`'d the entire header/source/test tree for all three new MATCH
values before writing any handler code: the only hits were the 24
`test_cpu_eor.c` sites already accounted for above.

## Address planning

New CMPM tests use `A0=0x300`/`A1=0x310` for the two-distinct-
registers cases and `A3=0x300` for the same-register case, with the
opcode itself placed at `0x100` — the same convention this codebase's
own postincrement-heavy test files already establish.

## Regression validation

Every pre-R0287 test file OTHER than `test_cpu_eor.c` requires
**zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0287 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_cmpm` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists.
