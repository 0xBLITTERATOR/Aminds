# R0366 — Source Changes

- `src/machine/am_cpu.c` — one guarded call in
  `am_cpu_execute_instruction`, with the reasoning in a comment beside
  it. `am_cpu_init` unchanged; `k_opcode_table` byte-identical.
- `tests/machine/test_cpu_dispatch_restore.c` (new), `CMakeLists.txt`.

Zero-diff: everything else.
