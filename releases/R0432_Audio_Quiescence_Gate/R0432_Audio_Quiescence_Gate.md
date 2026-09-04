# R0432 — Audio quiescence gate (RTF-3, first release)

**Status:** **FROZEN (Gate 5), 2026-09-04.** Gates 0–5 complete.
ADR-0041 ratified (with the ADR-0029 D7 amendment) and implemented per
D1–D5; merged to main at 86c01be; verify 28,324 / 0
(`test_audio_quiescence` 119 checks; fifteen goldens under
`tests/machine/frozen/`). Host-side; the target figure is owed to
RTF-3's shared campaign (Francesco's). The clean ratified ADR text was
produced at this gate; the attempt history is `docs/adr_history.md`.
**Date opened:** 2026-09-04, on Francesco's decision ("Confermo") that
RTF-3's host-side design work proceeds in parallel with the RTF-1
target session — a relaxation of the approved milestone's entry
condition, recorded in `research/RealTime_Fidelity_Recovery/milestone_proposal.md`
and the state file. **Milestone:** Real-Time Fidelity Recovery
(Roadmap revision approved 2026-09-04, Prompt 3), RTF-3. **ADR:**
ADR-0041 (Gate 1), blind-reviewed (Gate 2), ratified before
implementation; amends ADR-0029 in place (the "no enable gate"
reasoning). **Model policy:** Opus for Gates 2 and 3 (Gate 0's
dependency analysis). **Ground truth:** AHRM node00F2, node00E1,
node0013, node0170; ADR-0029 D2's binding arc table. Gate 0 record:
`docs/research_gate0.md`.

## Objective

Stop evaluating an audio channel's state machine on colour clocks on
which it can do nothing — the channel in state 000 with its DMA off —
with **no observable difference at any instant**: the idle self-arc's
only action (`percntrld`) is preserved by construction, every write
that could move the channel out of 000 re-arms its evaluation, and a
channel in the main loop with DMA turned off keeps running to its own
exit arc exactly as node00E1 and ADR-0029 require.

## Scope

IN: the quiescence mask; its invalidation at DMACON and AUDx writes and
its re-derivation at every arc; the early return in `aud_tick`; the
audio-state golden (generated from the pre-change build, committed,
reproduced by the post-change build); the R0396 trace obligation; the
host figure; the ADR-0029 annotation.

## Exclusions

Every other engine (Denise's gate is its own release and its own
Denise-owner Gate 2; serial, sprites, Copper, Blitter prologues per the
dossier); the build reserve; any change to the arcs themselves; any
target measurement (RTF-3's shared campaign; Francesco's alone).

## Constraints

§7.3, §6.4, §7.2, §6.5: one field, one early return, the write-site
invalidations, nothing refactored; determinism (the mask is a pure
function of state, asserted); invariance: `test_audio_dma.c`'s 230
checks unchanged and green; every other suite unchanged. The gate is
an EQUIVALENCE and is proven, not asserted (Francesco, Prompt 3 §3.1).

## Expected behaviour

The R0362 guest (no audio) runs with `aud_tick` returning at its first
line on every colour clock; the host `timed68k` figure falls by about
the `NO_AUDIO` variant's 7.0 ns/CCK; the R0413 suite, node02D9's
sinewave listing, direct mode, attach, chaining and the enable/disable
groups produce byte-identical audio-state goldens; the R0396 trace of
one PAL frame with channel 0 playing is identical at two offsets.

## Completion criteria

Gate 0 (complete); ADR proposed, reviewed, ratified; Gate 3 within
bounds with the goldens generated BEFORE the change and reproduced
after; Gate 4 green; Gate 5 freeze with the host figure recorded and
the target measurement handed to RTF-3's campaign.

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-04, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-04, complete):** ADR-0041 drafted.
- **Gate 2 (2026-09-04, in progress):** attempt 1 blind Opus — FAIL
  with bounded remedy: B-1 the equivalence proof false (the exit arcs
  into 000 leave `aud_percnt` stale; the predicate gains the equality);
  B-2 a fabricated node0013 quotation, re-sourced; C-1–C-10 applied.
  Attempt 2 (targeted) — PASS WITH CONDITIONS: B-1/B-2 closed by
  seven compiled witnesses; C-1–C-6 applied, the significant one being
  that ADR-0029 D7's "order among the channels is FREE" is false and
  must be AMENDED (a second ratification act). **Handed to Francesco
  for ratification of ADR-0041 and the ADR-0029 D7 amendment.**
- **Gate 3 (2026-09-04, complete):** Opus on
  `release/r0432-audio-quiescence-gate`: commit d7e0a51 the suite and
  fifteen goldens from the unmodified engine (parent 689e5e2), commit
  70c02ed the gate, commit b683db8 mutations/sweep/annotations; twelve
  mutations caught; one test-authoring bug found by mutation (the reset
  check measured eight clocks too late) and fixed; deviations D-1
  (`am_chipset_init` gains the mask's line), D-2 (HAL untouched —
  measured), D-3 (state files to Gate 5), D-4 (goldens' home
  `frozen/`). Notes: `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-04, complete):** independent verify 28,324 / 0;
  obligations mapped; host proxy re-run; bounds audited. Report:
  `tests/host/validation_report.md`.
- **Gate 5 (2026-09-04):** FROZEN. Merged to main (86c01be). Clean
  ADR-0041 text; `docs/adr_history.md`; state file: opener, the
  C-AQ1 ascending-order convention row, the RTF naming row, the RTF-3
  measurements-owed row, §3d row, ledger.
