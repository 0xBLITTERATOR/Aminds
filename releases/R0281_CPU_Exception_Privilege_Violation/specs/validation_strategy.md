# Technical Specification — Validation Strategy
Release: R0281_CPU_Exception_Privilege_Violation

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_exception.c` — extended in place, 4 new tests

- `test_rte_raises_privilege_violation_when_supervisor_clear`: basic
  correctness — RTE with Supervisor clear returns `AM_OK` (the
  Privilege Violation itself succeeds, even though RTE's own effect
  is rejected), jumps to vector 8's own handler, sets Supervisor, and
  the pushed frame is verified in full (pc = RTE's own unadvanced
  address, sr = the pre-violation value).
- `test_rte_privilege_violation_does_not_pop_the_original_frame`: an
  unrelated frame is pre-seeded at `ssp` before the call; confirmed
  byte-for-byte untouched afterward, and `ssp` is shown to have moved
  DOWN by 6 for the new frame rather than having consumed the old one
  — proof RTE's own pop logic genuinely never ran.
- `test_rte_privilege_violation_vector_read_failure_propagates`: the
  underlying `am_cpu_raise_exception(vector 8)` call's own failure
  (via an uninitialized memory) propagates through the privilege
  check unchanged, with `cpu` completely untouched.
- `test_rte_privilege_violation_is_deterministic_across_instances`.

### Six pre-existing tests corrected — identified in Gate 0, not reactively

`tests/machine/test_cpu_exception.c`:
- `test_rte_restores_sr_and_pc`
- `test_rte_sr_pop_failure_leaves_cpu_completely_unchanged`
- `test_rte_pc_pop_failure_leaves_cpu_completely_unchanged`
- `test_rte_targets_correct_memory_only`
- `test_rte_is_deterministic_across_instances`

`tests/machine/test_cpu_trap.c`:
- `test_trap_does_not_misdecode_adjacent_opcodes` (the RTE-decode
  portion)

Each now sets `cpu.sr = AM_CPU_SR_SUPERVISOR` (or the two-instance
equivalent) immediately before its own RTE call, preserving the
test's own original intent (RTE's own pop/restore mechanics or
decode-correctness) rather than accidentally exercising the new
violation path.

### Two tests confirmed to need NO change

`test_illegal_then_rte_round_trip_restores_original_state`
(`test_cpu_exception.c`) and `test_trap_then_rte_round_trip_returns_
to_the_next_instruction` (`test_cpu_trap.c`) both execute ILLEGAL or
TRAP before RTE — each of which sets Supervisor as part of
`am_cpu_raise_exception`'s own entry sequence — so Supervisor is
already set by the time RTE runs in both. Confirmed by direct trace,
not assumed.

## Address planning

New privilege-violation tests reuse the `0x200`-range for RTE opcode
placement (matching the rest of `test_cpu_exception.c`'s own RTE
section) and `0x300`/`0x2FA` for the stack-frame region, with vector
8's own table entry at `8*4=32` and handler target `0x400` — distinct
from the `0x200` range already used for vector 4's own handler
elsewhere in the same file.

## Regression validation

Every pre-R0281 test file OTHER than `test_cpu_exception.c` and
`test_cpu_trap.c` requires **zero source edits** — verified via
`git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0281 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point, only an internal behavioral change to an already-dispatched
handler. This Release's Gate 4 evidence includes an explicit `git
diff` check on both files, plus `am_status.h`, `am_memory.h`/
`am_memory.c`, and `k_opcode_table[]`'s own row count (unchanged).

## CMakeLists.txt: no changes

No new executables, no new suites — both affected files
(`test_cpu_exception`, `test_cpu_trap`) are already-registered
executables; the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT`
lists require no edits.
