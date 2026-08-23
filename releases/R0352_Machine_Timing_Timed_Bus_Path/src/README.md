# R0352 — Source Contribution

## New

- **`include/aminds/am_bus.h`** (255 lines) — the Machine Bus ADR-0004/
  ADR-0005 deferred and ADR-0013 designed. `am_bus_width_t`, `am_bus_t`,
  and six functions: `am_bus_init`, `am_bus_reset`, `am_bus_cpu_cycle`,
  `am_bus_settle`, `am_bus_elapse`, `am_bus_instruction_boundary`.
  Includes `<stdint.h>` and `am_status.h` and NOTHING else: Timing and
  Chipset are forward declarations only (ADR-0015 Decision 1 /
  Alternative E3).
- **`src/machine/am_bus.c`** (254 lines) — the arbitration policy (a
  slot is CPU-eligible iff `hpos` is even), the per-CCK catch-up loop in
  Decision 4's order and no other, and the CPU's time-debt bookkeeping.
  One named constant, `AM_BUS_CYCLE_CCK = 2` (F-9: four 68000 clocks per
  16-bit bus cycle, at 2 clocks per CCK). No function pointers, no
  dynamic allocation.

## Modified

- **`include/aminds/am_memory.h` / `src/machine/am_memory.c`** —
  `struct am_bus *bus` (forward-declared) and `am_memory_attach_bus`;
  the six existing accessors become the CPU's timed bus-cycle path, with
  the const contract stated in the header as decision text and the
  atomicity rule (ALL validation before the first bus cycle) in every
  one of them; the untimed `am_memory_storage_read8/16/32` and
  `am_memory_storage_write8/16/32` sextet. **No accessor signature
  changed**, which is what leaves ~1,300 CPU call sites and ~48 test
  suites untouched.

  One deliberate internal change beyond the additions: the byte-order
  composition and the bounds tests now live in small static helpers
  shared by both paths. That is not incidental refactoring (Manifest
  Sec 6.5) — it is how "the storage sextet is byte-identical to the
  bench behaviour of the six accessors" is made STRUCTURALLY true rather
  than a claim two parallel copies could quietly falsify.

- **`include/aminds/am_machine.h` / `src/machine/am_machine.c`** —
  `am_bus_t bus`; the wiring, in `am_machine_init` and nowhere else; the
  reset order `timing -> chipset -> memory -> bus -> cpu` followed by
  the Table 8-14 RESET charge (`AM_MACHINE_RESET_SEQUENCE_CLOCKS = 40`);
  and clause (iii) of `am_machine_step`. The header's three stale or
  missing statements are corrected: the D6 failure contract is now
  stated, the never-reset posture is stated, and the "clauses (ii) and
  (iii) arrive with R0327" annotation now reads R0352 for clause (iii)
  and R0353 for clause (ii).

- **`include/aminds/am_chipset.h` / `src/machine/am_chipset.c`** —
  `am_chipset_tick(am_chipset_t *, const struct am_timing *)`, a no-op,
  with `struct am_timing` forward-declared so the chipset header still
  includes nothing of the clock. It exists now, empty, so that the
  per-CCK participant order is structural code rather than a comment
  (ADR-0015 Decision 4, union item 10).

- **`CMakeLists.txt`** — `src/machine/am_bus.c` into `aminds_machine`;
  the `test_machine_timed_bus` executable, its `target_link_libraries`,
  its `add_test`, and its echo/COMMAND/DEPENDS entries in `verify`;
  `check_bus_discipline.sh` beside `check_no_dynamic_allocation.sh`; and
  R0352 appended to the COMMENT.

## Not modified

`include/aminds/am_cpu.h` and `src/machine/am_cpu.c` are at **zero
diff** — the campaign's discipline extends one Release further, and it
is the whole point of Alternative A3 that it could: the CPU became a
timed bus master without a single edit. `include/aminds/am_status.h`
(no new status code — Sec 6 of the specification), `am_timing.h/.c`,
`src/hal/**`, `src/bootstrap/**` and every `tests/machine/test_cpu_*.c`
suite are likewise untouched.

No Raspberry Pi-specific code is introduced; nothing here touches the
HAL boundary.
