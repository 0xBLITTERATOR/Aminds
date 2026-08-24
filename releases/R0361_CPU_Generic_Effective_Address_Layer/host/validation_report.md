# R0361 — Host-Side Validation Report

Date: 2026-08-24 · Host: Debian trixie ARM64, GCC, CMake

Gate 4 was run independently in the orchestrating session, from a
clean build directory, rather than accepted from Gate 3's report.

- Clean from-scratch build: **0 errors, 0 warnings**
  (`-Wall -Wextra -Werror`).
- `cmake --build build_g4 --target verify`: **exit 0**, 119 suites,
  **25,336 [PASS], 0 [FAIL]**. `ctest`: 119/119.
- Dispatch-table audit (independent parse, full 65,536-opcode scan):
  **1,394 rows; 0 opcodes matched by more than one row**; 280 rows on
  `handle_move_generic`, exactly **1** with `publishes_timing = 0`;
  **0** MOVEA-shaped encodings captured by the generic handler.
- Timing cross-checks: 62/62 frozen MOVE constants, 24/24 MOVEA,
  215/216 additive invariant with the single exception asserted to be
  the quarantined cell.
- Real-binary regression (`execution68k`): both R0359 guests, not
  rebuilt, byte-identical to golden — 85 steps / 757 CCK and 224,517
  steps / 1,026,552 CCK, unchanged from before the layer existed.
- Static decode audit on those same binaries: **0 undecoded
  instructions** in both.
- Zero-diff audit: every protected file untouched; the changed set is
  exactly the specification's expected list.
