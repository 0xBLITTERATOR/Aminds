# R0352 — Test Contribution

Written BEFORE the implementation (Manifest Sec 5.1/5.5), against
`specs/validation_strategy.md` and the binding traces in
`specs/timed_bus_path_semantics.md` Sec 5.

**New file:** `tests/machine/test_machine_timed_bus.c` — 857 lines, the
validation strategy's eleven behavioural tests plus one
argument-validation function for the surface this Release adds, **124
checks**. Every one of them passed on the first run, with no correction
to any assertion — the strongest available confirmation that the
normative numbers were derived from the specification rather than read
back off the implementation.

The eleven, and the numbers each pins:

1. **Obligation (f)** — `memory.bus == &m.bus`, the bus wired to this
   machine's own timing and chipset, a stepped fetch really consuming
   grant slots, and a bench `am_memory_t` with `bus == NULL`.
2. **Reset, the NORMATIVE trace** (ADR-0015 Decision 4) — `cck == 20`,
   `hpos == 20`, `vpos == 0`, `frame == 0`, no debt, no carried count,
   the CPU still publishing `NONE`; wiring bit-identical across reset;
   idempotence under state equality.
3. **NOP charging** — one step from an even boundary is **exactly 2
   CCK**; two back-to-back NOPs are 4 CCK (F-6's full-speed alternate
   slots, no wait).
4. **BSR.B and the parity wait** — the BSR.B step charges **exactly 9
   CCK** (3 granted word cycles = 6, remainder 3) and leaves an ODD
   boundary; the following NOP step charges **exactly 3** (one
   parity-denial CCK plus its own 2). H-3's wait observed on top of a
   documented total.
5. **The 32-bit split** — two grants, 4 CCK when phased and **5 when
   mis-phased** (one denial, not two: each cycle is tested separately);
   and the ORDER, made observable by a documented bench fault injection
   that fails the second grant, leaving the HIGH-ORDER word at the LOW
   address and the second word untransferred. That check distinguishes
   Alternative C2 from C1 — under C1 nothing would have reached storage.
6. **X-C6** — the deep-EA Group-0 case charges **exactly 28 CCK**, the
   time actually granted (14 word cycles), against a published 50 clocks
   = 25 CCK; the test also asserts that the published cost really is the
   smaller one, so it exercises the negative-remainder branch rather
   than passing through it.
7. **The failure contract (D6)** — an undecoded `0xA000` returns
   `AM_ERROR_OPCODE_NOT_IMPLEMENTED`, the granted fetch stays charged
   (2 CCK), no remainder, the CPU byte-for-byte untouched, and a retry
   fails identically for the same 2 CCK.
8. **The odd-`n` branch (D5(ii))** — `am_bus_instruction_boundary(bus,
   5)` is refused, having charged **only the settle** (2 CCK) and
   cleared nothing; `4` on the same bus is accepted and charges no
   remainder. The same function also records, out loud, that Decision
   5(i)'s refuse-to-charge branch is structurally unreachable today, and
   asserts the positive fact instead: a real step publishes a usable
   kind and an even `n`.
9. **The storage sextet** — six accesses on a fully wired machine
   advance **no** machine time and grant nothing; the timed path reads
   back exactly what the untimed path wrote.
10. **Bench invariance** — spot re-assertions only; the real guarantee
    is the ~48 untouched existing suites.
11. **Determinism as state equality (D8)** — two machines stepped 1,000
    times are state-equal, wiring sound per instance, and their wiring
    pointers genuinely differ, which is why the old cross-instance
    memcmp cannot be the assertion.

**New file:** `tests/check_bus_discipline.sh` — 2 checks, wired into
`verify` beside `check_no_dynamic_allocation.sh`: `am_cpu.c` contains
zero calls to `am_memory_storage_*` (ADR-0015 Decision 13(i)), and
`am_chipset.c` contains zero references to `am_cpu` (ADR-0013 Decision
5's structural confirmation, traced in code).

## Revised frozen suites (disclosed, with their distinct causes)

**`tests/machine/test_machine_skeleton.c`** (+2 checks, 22 → 24). Cause:
the Gate 0 wiring-pointer collision finding / ADR-0015 Decision 8. Its
two cross-instance whole-struct `memcmp`s become a state-equality helper
plus wiring topology assertions. Nothing else in that suite changed — a
`bus.initialized` line was added to `test_subsystem_isolation`,
considered, and **removed again**, because it is not on the disclosed
revision list and the new suite already asserts it.

**`tests/machine/test_timing_master_clock.c`** (+8 checks, 127 → 135),
with THREE distinct causes recorded separately in the file's own header
rather than conflated:

- *cause (a) — R0325's own C7 declaration, exactly as foretold*:
  `test_machine_step_is_one_cck` → `test_machine_step_is_one_instruction`
  (100 NOP steps, 2 CCK each) and `test_machine_runs_one_pal_frame`
  (rewritten around a BRA.B self-loop; the frame boundary now falls
  INSIDE a step, so the overshoot is bounded rather than zero, and the
  bound is asserted);
- *cause (b) — ADR-0015 Decision 8, which C7 did NOT foresee*:
  `test_machine_stepping_is_deterministic` moves to state equality;
- *cause (c) — ADR-0015 Decision 9, outside the per-step declaration's
  scope*: `test_machine_reset_returns_time_to_the_origin` →
  `test_machine_reset_ends_at_the_documented_reset_cost`, asserting
  `cck == 20`. Rewritten, not replaced (R0345's precedent): the fact it
  fixed — reset puts machine time in a known, documented place —
  survives in its new form.

## Two test-authoring bugs, recorded rather than silently corrected

1. `seed_nop_machine(&a, 512u)` asked for more NOPs than the 1,024-byte
   interim backing store can hold from `0x100`: only 384 fit, the
   surplus storage writes were correctly rejected, and the run ran off
   the end of memory at step 384. Caught by the suite's own
   "every step returns AM_OK" check. Fixed to 384 NOPs / 300 steps, and
   the constraint is now written into the helper's doc comment.
2. The same test then asserted `300 steps == 600 CCK`, which was wrong
   for a real and interesting reason — see `docs/README.md`. The
   assertion is now derived rather than assumed, and carries an
   independent `vpos` cross-check of its own correction.

## Gate-4 scans (ADR-0015 Decision 5's contract)

Run as scans over `src/machine/am_cpu.c`, which is at zero diff. Exact
commands and results are in `host/validation_report_template.md`:
**1,080 assertions each, zero odd `n`, zero invariant violations** —
covering all 980 `am_cpu_timing_cell_t` constants, both coefficients of
all 50 `am_cpu_movem_timing_t` constants, and the Table 8-7 register
formula exhaustively over its whole count domain.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.
