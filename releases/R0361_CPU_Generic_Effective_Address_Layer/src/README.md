# R0361 — Source Changes

- `src/machine/am_cpu.c` — `ea_read`/`ea_write` plus four helpers; the
  two size-class timing tables; `handle_move_generic`; the 280
  front-placed dispatch rows. The 62 MOVE handlers and their 62
  now-unused `k_timing_move_*` constants retired; the stale
  dispatch-table comment corrected. Net −960 lines.
- `include/aminds/am_cpu.h` — 218 new opcode constant pairs. **All 62
  pre-existing MOVE constants retained untouched**, with their 3,517
  lines of derivation and their 87 references across 8 test files.
- `tools/gen_move_rows.py` — new. Generates the rows and constants
  once, committed as ordinary source; self-verifies its derivation
  against the retained constants before emitting. No build-time
  generation step (ADR-0001 untouched).
- Test files per `tests/README.md`; `CMakeLists.txt` gains the new
  suite only.

Zero-diff, audited at Gate 4: `am_memory.*`, `am_bus.*`, `am_timing.*`,
`am_chipset.*`, `am_machine.*`, `am_status.h`, `src/hal/**`,
`src/bootstrap/**`, `tests/execution/**`, every other release folder.
