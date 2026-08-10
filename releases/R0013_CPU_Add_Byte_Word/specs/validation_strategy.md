# Technical Specification — Validation Strategy
Release: R0013_CPU_Add_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended, 89 new checks, 139 total in
this suite) — same dependency-free `[PASS]`/`[FAIL]` style, per size
(`.B`/`.W`):

- basic sum, source unchanged, source's stale upper bits don't leak,
  destination's upper bits preserved;
- register-field extraction both directions, full isolation
  (`poison_registers`);
- same-register doubling (legal, data-dependent, like ADD.L's own
  case, not SUB.L's always-zero case);
- N/Z at the narrow width's own boundaries;
- **V/C boundary matrix per size** (4 cases each), independently
  hand/script-verified, mirroring ADD.L's matrix shape at each
  narrower width;
- X mirrors C at each width;
- system byte unaffected;
- misdecode regression: an ADDA.W-shaped opcode does not match ADD.W
  (ADD.B has no equivalent - ADDA.B doesn't exist);
- determinism / repeatability.

Plus one cross-size test (`test_add_size_field_discriminates_b_w_l`,
mirroring MOVE's own): a single seeded register, dispatched once via
each of `.B`/`.W`/`.L`'s real opcodes, confirming each reaches its own
handler and only its own width changes.

**Two pre-existing tests are updated, not added fresh**:
`test_add_does_not_misdecode_add_b_shaped_opcode` and
`_w_shaped_opcode` now assert their opcodes produce ADD.B's/ADD.W's
own real effect (byte/word self-doubling on D0) instead of
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` - the exact update pattern
`test_cpu_swap.c` used in R0007 for EXT's opcodes, cited explicitly.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

The eleven OTHER pre-R0013 test files require **zero source edits** -
verified via `git diff --stat` showing no changes.
`test_cpu_add.c` itself shows a diff - **expected and documented**
(R0009's Section-9 framing, adapted): a planned addition (89 new
checks) plus a planned correction (2 updated tests, premise
invalidated by this Release's own new opcodes) - not a
regression-discipline violation. R0010's other 18 test functions
remain textually present, unmodified in logic (only the `add_opcode`
helper's call sites were mechanically renamed to `add_l_opcode`),
verified by diff inspection.

Total: 552 checks passing across all twelve suites (463 pre-existing
+ 89 new, with 0 net change to R0010's own check count since the two
updated tests kept the same 2-CHECK shape each).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0013 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 11th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files,
plus `am_status.h` and `am_memory.h`/`am_memory.c`.

## Boundary-value hand verification

Both boundary matrices (byte and word) in `add_semantics_bw.md` were
independently re-derived via a short Python script during Gate 4 (same
discipline as R0006/R0010/R0011/R0012's caught/re-verified cases),
confirming the test suite's expected values before the suite was
trusted.
