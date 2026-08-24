# R0357 — Host-Side Validation Report

Date: 2026-08-24 · Host: Linux ARM64 (dev machine), GCC, CMake

- Full build: PASS, zero warnings (-Wall -Wextra -Werror).
- cmake --build build --target verify: PASS end to end - 118/118
  suites, repository checks, no-dynamic-allocation, bus discipline.
- am_cpu.c diff inspected by hand: exactly the handle_reset edit.
- Empirical composed-suite enumeration: 4 suites failed pre-remedy
  (cpu_reset, machine_timed_bus, machine_boundary_poll,
  timing_master_clock); 0 after; the one residual failure led to the
  hidden-coupling finding recorded in the Release Document.
