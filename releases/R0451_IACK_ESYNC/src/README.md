# R0451 — source contribution

*Added 2026-09-11 by R0455 (Documentary Consistency) to complete this folder's Manifest §30.2 structure.*

On branch `release/r0451-iack-esync-gate3` until its Gate 5:
- `am_memory_iack_cycle` (`include/aminds/am_memory.h`, `src/machine/am_memory.c`);
- the acknowledge at the entry's start and the Interrupt cell published EXACT (`src/machine/am_cpu.c`);
- contract comments (`am_cpu.h`, `am_machine.h`, `am_bus.h`, `am_machine.c`);
- `tests/check_bus_discipline.sh`, `tests/machine/test_iack_esync.c` and the revised suites.

The per-file account is `docs/gate3_notes.md`.
