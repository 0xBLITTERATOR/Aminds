# R0445 — Gate 0 research record (pointer record)

**Nature of this record.** R0445 decides **no hardware fact**: it consolidates
two implementation-only restructurings of code whose behaviour is fixed by
ratified ADRs (ADR-0037 D3/D4, ADR-0042 D3). The Gate 0 protocol's two source
families (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`) therefore apply as
follows — stated, not skipped: (1) **completeness** is a complete enumeration
of the *ratified decisions and conventions the change touches*, each with a
disposition, since those ADRs — not the AHRM corpus — are this release's
ground truth; (2) **source weighting** is trivial: one authority level (the
ratified ADRs), plus the research record for the measurements. The research
that produced the changes is `research/Denise_Cost/` (charter + findings),
opened by Francesco 2026-09-09 under the constraints determinism + Manifest.

## Findings

- **F-DH1 — Where Denise's cost is (findings §1, §6, §8).** `den_tick`'s own
  body ~27% of the host run (gprof, `noipa`); at `-O3 -flto` by differential
  probes: sprites ~6%, emit stores ~4.5%, shift-register loops ~1.7%, colour
  decode ~1.3%, the rest diffuse per-period overhead. On the A72:
  `den:window` 204.3 cyc/CCK, ~31% of the run (Boot 3, busy_real,
  `releases/R0443_Denise_Collision_LUT/tests/target/03-…busyreal.log`).
- **F-DH2 — S1 is exact by construction (findings §4).** Steps 1–3 are two
  shift registers per plane driven by values constant within the colour
  clock (`hires/bpu/pf1h/pf2h`, sampled once by ADR-0037 D3's own design);
  advancing them once by four is the same as four times by one, provided the
  run-dry-mid-clock case (`k = min(nshift, den_sr_left)`) and LORES's held
  odd periods (D3 case B) are reproduced — they are. Proof: the
  `denise_state_*` per-clock goldens record `den_out` and `den_sr_left` every
  colour clock, plus every frozen guest and the memcmp (findings §5).
- **F-DH3 — S1b is exact by construction (findings §7).** `den_colour`'s
  path conditions read `bplcon0`/`bplcon2`, which cannot change between the
  periods of one colour clock (writes land at colour-clock granularity before
  `den_tick` in ADR-0037 D6's order). The per-period reload was
  aliasing-forced (the loop stores through `chipset`), not semantic. HAM's
  `den_hold` is the one per-period input and stays per period.
- **F-DH4 — Measured (findings §8's reconciled table; this release's Gate 0
  measurement).** Separately: S1 −1.7% (§8; §5's own first table reads ~1.6%
  against its own baseline), S1b −1.3% (busy_real). **Together on the
  consolidated branch (`release/r0445-denise-pipeline-hoists`, rebased on
  main 1826cc62): busy_real 5.118 → 4.892 s (−4.4%; 7.42× → 7.77× real
  Amiga speed for 38.001 s of Amiga time), busy 5.073 → 4.858 s (−4.2%;
  7.49× → 7.82×), medians of 4 interleaved runs, every R0445 run below every
  main run.** `MEASURED ON QEMU/M1` (4 vCPU guest on Apple Silicon),
  `-O3 -flto`; A72 `TO VERIFY`. The three deltas were taken against three
  different baselines in three QEMU sessions, so "combined > sum" is an
  inference (aliasing, §7), not a measurement. Recorded caveat: R0439 was
  host-neutral (−0.6% busy) and regressed on the A72 by adding a per-period
  branch; S1/S1b add none and remove per-period work, but the A72 sign is
  still a measurement, not an inference (ADR-0053 D4's two-arm rule).
- **F-DH5 — The touched ratified text, enumerated with dispositions.**
  ADR-0037 D3 step 1 (cases A/B, C-DN5) — *form changes, values identical*;
  D3 steps 2–3 (the 6 = F-DN7/C-DN10, 2·d = C-DN9/F-DN3, BPU mask
  F-DN2/C-DN3, 64-bit history) — *form changes, values identical; comments
  restored in code*; D3's "four periods per colour clock" — *unchanged, the
  tail is still per period*; **D3's Gate 3 rendering R-4** (`0037:278-281`,
  "BPLCON0/BPLCON2/the palette per period … no writer runs between two
  periods of one colour clock") — *its second clause is the ratified ground
  of D2; its first clause becomes "the palette per period": annotated in
  place*; **ADR-0037's 2026-09-04 R0433 annotation** (`0037:340-356`, "steps
  1, 2 and 3 now sit under ONE SKIP … both INSIDE the per-period loop …
  nothing moves above the loop") — *falsified for steps 1–3 by D1: annotated
  in place*; D4 (order of the four colour paths) — *encoded in `cpath` in the
  same order; body unchanged*; D6 (engine order) — *untouched*; ADR-0042
  D1/D2 (the flags; the "not invalidated" list for BPLCON0/1/2) —
  *untouched, and the list survives: under quiescence `den_colour` is not
  called*; D3 ("nothing moves above the loop", `0042:194`) **and its "Per
  period q" code sketch** (`0042:199-218`) — *amended for steps 1–3 only:
  the shift block moves, the tail does not; the sketch is illustrative and
  now stale for those steps and for the `den_colour` signature it shows*;
  alternatives (G) and (J) — *stay rejected; neither is this change*;
  **ADR-0047's lineage sentence** (`0047:240-243`, "the decision ADR-0042 D3
  already took for steps 1-3 — 'one guard over steps 1, 2 and 3, inside the
  per-period loop'") — *falsified for steps 1–3 by D1 exactly as ADR-0042 D3
  is: annotated in place; its `:341` ("the shape ADR-0042 chose for steps
  1-3 is kept for steps 4-5") stays true of the tail; ADR-0047 D2 (withdrawn,
  unshipped) would have to be re-derived on D1's shape if ever re-opened —
  ADR-0053 Future implications*; ADR-0038 D8 / ADR-0039 D5 single-site
  checks — *unchanged, 15/15 pass on the branch*; ADR-0051 — *untouched*
  (`den_collide` and its tables are not in the diff); ADR-0026/0038/0039/
  0051's other mentions of `den_tick` — *all about the tail, untouched
  (attempt 2's sweep)*. With ADR-0047 added the enumeration is believed
  complete (two blind sweeps).
- **F-DH6 — Dependency analysis / model policy.** No new architecture, no new
  state, no header change (`sizeof(am_machine_t)` 1,319,336 held), no new
  PMU slot, no golden regenerated. Escalation: Gate 2 to Opus by the R0443
  precedent (a performance restructure of ratified, fidelity-critical pipeline
  logic — rule 13); Gate 3 on the main session (no new mechanism).

## What Gate 0 does not claim

- That this closes or moves RTF-3's reading: busy+output is already 1.18× ≥
  1.15×; the pacing release (R0444) is the one that closes it.
- That this is the Denise lever: the research's conclusion (findings §8) is
  that the headroom is structural (S2), and this release is housekeeping.
