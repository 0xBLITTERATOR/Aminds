# R0322 — Source Contribution

- `src/machine/am_cpu.c` —
  - 6 helper functions (`movem_w_er_transfer`, `movem_w_re_transfer`,
    `movem_w_re_pd_transfer`, `movem_l_er_transfer`,
    `movem_l_re_transfer`, `movem_l_re_pd_transfer`) each gain a new
    `int *out_trapped` parameter and are converted to call the R0311
    wrapper functions internally, hand-edited given their distinct
    loop bodies.
  - 28 calling handlers (`handle_movem_w_er_*`, `handle_movem_w_re_*`,
    `handle_movem_l_er_*`, `handle_movem_l_re_*`) updated to declare a
    local `int trapped;`, pass `&trapped` to their own transfer call,
    and check it before their own `cpu->pc +=` advance - converted via
    a small dedicated script (distinct from the general wrapper
    script used in R0311-R0321, since the call shape genuinely
    differs).
  - No new functions added beyond the parameter additions.
- `tests/machine/test_cpu_address_error_movem.c` — **NEW FILE**, 12
  checks across 4 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_movem`), wired into `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target; one
  shell-quoting fix (removed literal parentheses from a new echo
  string).

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0322 test file are **not** modified by this Release.
