# R0315 — Source Contribution

- `src/machine/am_cpu.c` — 56 existing handlers (`handle_clr_*`,
  `handle_not_*`, `handle_neg_*`, `handle_negx_*` memory-form
  functions) converted to the R0311 wrapper pattern via the corrected
  scripted transform. No new functions added.
- `tests/machine/test_cpu_address_error_single_operand.c` — **NEW
  FILE**, 18 checks across 7 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_single_operand`), wired into
  `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0315 test file are **not** modified by this Release.

The conversion script itself (`convert_wrapper.py`) lives only in the
session's own scratchpad directory, not in this repository - it is a
one-off mechanical tool for the rollout campaign, not a maintained
project artifact.
