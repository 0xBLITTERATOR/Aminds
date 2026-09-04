# R0433 — Denise quiescence gate (RTF-3, second release)

**Status:** **FROZEN (Gate 5), 2026-09-04.** Gates 0–5 complete.
ADR-0042 ratified and implemented per D1–D5; merged to main at 7b5834b;
verify 28,462 / 0 (`test_denise_quiescence` 136 checks; twenty-four
goldens under `tests/machine/frozen/`; structural check 15). Host-side;
the target figure is owed to RTF-3's shared campaign (Francesco's). The
clean ratified ADR text was produced at this gate; the attempt history
is `docs/adr_history.md`. **Date opened:** 2026-09-04, in
parallel with R0432 under Francesco's decision that RTF-3's design
work does not wait for the RTF-1 session. **Milestone:** Real-Time
Fidelity Recovery, RTF-3. **Design owner:** the Denise ADRs
(ADR-0037/0038/0039) — this release's Gate 2 is the Denise owner's
review, per Prompt 2 rule 4. **ADR:** ADR-0042 (Gate 1), blind-reviewed
(Gate 2), ratified before implementation; amends ADR-0037 D3/D5/D6 (and
D3's line-boundary rendering), ADR-0038 D3/D5, ADR-0039 D3 and D4's
"no early-out" row, in place. **Model policy:** Opus for Gates
2 and 3. **Ground truth:** the R0427–R0429 records' findings (F-DN4,
F-DN5, F-DN17, F-DS8, F-CX2) and the model's own ratified engine. Gate
0 record: `docs/research_gate0.md`.

## Objective

Stop running the per-period pixel pipeline on colour clocks on which
its outputs are constants — no serializer loaded, no history bit set,
no sprite armed or shifting — and write those constants directly, with
**no observable difference at any instant**: identical Display
Representation lines, identical CLXDAT between any two ticks, identical
HAM hold, identical resume when data arrives.

## Scope

IN (*as ADR-0042 stands after Gate 2 attempt 2 — this paragraph
outranks the ADR under §11.1 and was swept accordingly*): the two
derived quiescence flags (no cached collision constant — a closed form
inside `den_collide`); their invalidation inside `den_load` and at the
SPRx register case; the playfield flag re-derived at the end of every
tick, the sprite flag at the end of the `hpos == 0` tick; the skip
paths INSIDE the per-period loop and its two helpers (no gated clock
above the loop); the fifteenth structural check; the Denise-state
golden generated from the pre-change build; the host figure; the ADR
annotations (ADR-0037 D3/D5/D6 and D3's line-boundary rendering,
ADR-0038 D3/D5, ADR-0039 D3 and its "no early-out" register row).

## Exclusions

Any change to the pipeline's arcs, taps, colour selection, priority or
collision rules; the per-line publication contract (ADR-0037 D5,
C-DN8 — untouched); the presentation side; every other engine; the
build reserve; the target measurement (RTF-3's campaign, Francesco's).

## Constraints

§7.3, §6.4, §7.2, §6.5; determinism (flags are pure functions of
state, asserted); invariance: the R0427/R0428/R0429 suites (playfield,
sprites, collisions) unchanged and green; the R0431 suite unchanged.
The gate is an equivalence, proven by the golden, not asserted.

## Expected behaviour

The R0362 guest (window open, no custom register written at all) runs
both skip paths throughout: host `timed68k` falls by most of the `NO_DENISE`
variant's 42 ns/CCK; the three listings and the three suites produce
byte-identical Denise-state goldens; CLXDAT still reads $0001 from
reset and re-sets on the clock after each read while the window is
open; Kickstart-style displays (BPU ≠ 0 with data) run the ungated
clock exactly as today.

## Completion criteria

Gate 0 (complete); ADR reviewed and ratified; Gate 3 with goldens
generated before the edit; Gate 4 green; Gate 5 freeze with the host
figure and the campaign hand-off.

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-04, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-04, complete):** ADR-0042 drafted.
- **Gate 2 (2026-09-04, in progress):** attempt 1 blind Opus (the
  Denise owner's review) — FAIL with bounded remediation: B-1 the
  BPL1DAT invalidation at the wrong site (`den_load` has two callers —
  the gate would have blanked DMA-fed displays); B-2 `spr_out` missing
  from the sprite predicate; B-3 the top-of-tick gate tripped four
  structural guards — the gate moved inside the loop and its helpers;
  C-1–C-12 applied; the collision constant replaced by a closed form.
  Attempt 2 — PASS WITH CONDITIONS (all fifteen prior items verified
  closed; C-1–C-10 applied: the playfield flag exact per clock, the
  sprite flag at the end of the boundary tick, HAL untouched by
  measurement, a fifteenth structural check, the release document and
  F-DQ4 swept). **Handed to Francesco for ratification.**
- **Gate 3 (2026-09-04, complete):** Opus on
  `release/r0433-denise-quiescence-gate` (cut at 026a8d8): e0cfef8 the
  suite and 23 goldens from the unmodified engine, d9381e4 the gate,
  87c39ec scenario (iv-b′) — added when the `spr_out` and top-of-tick
  mutations survived every listed scenario — f6f11f8 mutations/sweep/
  annotations/notes; eleven mutations caught; two test-authoring bugs
  recorded; deviations D-1–D-5. Notes: `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-04, complete):** independent verify 28,462 / 0;
  obligations mapped; host proxy re-run 3.233 s; bounds audited. Report:
  `tests/host/validation_report.md`.
- **Gate 5 (2026-09-04):** FROZEN. Merged to main (7b5834b). Clean
  ADR-0042 text; `docs/adr_history.md`; state file: opener, the ADR-0039
  "no early-out" row annotated, the RTF-3 measurements row, §3d row,
  ledger.
