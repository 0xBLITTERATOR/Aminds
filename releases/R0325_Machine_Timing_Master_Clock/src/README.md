# R0325 — Source Contribution

- `docs/adr/0013-cck-master-clock-and-machine-step.md` — **NEW ADR**,
  Accepted 2026-08-22 after three independent Fable Gate 2 reviews and
  the merged ten-item condition set.
- `include/aminds/am_timing.h` — the real timing subsystem:
  `am_timing_standard_t`, the historical constants, `am_timing_t`
  (`standard`, `cck`, `hpos`, `vpos`, `frame`), `am_timing_init(timing,
  standard)`, `am_timing_reset`, `am_timing_tick`,
  `am_timing_line_length`, `am_timing_lines_per_frame`.
- `src/machine/am_timing.c` — their implementation. The H-1 convention
  is isolated in one internal `current_line_length` helper, carrying the
  hypothesis status, the two AHRM quotes and the Custom-Chipset
  verification trigger; `am_timing_line_length` is that helper's public
  face, so the rule has exactly one home and `am_timing_tick` needs no
  unreachable error branch to consult it.
- `include/aminds/am_machine.h` — `AM_MACHINE_VIDEO_STANDARD` (PAL,
  provisional); `step_count` and its comment removed; `am_machine_step`'s
  doc comment carries ADR-0013's definition.
- `src/machine/am_machine.c` — `am_machine_init` passes the standard;
  `am_machine_step` ticks the clock; `step_count` assignments removed.
- `CMakeLists.txt` — one new executable (`test_timing_master_clock`, the
  88th) in `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`DEPENDS`/`COMMENT` lists. Its `verify`
  echo string uses a comma rather than parentheses around "CCK": CMake's
  Makefile generator does not escape parentheses in an `-E echo` recipe
  line, and an unquoted `(CCK)` aborts the whole target under `/bin/sh` —
  see the Host-Side validation report.

`include/aminds/am_cpu.h`, `src/machine/am_cpu.c`,
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_status.h`, `src/hal/**`, and every pre-R0325 test
file other than `test_machine_skeleton.c` are **not** modified (zero
diff, independently verified at Gate 4).

No Raspberry Pi-specific code is introduced.
