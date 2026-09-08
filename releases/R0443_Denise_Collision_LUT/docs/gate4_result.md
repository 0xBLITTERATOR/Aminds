# R0443 (Denise collision LUT) — Gate 3/4 result (host)

**Branch:** `release/r0443-denise-collision-lut`. **Status: implemented,
bit-identical, MEASURED — the win is workload-dependent, and the pre-declared
busy-guest gate does NOT pass; disposition is Francesco's.**

## Fidelity — bit-identical (exhaustively)

- `test_collision_lut` (in `verify`): the LUT path == the preserved pre-R0443
  `den_collide` oracle over a broad clxcon sample × full code×present, and
  `--full` confirms it over ALL 2^16 clxcon × 64 × 256 = 1,073,741,824 cases.
  The reset→CLXDAT $0001 and write-then-use state machine pass (Gate 2 C1/C2).
- The frozen guest goldens are bit-identical: rulez (26,916,013 steps /
  134,782,603 CCK) and busy (26,885,971 / 134,784,170) — CLXDAT is in the
  published contract these check. `verify` green.

## Performance — MEASURED ON QEMU/M1, `-O3 -flto`, busy-guest wall clock

| guest | no-LUT | LUT | Δ |
|-------|-------:|----:|---|
| **busy** (uniform playfield — the RTF-3 normative referent) | 7.661× | 7.582× | **~1% SLOWER** |
| **busy_real** (non-uniform, the representative guest, ADR-0049 D6) | 6.116× | **7.449×** | **~+18% (1.22× model)** |

## The honest correction

My earlier projection (~1.6-2.0×, "den_collide ~50% of the model") was **wrong**.
That ~50% came from the `-O2 -pg -fno-inline` / Denise-noinline gprof builds,
where `den_collide`'s ~135M+ per-period calls carried function-call + `mcount`
instrumentation overhead — an artefact, not the shipped cost. In the shipped
`-O3 -flto` build the compiler inlines `den_collide` and hoists the
clxcon-invariant work, so its real cost is far below 50%. The LUT therefore:

- **wins ~18% on real bitmap content** (busy_real), where the branchy per-pixel
  loop actually runs — the collision cost the busy guest hides (F-2), exactly
  why ADR-0049 D6 required the representative guest;
- **does NOT help, and is ~1% slower, on the uniform busy guest**, whose
  degenerate playfield takes den_collide's cheap `code=0/present=0` closed form
  (3 register ops), which the LUT's two dependent memory loads cannot beat.

## Disposition — Francesco's (pre-declared gate vs representative win)

The pre-declared acceptance (D3 ship rule / D4) centred the **busy guest**
("ships iff not a regression; the busy-guest ratio improves"). On the busy
guest the LUT is a ~1% regression → **by the pre-declared gate, R0443 does not
pass.** But that gate is on the guest known to be unrepresentative for collision
(F-2), and on the representative guest the LUT is a clear ~18% win at zero
fidelity cost. Reconciling these — ship for the real-content benefit (accepting
the busy-guest micro-regression, or re-reading the referent for this lever), or
hold to the busy-guest gate and not ship — touches the pre-declared criterion,
so it is Francesco's, not the session's, to decide. The measurement stands
either way; the target session (batched) would confirm the A72 magnitude.

Kernel: not byte-identical (model changed); `sizeof(am_machine_t)` 1,319,336
(all three sites updated). No heap; `check_no_dynamic_allocation` green.
