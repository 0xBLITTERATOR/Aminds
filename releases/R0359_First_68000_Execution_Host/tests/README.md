# R0359 — Test Strategy

Two guest programs and one host runner, all under tests/execution/:

- smoke.s - self-contained assembly: installs vector 47, prints
  "AMINDS 68000 OK\n" one TRAP #15 at a time, STOPs.
- cpu_test_suite.c + crt0.s + runtime68k.c - the 11-test suite,
  freestanding -m68000, its own 32-bit mul/div helpers, streaming
  PASS/FAIL through the same hostcall.
- am68k_host_run.c - boots am_machine_t through the R0357 historical
  sequence, loads the raw image via the storage sextet, steps until
  cpu.stopped, services TRAP #15 by pc-equality on the $FFC stub, and
  diagnoses any failing step (pc, sr, opcode).
- golden_smoke.txt / golden_suite.txt - byte-compared by the
  execution68k target itself, so a drifted result fails the target
  rather than needing a human to read the output.

Acceptance: `cmake --build build --target execution68k` (needs the
cross toolchain; guarded). The mandatory `verify` target is unchanged
and stays toolchain-independent.
