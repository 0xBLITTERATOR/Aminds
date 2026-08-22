# R0281 — Test Assets

- `tests/machine/test_cpu_exception.c` (repository root) — **extended
  in place, 4 new tests** in a dedicated "Privilege Violation"
  section: basic correctness with full frame verification, proof the
  original stack frame is never popped, a vector-read-failure
  propagation test, and determinism. **5 pre-existing tests
  corrected** (`test_rte_restores_sr_and_pc`,
  `test_rte_sr_pop_failure_leaves_cpu_completely_unchanged`,
  `test_rte_pc_pop_failure_leaves_cpu_completely_unchanged`,
  `test_rte_targets_correct_memory_only`,
  `test_rte_is_deterministic_across_instances`) to set Supervisor
  before their own RTE call.
- `tests/machine/test_cpu_trap.c` (repository root) — **1
  pre-existing test corrected**
  (`test_trap_does_not_misdecode_adjacent_opcodes`, the RTE-decode
  portion) for the same reason.
- Every other pre-R0281 test file (repository root) — deliberately
  **not** modified; confirmed via `git diff --stat`.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no changes** — no new executables, both
  affected files are already-registered.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_exception
build/test_cpu_trap
```
