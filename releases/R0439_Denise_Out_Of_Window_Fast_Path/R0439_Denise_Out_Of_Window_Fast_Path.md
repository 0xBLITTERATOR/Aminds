# R0439 — Denise out-of-window fast path (RTF track, ADR-0047 D2)

**Status:** **CLOSED 2026-09-06 — IMPLEMENTED, MEASURED, NOT SHIPPED.** Gates 0-4 complete on `release/r0439-denise-out-of-window-fast-path` (head 2d3f591, kept, not merged); Gate 5 read the target figure under the rule written before the capture (`tests/host/validation_report.md` §4) and it says regression: the whole busy run ~5% slower (`tests/target/01-R0439_branch_PMU.log`, §6 of the report). ADR-0042 restored to its ratified text with the amendment recorded as alternative (J) and its full text in `docs/adr_history.md`; ADR-0047 D2 annotated as not adopted. The identifier is permanent (§10.1). **Opened 2026-09-06** by
ADR-0047's ratification ("R0439 è autorizzato ad aprirsi"). **Milestone:**
Custom Chipset — the Real-Time Fidelity Recovery track (RTF-3 open;
this is the first release of ADR-0047's recovery order, D5). **Design
owner:** the Denise ADRs (ADR-0037/0038/0039) and the Denise quiescence
gate's ADR-0042, which this release **amends** (a D3' guard) — the
amendment's substance was decided and blind-reviewed in ADR-0047 D2
(two Opus reviews; the second traced every path of the equivalence and
found no divergence); this release transcribes it into ADR-0042, proves
it, implements it and measures it. **Model policy (decided once, here):**
as R0433 — the same mechanism class, the same owner — **Opus for Gates 2
and 3** (rule-13 escalation: an amendment to a ratified Denise decision
with an equivalence proof), recorded under rule 14; Gates 0 and 1 ran
on the session's model, **Fable 5.1** (Francesco's own `/model`, a
session-start-class choice) — **a rule-13 deviation** (its third bullet
keeps Gates 0, 1 and 5 on Sonnet), **recorded under rule 14** as
ADR-0042's header records R0433's; Gate 4 on the session's model; Gate
5's model stated when it runs. **Ground truth:** the R0427–R0429 and R0433
records' findings, the model's own ratified engine, and the measured
per-class profile (`research/Platform_Output_Cost/pmu_profile.md`).
Gate 0 record: `docs/research_gate0.md`.

## Objective

On every colour clock on which **no hires period lies inside the
display window and both quiescence flags hold**, stop computing steps
4, 5 and 5c of Denise's per-period pipeline — the window compare, the
sprite merge, the collision step — and write the constants they would
have produced, with **no observable difference at any instant**:
identical Display Representation lines (colour, planar code, sprite
presence), identical CLXDAT between any two ticks, identical HAM hold,
identical publication at every `hpos == 0`. The fast path is ADR-0042
D3's guard extended from steps 1-3 to steps 4-5c under a wider
predicate — the same shape, the same proof.

## Scope

IN (*as ADR-0047 D2 stands, ratified — under §11.1 this paragraph and
ADR-0047 D2 outrank any later paraphrase*): the predicate
`den_pf_quiet == 1 && den_spr_quiet == 1 && no lores position of the
colour clock (2·hpos, 2·hpos+1) in [HSTART, HSTOP) with the vertical
window open`, evaluated **once per tick from the locals `den_tick`
already computes** (`hstart`, `hstop`, `vertical_open` — no new call,
no second spelling of node0071's rule); the four-iteration loop
**kept**; the single guarded three-store block and the single
`den_hold = rgb;` site **kept**; per period under the predicate,
`in_window = 0; code = 0; rgb = den_color[0]; merged = rgb; present =
0;` in place of steps 4, 5 and 5c, then the one store block and the one
hold assignment exactly as today; the `hpos == 0` publication block and
the two end-of-tick re-derivations untouched (the latter provable
no-ops under the predicate); the ADR-0042 amendment (a D3' decision,
plus D2's DIWSTRT/DIWSTOP register-list row restated: "read once per
colour clock by both paths, and gating the fast path"); a structural
check that the predicate is spelled once; the Denise-state goldens
(ADR-0042 D4's twenty-four, plus this release's five new scenarios
(ix)–(xiii) — twenty-nine in all) reproduced byte for byte from the
unmodified engine; the frozen R0362 and busy guests bit-identical; a per-line
comparison of the Display Representation between gated and ungated
builds over one PAL frame at two DIWSTRT settings; the host figure; the
per-class PMU target figures for `den:vclosed` and `den:border` as the
Gate 4 target measurement (Francesco's session).

## Exclusions

Any change to the pipeline's arcs, taps, colour selection, priority or
collision rules; any change to *when* a CLXDAT bit or a Display
Representation line is written (dossier §8's named §7.3 inversion — D2
changes neither); the collapsed-loop variant (ADR-0047 A8, rejected —
returns to Francesco only as an explicit proposal); Denise's in-window
cost (Q-DN-COST, ADR-0047 D4 — its own question, its own trigger); the
presentation side and the output copy (ADR-0047 D3 — the display
release's); the time-advance mechanism (ADR-0013 D1, ADR-0015 D4/D5 —
untouched by ADR-0047 D1); every other engine; the RTF-3 closure rule
(unchanged, D5).

## Constraints

§7.3 (fidelity first: equivalence proven, then measured; the projection
is not a claim), §6.4, §7.2, §6.5; determinism (the predicate is a pure
function of state already computed per tick); invariance: the
R0427/R0428/R0429/R0431/R0433 suites unchanged and green; the seven
structural checks ADR-0047 D2 names — (6), (8), (10), (11), (12), (14),
(15) — untouched; `check_denise_structure.sh` (6)'s research-block
exclusion (pmu_profile.md) unchanged. The gate is an equivalence,
proven by the goldens and the per-line comparison, not asserted.

## Expected behaviour

The busy guest (DIWSTRT `$2C81`, DIWSTOP `$2CC1`): the fast path fires
on the 17.95% of colour clocks with the vertical window closed and on
that part of the 23.86% border on which both flags hold (the playfield
flag re-derives per tick, the sprite flag per line — liveness late by
at most one line, never safety); the Display Representation of every
line is byte-identical to the ungated build; CLXDAT identical at every
inter-tick instant; the twenty-nine Denise-state goldens (the
twenty-four plus the five new) and both frozen guests reproduce. Measured bound on the target: ≤ 9.0% of the
busy run (3.75 + 5.24); *projection, to be replaced by the target
figure:* ~5.5% recovered (a 25-30 cyc/CCK fast path against 70-74) —
busy ≈ 1.32×, busy + the present output ≈ 1.22×; the next re-measure
(D5's order) reads busy alone, and the rule is read only after the
display release (D3).

## Completion criteria

Gate 0 (this record, under the Gate 0 protocol's two families); Gate 1
(the ADR-0042 D3' amendment text and the implementation spec); Gate 2
(blind Opus — the Denise owner's review of the amendment as
transcribed, against ADR-0047 D2 and the Gate 0 record); Gate 3
(goldens and the per-line comparison generated **before** the edit;
the guard; mutations; the structural check); Gate 4 (independent
verify green; obligations mapped; host proxy); Gate 5 (freeze; clean
ADR-0042 text with D3' in place; `docs/adr_history.md`; ADR-0047's
header cleaned per its own note; state file; the target hand-off:
`none` runs + the per-class PMU image, one session).

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-06, complete):** `docs/research_gate0.md` — 61 + 18
  = 79 of 746 nodes dispositioned across the two sweeps (phrase, bare
  pattern; register names), three figures dispositioned (two opened),
  F-OW1–F-OW9, erratum E-1 annotated in ADR-0047 A3.
- **Gate 1 (2026-09-06, complete):** ADR-0042 D3' drafted in place
  (header, D2 row, D3 sentence, D3', D5 addendum — marked R0439's,
  pending Gate 2); `specs/denise_out_of_window_fast_path.md`.
- **Gate 2 (2026-09-06, in progress):** attempt 1 blind Opus — FAIL, no design fault: 3 blocking (a corpus silence the corpus contradicts — node015A/015B; check (16)'s count wrong by one; scenario (x)'s HSTOP past the line, two mutations attributed to the wrong scenario), 9 conditions, 10 minor — all applied; `docs/gate2_review_attempt1.md`. Attempt 2 blind Opus — FAIL: 2 new blocking (the position-drop mutations had no witness in (ix) — `den_pf_quiet` is 0 there, measured by the reviewer's probe; scenario (xiii) added as the witness; the register-sweep enumeration written from memory, corrected from the output), 6 conditions, 6 minor — all applied; `docs/gate2_review_attempt2.md`. Attempt 3 blind Opus, narrow — FAIL: 2 blocking, both citation-class (F-OW6's "23.9% × 74" account of the 5.24% was false — it gives 5.27; the Copper wake/slot rule was attributed to ADR-0036 D8, the blitter's BFD decision, instead of ADR-0027 D3/D4), 2 conditions ((xiii) must state CLXCON = 0 and borrow only the per-clock read; obligation 12 → (ix)–(xiii)), 8 minor — all applied; `docs/gate2_review_attempt3.md`. **The reviewer's disposition: no fourth blind review, provided the author verifies the two repairs against the sources and records it — done, recorded at the end of `gate2_review_attempt3.md` (the two divisions recomputed: 5.2347% / 5.2367%; ADR-0036 D8's title and ADR-0027 :129/:155/:220-226 read). Gate 2 carried to Francesco with this history.**
- **Gate 2 — closed 2026-09-06:** no new ADR (the substance is ADR-0047 D2, ratified, which delegated only the transcription to this release); the transcription blind-reviewed three times, every finding applied, the last two blockers verified against the sources by the author and recorded; carried forward without a ratification pause (nothing here is a new ADR or a bare-metal step).
- **Gate 3 (2026-09-06, complete):** Opus (`gate-new-mechanism-implementation`), branch `release/r0439-denise-out-of-window-fast-path` cut at 9109cb8 (D-1: docs-only delta from 91c82af); `51dcf5a` the five goldens FROM THE UNMODIFIED ENGINE (sha256s in the notes; the 24 existing re-derived byte-identically), `4c1527a` the engine change + check (16), `dbe1005` the notes. Verify 28,684 → **28,705 / 0**; 29 goldens reproduce; every mutation caught by the artefact the ADR names (M3/M4 land on (xiii)'s hpos 64/224 exactly; M6 by check (16) only; M8 by the host figure only, +4.8%); `sizeof(am_machine_t)` unchanged. **Three findings:** F-1 the ADR/spec's stated reason for (ix)'s non-witness was wrong (measured on (ix) as specified — corrected at Gate 4, conclusion unchanged); F-2 with BPL1MOD 0 the busy guest's playfield is uniform from the fifth open line (`busy.c`'s comment wrong — erratum annotated, comment only, binary byte-identical); **F-3 the host proxy shows NO saving: −0.6% busy (7 interleaved pairs, all one way), −0.7% idle, against the ~5.5% projection, while the fast path fires on 41.4% of the busy guest's clocks and the same instrument sees +4.8% from M8.** Notes: `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-06, in progress):** independent verify on the branch; F-1 corrections applied to ADR-0042's addendum and the spec; F-2 erratum; bounds audit. **Gate 5 (freeze + merge) is HELD until the target figure**: unlike R0433, whose host proxy showed the gain, here the host proxy shows none, and a change to the frozen model's hot path without a measured benefit is not shipped — the per-class PMU image built from this branch (`build-rpi4-pmu/kernel8.img`, 520,388 bytes, sha256 140be6e2…) is Francesco's one boot: `den:vclosed`/`den:border`/`den:window` against 70.1/73.6/194.0 and the `none` busy ratio against 125. The result decides merge (a measured saving → freeze and merge; none → R0439 recorded as implemented, measured, not shipped, and D5's order proceeds to D3 with the datum).
- **Gate 5 (2026-09-06) — the target figure read, R0439 NOT SHIPPED.** Francesco's one boot with the branch image (520,388 bytes, 140be6e2…; MHz 1487-1497, throttled=0x0, 33-40 C): `den:vclosed` 70.1 → 65.1, `den:border` 73.6 → 67.1, **`den:window` 194.0 → 218.2 cycles/CCK; every run ~5% slower (`cal` run_cycles 49.59e9 → 52.08e9, ratio 114 → 109; `aud:1ch` 27.1 → 31.2 though untouched)**. Weighted over Denise's classes alone +11.6 cycles/CCK = +3.5% of the real run; over the whole run +5%. The rule's second case: **not shipped**. Retained: the branch (code, the five goldens — `splitclk` and `sprborder` are candidates for a later test-only addition), the Gate 0 record, the busy-guest representativeness finding (F-2), the busy.c erratum (comment only), the lesson for Q-DN-COST that the out-of-window cost is KEPT work and only the collapsed loop (ADR-0047 A8 / ADR-0042 (G)) could remove it — a structural trade for that question's ADR, not a gate.
- **Gate 4:** independent verify; host figure; bounds audit.
- **Gate 5:** freeze; merge; target hand-off (Francesco's session).
