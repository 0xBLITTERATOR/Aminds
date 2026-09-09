# Denise cost — research charter (Q-DN-COST opened as research)

**Mandate (Francesco, 2026-09-09):** open a research release to attack and
reduce Denise's cost, under two hard constraints — **determinism** and the
**Manifest** — and evaluate **multicore parallelism** among the solutions.

**What this supersedes (his authority, §6.3):** Q-DN-COST was RESERVED on
2026-09-08 (trigger: Historical Boot or real software < 1.15×) and multicore
was on HOLD. Both are superseded *for this research's scope*: Q-DN-COST opens as
a research activity, and multicore is evaluated *within it, for Denise only*.
The reservation's reasoning (the largest and most fidelity-sensitive lever) is
not overturned — it is why this is RESEARCH, not a release.

**Nature:** Roadmap §6 research — no Gates, no Freeze, **no code on main**;
prototypes live on scratch branches and may be discarded. Any strategy that
survives becomes a *candidate ADR* for Francesco to ratify (§6.3, §7.5).

## The question

Denise's in-window per-colour-clock cost is the model's single largest compute
term: **~204 cyc/CCK, ~31% of the run on the Cortex-A72** (`den:window`, target
Boot 3, 2026-09-08), ~40% with border/vclosed. Can it be reduced —
**bit-identically, at every colour clock, within the Manifest** — and if so, by
which strategy, single-core or multicore, at what cost?

## Hard constraints (pre-declared; a violation is FAIL, not a trade-off)

1. **Determinism.** The result is identical to today's model at **every colour
   clock**, independent of core count, execution order, scheduling or repeated
   runs: `Result(1 core) == Result(N cores) == Result(run k)`. The oracle is the
   existing machinery — the frozen goldens (busy 134,784,170 CCK, rulez
   134,782,603, `busy_real`, the `denise_state_*` per-clock goldens), the
   published-contract record (`cck clxdat den_hold den_units den_out …`), and
   the cross-instance `am_chipset_t` memcmp — plus a two-configuration / repeated-
   run equality check for any multicore prototype. No tolerances.
2. **Manifest.** §7.3 Historical Fidelity first — every Denise convention decided
   against the AHRM (C-DN1…C-DN8, C-DS9, C-CX*) stays; §7.2 No Magic; §6.4 No
   Fabricated Knowledge; §6.3 architecture changes only by ADR; §4.5.1 the
   operational criterion is **1.15×** (real-time execution is fidelity);
   ADR-0016 C10 no heap on target. Skipping or approximating Denise's work is
   NOT a candidate.

## Where the cost is (first measurement, host, 2026-09-09)

See `findings.md` §1. Method: `-O2 -pg` with `__attribute__((noipa))` on the
Denise functions (plain symbols — `noinline` alone let GCC emit IPA clones that
gprof misattributed). On `busy_real` (representative):

| function | self % of run | calls | what it is |
|---|---:|---:|---|
| **`den_tick` (own body)** | **~27%** | 135M (1/CCK) | the per-CCK core: six-plane serialiser shift, `den_hist`, priority, the hold, the four-period emit |
| `den_colour` | ~6% | 312M | colour/code lookup (partly call overhead) |
| `den_sprites` | ~5% | 539M | sprite mux (partly call overhead) |
| `den_collide` | ~5% here, **~0 shipped** | 539M | the R0443 LUT — the 5% is mcount/call overhead; the target measured it free |
| `den_load` | ~0% | 9.7M | bitplane load |

Denise total ≈ 43% (matches the A72's ~40%). **The target of this research is
`den_tick`'s own per-CCK body** — not the callees. Busy and busy_real differ
little here (25.8% vs 27.4%): the serialiser cost is largely content-
independent, unlike collision was.

## Strategies to evaluate (each judged against the constraints)

- **S1 — Single-core: reduce `den_tick`'s per-CCK body, exactly.** Process the
  four hires periods of a CCK as a unit (batch the serialiser shifts), hoist
  per-line invariants (BPLCON/scroll) out of the per-CCK path, a **per-LINE**
  Denise-idle mode (R0439's per-CCK fast path regressed by +24 cyc; per-line is
  the untried form), a tighter emit. Exact by construction; golden-verified.
  Cheapest to try, zero architecture change.
- **S2 — Deferred per-line Denise (single-core).** Record the per-CCK register
  writes Denise consumes (COLORxx, BPLCON*, sprite regs — CPU and Copper) with
  their CCK stamps, and **replay Denise per line in one tight pass** instead of
  interleaved per CCK — the structure mature emulators use. Deterministic (a
  pure function of the event log) and it removes per-CCK dispatch overhead. The
  crux is the *dependency analysis*: any Denise-observable state the CPU can
  READ mid-line (CLXDAT — per-period-exact by ADR-0039) forces the deferral to be
  exact at the CCK of the read (a bounded replay horizon). Is that dependency
  semantically inevitable or organisational? That question decides S2.
- **S3 — Multicore: S2's deferred Denise on a helper core.** The event log is
  the only coupling (one-way, per line); the model core never waits except at a
  bounded horizon. Determinism holds if the helper computes a pure function of
  the log AND every CPU-observable read is still exact at its CCK (the same
  horizon design as S2). Costs to count honestly: bare-metal SMP bring-up (core
  wake, per-core MMU/stack, coherency, barriers), the recorded SPSC-boundary and
  N4 residuals, and Amdahl — Denise is ~31-40% of the run, so the ceiling is
  bounded before sync is even counted. S3 is evaluated only on top of an S2 that
  works single-core.
- **Not candidates:** per-CCK fast paths (regressed, R0439); anything that
  skips or approximates pixel work (fidelity).

## Method (measure first, host first, target last)

1. Finer split INSIDE `den_tick`'s body (temporary instrumented build): which of
   serialiser / priority / hold / emit dominates.
2. Dependency analysis for S2/S3: enumerate every Denise input written per CCK
   and every Denise output readable per CCK; classify each dependency as
   inevitable vs organisational.
3. Prototype S1 on a scratch branch → goldens bit-identical → host gprof
   speed-up (the same discipline that measured R0442/R0443).
4. S2 feasibility (the horizon), then S3's cost model (QEMU sync costs labelled
   `MEASURED ON QEMU/M1`, A72 `TO VERIFY`).
5. Target PMU (`den` class) confirms any surviving strategy's magnitude on the
   A72, batched into a target session.

## Deliverable and pre-declared reading

`research/Denise_Cost/report.md`: a decision matrix (strategy × determinism ×
measured speed-up × overhead × complexity × fidelity risk × A72 viability), and
**one recommendation or INSUFFICIENT EVIDENCE**. A strategy is a *candidate*
only if: goldens bit-identical (all of them), a real host reduction of
`den_tick`'s cost, Manifest-clean, and — for S3 — the sync cost measured, not
assumed. Negative results are results and are reported. The candidate, if any,
goes to Francesco as an ADR; nothing here changes main.
