# R0413 — Audio DMA

**Status:** FROZEN — **Date:** 2026-08-28 — **New ADR:**
ADR-0029 (Proposed) — **Model:** session default; Gate 2 via
`gate-architecture-review`; Gate 3 escalation per rule 13.

## Scope

The Paula phase's first release: the four audio channels as Figure
5-8's state machines — registers, slot-served requests, counters,
interrupts (backbone reused), attach dataflow, direct mode. NO
audio output device (the DAC path stored-not-consumed). Phase
decomposition decided at Gate 0: audio → disk → serial → ports.

## Gate history

- **Gate 0 (2026-08-28):** research record under the protocol —
  209-node union dispositioned; **Figure 5-8 fetched (a GIF
  invisible to the text layer — A-iv's first live catch since the
  guide) and transcribed arc by arc** *(the clause that stood here
  — "the one print ambiguity resolved at 3× on complementarity +
  prose" — was WITHDRAWN by Gate 2 attempt 1's F-2: the figure
  prints the exit literally and rev 1 misread its own evidence;
  retraction marked at the point of statement per attempt 2's
  M-5)*; SRC-4 recorded (web/print stereo-side conflict);
  F-AU1…F-AU12.
- **Gate 1 (2026-08-28):** ADR-0029 + design (the third engine
  class; CC-22's disclosed timing compression; attach as
  register-observable dataflow; the manual-mode entry inside the
  same machine).
- **Gate 2, attempt 1 (2026-08-28): FAIL** — four blockers, all
  verified by the reviewer's execution: F-1 a napnav inversion in
  the transcription (16× proof); F-2 the exit arc's provenance
  false (the figure literally prints the De-Morgan form; rev 1's
  "arc line artifact" story withdrawn); F-3 Gate 0 reopened — the
  corpus text-complete but not source-complete, Figure 6-9 never
  read, I-10 circular on an unsourced comment (**the F-3 repair
  uncovered the grid anchor erratum and became R0414, ratified**);
  F-4 the interrupt derivation and tick ordering undecided. Plus
  F-5…F-18. Report archived (`docs/gate2_review_attempt1.md`).
  The reviewer also discharged the ADR-0008 HAL review half (the
  trigger has not fired; re-pointed to the audio-output release);
  the §25 ratification and the re-pointing acknowledgment are
  SUSPENDED at Francesco's instruction.
- **Gate 1 rework (2026-08-28), rev 2 on the corrected grid:** the
  binding arc table moved INTO ADR-0029 (F-6); D7 decides the
  derivation route (aud_tick before the derive block — ADR-0023 D3
  survives unamended, the contract stated both directions); attach
  delivers at the modulator's period-timeout instants (F-5); the
  sq2-0 state encoding (F-11); aud_dmasen the thirteenth field
  (F-12); ADKCON bit 11 → the serial release (F-13); the pointer
  mask named (F-14); the casualty named precisely — agnus_skeleton
  line 848's exact INTREQR assertion will break (F-15); the two
  worked vectors unfused (F-16); the zero-register wrap derived
  (F-17); rows with owners and triggers (F-18); audio anchors
  $0D+2x throughout (R0414).
- **Gate 2, attempt 2 (2026-08-28): FAIL** — four blockers: B-1
  the 010→011 attach interrupt carried a negation the figure does
  not print (the F-2 lesson repeating in the one un-audited arc —
  transcribed literally at rev 3, SRC-5 recording the divergence);
  B-2 the specified machine could not leave state 101 (the second
  word's request undecided → D9, the Agnus-pipeline re-raise,
  node00F2's own sentence); B-3/B-4 attempt-1 repairs surviving in
  the two acceptance items that become the tests. Plus M-1…M-6,
  m-1…m-6. All applied as rev 3. Report archived
  (`docs/gate2_review_attempt2.md`).
- **Gate 2, attempt 3 (2026-08-28, scoped): FAIL** — the reviewer
  EXECUTED D2's table mechanically and caught two arithmetic
  errors in rev 3's D9: B-5 the cadence was not derivable from the
  table (the 101→010 arc prints no lencount; the literal reading
  yields an unsourced out-of-block read every first pass) —
  resolved as **SRC-6**, the prose's per-arrival rule winning on
  three grounds, the cadence re-derived and confirmed by the
  reviewer's own simulation; B-6 the block-done instant
  contradicted the intreq2 pipeline — re-resolved with node0013 in
  the tiebreak: **AUDxIR fires one word period after the last word
  begins output; node00F2's sentence describes the RESTART
  request, and all sources reconcile**. Plus M-7…M-11, m-7…m-10.
  All applied as rev 4. Report archived
  (`docs/gate2_review_attempt3.md`).
- **Gate 2, attempt 4 (2026-08-28, scoped): PASS WITH
  CONDITIONS.** Both arithmetic blockers verified repaired by a
  SECOND independently written CCK simulator (archived as
  `docs/evidence/sim4.py`) agreeing event-for-event with attempt
  3's; the B-6 reconciliation judged "stronger than the ADR
  argues" (every non-self-contradictory reading of node00F2's
  paragraph yields the same instant); item 5's chaining executed
  and exact. Six editorial conditions, applied: B-7 the retracted
  block-done sentence marked at the point of statement inside D2;
  M-12 SRC-6 recorded in the normative 101→010 row itself; M-13
  the /lenfin·AUDxDAT gate; M-14 the cadence narrowed to N≥3 with
  the N=2 edge derived in F-17's style; M-15 D9's service rule
  carried into the design's §3; m-11…m-16. ADR-0029: **Accepted
  subject to ratification**.
- **Gate 3 (2026-08-28, Opus via `gate-new-mechanism-implementation`,
  rule 13):** implemented per S-1…S-6. `test_audio_dma.c`: nine
  groups, 294 checks; **FOURTEEN vectors agree event-for-event with
  the archived oracle** (`docs/evidence/sim4.py`); mutation-tested
  against the four contested decisions — SRC-6 removed → 25 FAIL,
  D9's re-raise removed → 71 FAIL, the retracted block-done instant
  → 5 FAIL, SRC-5's gate softened → 2 FAIL. The predicted casualty
  and no other: `test_agnus_skeleton:848` repaired by masking the
  AUD bits from ONE expectation (parking would undo the premise the
  neighboring CHECK establishes), 111/111 preserved;
  `test_sprite_dma`'s guard comment amended, predicate untouched.
  ONE structural deviation, stopped-and-reported: D1's thirteen
  fields cannot carry "a word arrived and is unconsumed"
  (AUDxDAT-as-cause must persist across CCKs) — `aud_datpend`
  added, corroborated by the oracle's own `dat_pending`. Five
  test-authoring bugs found and fixed, recorded in place. ADKCON's
  attach bit positions transcribed from node0012 under §6.4
  (F-AU16). The both-attached length accounting found UNDECIDED by
  any source: implemented literally from D2's table, the
  one-word-past-block observable asserted as
  disclosed-measured-not-sourced.
- **Gate 4 (2026-08-28, independent confirmation):** `verify`
  re-run: **26,908 PASS / 0 FAIL** (26,614 + 294);
  `check_bus_discipline.sh` exit 0; the working diff touched
  exactly the six in-scope files — `am_memory.c` and `am_bus.c`
  UNTOUCHED as the ADR promised. Three adjudications, all
  ACCEPTED: (1) `aud_datpend` — D1 AMENDED to fourteen fields
  (the Gate-4-owned amendment the implementer requested); (2) the
  node0012 attach-bit transcription folded into the record as
  F-AU16; (3) the both-attached accounting — the literal-table
  implementation upheld, the observable rowed with owner and
  trigger. The `derive_ipl` third call SITE accepted as a new
  caller of ADR-0023 D3's second POINT (the R0409 precedent —
  two logical points intact).
- **Gate 5 (2026-08-28): FROZEN.** ADR-0029 awaits Francesco's
  ratification.
