# R0443 — Denise collision LUT (Q-DN-COST / Lever B)

**Status:** **SHIPPED — merged to main 2026-09-08 by Francesco's decision.**
ADR-0051 RATIFIED; Gates 3-4 complete; bit-identical (exhaustive equivalence
1.07B cases + goldens + verify green). Francesco chose to ship for the
representative-content win — **busy_real ~+18% (6.12×→7.45×)** at zero fidelity
cost — accepting the ~1% micro-regression on the uniform busy guest (the guest
known-unrepresentative for collision, F-2). The earlier ~2× projection was
RETRACTED (it rested on a -pg/-fno-inline profiling artifact; den_collide is not
~50% in the shipped -O3 -flto build). **A72 magnitude to be confirmed in the
batched target session** (single-session plan). `docs/gate4_result.md`. Opened
2026-09-08 as Q-DN-COST / Lever B (ADR-0047 D4,
>>>>>>> release/r0443-denise-collision-lut
ADR-0049 D5/D6), the model-side Denise cost the profiling campaign located:
`den_collide` (collision detection) is ~47-50% of the whole model run
(`research/Host_Function_Profile/findings.md`, cross-checked). **Milestone:**
Custom Chipset. **Design owner:** ADR-0039 (Denise collisions); ADR-0051 amends
its implementation only (semantics and CLXDAT bit-identical). **Model policy:**
Opus for Gate 2 (a performance restructure of ratified collision logic —
rule-13). **Ground truth:** ADR-0039's collision rules and the CLXCON/CLXDAT
field layout; the measured hotspot.

## Objective

Replace `den_collide`'s per-pixel branchy computation (six-plane loop, four
sprite groups, six sprite-pair checks — run ~135M+ times a run) with a
precomputed lookup, `hits = hits_lut[(cpf_lut[code] << 4) | sp_lut[present]]`,
producing **bit-identical CLXDAT every colour clock**. The tables are derived
from ADR-0039's own logic and rebuilt eagerly whenever `clxcon` changes. This
collapses the model's single largest compute term toward a load+OR.

## Scope

IN (as ADR-0051 stands after Gate 2): the three tables (`cpf_lut`/`sp_lut` per
machine, `hits_lut` constant) and the eager rebuild helper called from both
`clxcon` writers (register `:1508` and reset `:876`); `den_collide` becoming
table-driven (window guard and `clxdat |= hits` unchanged); the exhaustive host
equivalence test (preserved-function oracle, ~1.07B cases) plus the
state-machine tests (reset→$0001; write-then-same-tick); the `sizeof` sweep; the
ADR-0039 implementation annotation.

## Exclusions

The collision SEMANTICS (ADR-0039 decisions/conventions — unchanged); the other
Denise functions; the CPU, bus, display path; the DENCOL PMU slot (used, not
changed). No heap (ADR-0016 C10).

## Constraints

§7.3 (fidelity first — bit-identical CLXDAT; §7.3 also puts determinism/
architectural-correctness above performance, which drove the eager-rebuild
choice); §7.2 (tables derived from stated logic, not magic); §6.5 (`den_collide`
+ tables only); §6.4 (every citation carried); ADR-0016 C10.

## Expected behaviour

CLXDAT identical at every CCK (collisions are invisible on screen; the eight
bands and every golden are unchanged). Host gprof: `den_collide` self-time
collapses from ~50% toward the load+OR floor; the busy-guest ratio improves.
*Projection (ESTIMATED, host gprof will measure; A72 TO VERIFY):* busy-machine
~1.6-2.0× (from 1.25×), busy+output toward ~1.8-2.0× — RTF-3's margin widens
well past 1.25×.

## The D6 exception (Francesco's, recorded)

ADR-0049 D6 kept Q-DN-COST closed to code until a TARGET re-measure. Francesco
granted a **one-time, recorded exception** (2026-09-08) to proceed on the HOST
measurement, because this lever is exact (cannot regress), exhaustively
provable on host, and host-measurable — the target only confirms the A72
magnitude (single-session Image B/C), it is not a safety gate here. The
exception is for THIS release only; D6 stands for any future model lever.

## Completion criteria

Gate 0 (done); Gate 1 (ADR-0051 + spec at ratification); Gate 2 (blind Opus,
PASS WITH CONDITIONS, all applied — ratification is Francesco's); Gate 3 (the
tables + eager rebuild + table-driven `den_collide`, the host tests); Gate 4
(verify; exhaustive equivalence PASS; goldens bit-identical; host gprof shows
the collapse; bounds; `sizeof` sweep); Gate 5 (freeze on the host evidence; the
A72 magnitude confirmed in the batched target session, which also closes D6).

## Gate plan

- **Gate 0 (2026-09-08, complete):** `docs/research_gate0.md` (F-CL1…F-CL5).
- **Gate 1 (2026-09-08, complete):** `docs/adr/0051-denise-collision-lut.md`
  (PROPOSED); spec at ratification.
- **Gate 2 (2026-09-08, complete):** blind Opus — PASS WITH CONDITIONS
  (0B/4C/4m, all applied). `docs/gate2_review_attempt1.md`. Awaiting
  ratification.
- **Gate 3:** implement (host-first, per the D6 exception).
- **Gate 4:** verify + exhaustive equivalence + gprof win; bounds.
- **Gate 5:** freeze; target confirms A72 magnitude + closes D6.
