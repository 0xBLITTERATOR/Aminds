# R0353 — Source Contribution

No new files. Four modules gain state, one gains a function, and
`am_machine_step` becomes the complete three-clause definition ADR-0013
Decision 2 wrote down at R0325.

## Modified

- **`include/aminds/am_chipset.h` / `src/machine/am_chipset.c`** —
  `uint8_t ipl`, the level the chipset PRESENTS on IPL2-IPL0 (F-11's
  semantics: the request IS the level being held, not an event that was
  delivered once), 0 at init and zeroed by `am_chipset_reset`; and
  `am_chipset_ipl(const am_chipset_t *, uint8_t *out_level)`, the read
  the machine's boundary poll performs. `const`, because being asked
  what level you are presenting changes nothing. **`am_chipset_tick`
  stays a no-op** — this Release gives the chipset STATE, not
  behaviour; no source drives `ipl` until Paula, and until then it is
  deterministic interface state that tests drive, which is what makes
  the poll testable without inventing a peripheral (Manifest Sec 6.4).
  The header still includes nothing of the clock.

- **`include/aminds/am_bus.h` / `src/machine/am_bus.c`** —
  `uint8_t prev_ipl`, the level the poll saw at the PREVIOUS step, 0 at
  init and at reset. ADR-0012 deliberately took no position on where a
  "previously presented level" belongs; ADR-0015 Decision 10 closes it:
  **the sampler is the machine's, so the history is too.** Its sole
  consumer is level-7 edge detection. `am_bus.c`'s diff is **exactly the
  one reset line and its comment** — `am_bus_cpu_cycle`, `am_bus_settle`,
  `am_bus_elapse` and `am_bus_instruction_boundary` are byte-for-byte
  unchanged, which is the point: clause (ii) is charged through the
  charging engine R0352 built, not through a second one.

- **`include/aminds/am_cpu.h` / `src/machine/am_cpu.c`** — surgical,
  and the campaign's zero-diff-on-`am_cpu.*` posture ends here, as
  `specs/validation_strategy.md` said it would:
  - `am_cpu_t` gains `int stopped` — CPU-owned execution state with
    exactly two writers, both inside the CPU module: `handle_stop` sets
    it, `am_cpu_request_autovector_interrupt` clears it on a taken and
    completed entry. **The machine loop reads it and never writes it**
    (Manifest Sec 15.6, ADR-0015 Decision 10 / union item 13). Zeroed by
    `am_cpu_init`'s existing `memset` and explicitly in `am_cpu_reset`'s
    **commit block**, so a failed reset still leaves the CPU untouched.
  - `handle_stop` sets the flag; the stale "the halt half is inherently
    unobservable" disclosure in `AM_CPU_OPCODE_STOP_MASK`'s doc comment
    is **updated in place rather than deleted**, so the record shows
    what changed and why (the gap was the missing loop; Machine Timing
    supplied it). It remains unobservable through a bare
    `am_cpu_execute_instruction` call, which is correct.
  - `am_cpu_request_autovector_interrupt` clears `stopped` and publishes
    **X-C7** on a taken, completed entry, from the new constant
    `k_timing_interrupt_autovector_x_c7 = { 44u, 5u, 3u }` — placed and
    commented beside `k_timing_address_error_entry` in the established
    style. Both statements sit **after** the mask update, so ADR-0012's
    implementation invariant ("nothing whatsoever executed in between")
    is untouched. NOT-taken calls remain byte-for-byte side-effect-free:
    they return before any of this.
  - The `last_instruction_timing` contract's "publishes NOTHING:
    vectors 24-31" paragraph is replaced by the X-C7 contract; the rest
    of that doc comment is intact.
  - Nothing else in `am_cpu.c` is touched: no dispatch row, no other
    handler, no other constant.

- **`include/aminds/am_machine.h` / `src/machine/am_machine.c`** —
  `am_machine_step` becomes the whole definition:
  1. the granted-cycle count is zeroed (moved ahead of the poll, so
     clause (ii) and clause (iii) share one charging path);
  2. **the boundary poll** — `am_chipset_ipl`, then the level-7 edge
     rule (`present = level != 7 || prev_ipl != 7`), then
     `prev_ipl ← level` unconditionally;
  3. **clause (ii)** — if the CPU takes it, the entry IS the step,
     charged through `am_bus_instruction_boundary` from
     `last_instruction_timing.n`, exactly as clause (iii) charges;
     a non-`AM_OK` entry settles and propagates, per Decision 6;
  4. **clause (i)** — a stopped CPU with nothing taken elapses exactly
     one CCK and is offered no instruction;
  5. **clause (iii)** — unchanged.
  The header carries the full three-clause contract, the Table 6-3
  priority note, and — at the poll itself, in `am_machine.c`, where it
  will be needed — the obligation on whoever adds a **second**
  boundary-pending source to implement Table 6-3's ordering rather than
  assume this code already does.

- **`CMakeLists.txt`** — the `test_machine_boundary_poll` executable,
  its `target_link_libraries`, its `add_test`, and its
  echo/COMMAND/DEPENDS entries in `verify`; R0353 appended to the
  COMMENT. One deviation from copying the existing pattern verbatim,
  recorded because it looks arbitrary otherwise: the echo line reads
  "Clause ii", not "Clause (ii)" — parentheses in a `cmake -E echo`
  string break the generated `/bin/sh` command (`Syntax error: "("
  unexpected`), and no existing echo line in this file uses them.

## Not modified

`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_status.h` (no new status code), `am_timing.h/.c`,
`src/hal/**`, `src/bootstrap/**` are at **zero diff**. So is every
`tests/machine/test_cpu_*.c` **except one**, `test_cpu_timing_exposure.c`
— a disclosed, unforeseen revision with a single cause, recorded in
`tests/README.md` and `docs/README.md` Sec 1.

No Raspberry Pi-specific code is introduced; nothing here touches the
HAL boundary. `src/machine/` remains free of dynamic allocation and of
function pointers outside ADR-0007's own dispatch table.
