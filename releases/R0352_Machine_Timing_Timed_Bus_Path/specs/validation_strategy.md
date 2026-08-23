# R0352 — Validation Strategy

## New suite: `tests/machine/test_machine_timed_bus.c`

1. **Obligation (f)**: after `am_machine_init`, `memory.bus == &m.bus`,
   bus wiring non-NULL and pointing into the same machine; a stepped
   instruction's fetch consumes grant slots (cck advances by the
   documented amount) — the no-bus posture exists only on the bench.
2. **Reset, normative trace**: after `am_machine_reset`,
   `timing.cck == 20`, `hpos == 20`, `cpu_word_cycles == 0`; wiring
   bit-identical across reset; reset idempotence under state-equality.
3. **NOP charging**: one step from an even boundary = exactly 2 CCK;
   two NOPs = 4 CCK (back-to-back full speed, F-6).
4. **Odd-remainder parity wait**: a BSR.B step charges 9 CCK
   (3 cycles = 6 + remainder 3); the following NOP step charges 3 CCK
   (1 denial + 2) — H-3's wait observed on top of documented totals.
5. **32-bit split order**: a `MOVE.L` source read's two grants occur
   low-address-first (observable via cck deltas at chosen parities).
6. **X-C6**: the deep-EA Group-0 worked example; step returns AM_OK,
   total charged = granted time, exact cck pinned.
7. **Failure contract (D6)**: an undecoded opcode (e.g. `0xA000`) —
   step returns the error, granted fetch time stays charged,
   deterministic on retry, no remainder.
8. **Odd-`n` branch**: direct call
   `am_bus_instruction_boundary(&bus, 5)` returns error, charges
   nothing beyond settle.
9. **Storage sextet**: seeding a composed machine via
   `am_memory_storage_*` advances no CCK; reads-back identical.
10. **Bench invariance**: an unattached `am_memory_t`'s six accessors
    behave exactly as today (spot re-assertions; the real guarantee is
    the untouched 48 existing suites).
11. **State-equality determinism**: two composed machines stepped 1,000
    times are state-equal (helper), wiring asserted per instance.

## Revisions to frozen suites (disclosed, each with its cause)

- `test_machine_skeleton.c`: the two cross-instance memcmps →
  state-equality helper + wiring topology/constancy assertions (cause:
  the Gate 0 collision finding; ADR-0015 D8).
- `test_timing_master_clock.c`:
  `test_machine_stepping_is_deterministic` → state-equality (same
  cause); `test_machine_step_is_one_cck` and
  `test_machine_runs_one_pal_frame` → rewritten for clause (iii) (the
  exact-CCK revision R0325's own Consequences and the test header
  forewarned); `test_machine_reset_returns_time_to_the_origin` →
  `cck == 20` (cause: ADR-0015 D9 — the revision OUTSIDE the per-step
  declaration's scope, disclosed per P2-C2(d)).

## Gate-4 exhaustive scans (D5's contract)

- Every published `n` even; every published cell `4·(r+w) ≤ n`
  (constant scan over `am_cpu.c`'s timing constants — script or test).
- The existing access-count harness already proves real word cycles
  never exceed published `r+w` except Group-0 pre-fault — cited, not
  duplicated.

## Structural checks: `tests/check_bus_discipline.sh`

- `am_cpu.c`: zero occurrences of `am_memory_storage_` (D13(i)).
- `am_chipset.c`: zero occurrences of `am_cpu` (D13 / ADR-0013 D5
  confirmation, participants-cannot-reach-CPU).
- Wired into the `verify` target beside
  `check_no_dynamic_allocation.sh`.

## Zero-diff list for R0352's Gate 4

`include/aminds/am_cpu.h`, `src/machine/am_cpu.c` (no CPU change in
R0352), `include/aminds/am_status.h`, `src/hal/**`, `src/bootstrap/**`,
`releases/` (other than this folder), `docs/adr/` (other than 0015),
every `tests/machine/test_cpu_*.c` suite. Expected non-empty:
`am_memory.*`, `am_machine.*`, `am_chipset.*`, `am_bus.*` (new),
`test_machine_skeleton.c`, `test_timing_master_clock.c`, CMakeLists.txt,
the new suite and script.

## Bare-Metal Target Validation

Not applicable — host-side only; nothing touches the HAL boundary.
