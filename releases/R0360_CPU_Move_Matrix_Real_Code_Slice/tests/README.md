# R0360 — Test Strategy

- tests/machine/test_cpu_move.c: 25 new tests for the eight MOVE
  forms (value, flags, pc advance, A7 resolution, same-register
  semantics for An,-(An) and (An)+,(An)+, negative displacement,
  absolute-short sign extension, full-word immediate with low-byte
  store, published cells) with memfault-armed failure atomicity on
  every memory-touching form; plus the 17 expired misdecode tests
  rewritten to their positive form (docs/README.md).
- tests/machine/test_cpu_{add,sub,cmp}.c: 5 tests each for the An,Dn
  form (value or flags-only for CMP, zero-result flags, A7 through the
  active stack pointer, register isolation, published cell).
- tests/machine/test_cpu_timing_access_count.c: test_match_rows_r0360
  — 8 MATCH rows measuring real bus cycles against the published cells.

Run: cmake --build build --target verify (118 suites + checks).
