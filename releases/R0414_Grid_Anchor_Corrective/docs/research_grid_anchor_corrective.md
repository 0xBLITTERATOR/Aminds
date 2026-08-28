# R0414 — Grid Anchor Corrective — Gate 0 Research Record

**Under `GATE0_RESEARCH_PROTOCOL.md`.** This corrective release's
ground truth was gathered inside R0413's Gate 2 cycle and is
recorded there in full — `releases/R0413_Audio_DMA/docs/
research_audio_dma_ground_truth.md`, sections "ERRATUM CANDIDATE"
and "blast radius SWEPT", with the decisive evidence archived in
that release's `docs/evidence/` (the calibrated Figure 6-9 crops,
the decoder, the corpus-wide sweep). This record does not restate
it; it carries what is NEW for this release.

## Findings

- **F-GC1 — the corrected anchors (Figure 6-9, node02D4, read at
  full resolution with programmatic axis calibration):**
  refresh $01/$03/$05 (+ a fourth the chart's own footnote says
  exists but draws out of frame — CC-24 below); disk $07/$09/$0B;
  audio $0D/$0F/$11/$13 with channel numbers 0-3 PRINTED beneath;
  sprites $15-$33 as pairs 0-7 PRINTED beneath (sprite n:
  $15+4n / $17+4n); $35/$37 FREE (odd — unused by anything until
  the blitter). The parity rule and all counts unchanged.
- **F-GC2 — three convergent captions** (all in the figure itself):
  the $18 clamp "allows the user to wipe out MOST of the sprites …
  but leaves the audio and disk DMA untouched" (exact only with
  sprite 0 below $18 — and arithmetically exact at lores BPU=4:
  sprites 1-7 fully denied, sprite 0 untouched, 7 of 8); the
  wide-display steal caption; the Copper 4/6-slot note (R0411
  corroborated in passing).
- **F-GC3 — the recomputed steal table** (R0410's frozen pattern
  UNCHANGED; only the sprite identities under the same odd cells
  move). Lores $30: BPU=1 nothing ($37 free), BPU=2 → 7B ($33),
  BPU=3 → same ($35 free), BPU=4 → 7 FULL ($31); **sprite 6 never
  touched by a $30 window at any depth — node0089's "this will
  disable sprite 7" is exact and exhaustive from BPU≥2, vacuous at
  BPU=1.** Lores $18: BPU=1 → 2B,4B,6B ($1F,$27,$2F; $37 free);
  BPU=2 → +1B,3B,5B,7B (all but sprite 0 lose slot B); BPU=3 →
  2,4,6 full; BPU=4 → 1-7 FULL, sprite 0 untouched. Hires $30:
  BPU=1 → 7B ($33; $37 free); BPU≥2 → 7 full. Hires $18: BPU=1 →
  B slots of 1-7; BPU≥2 → 1-7 full, sprite 0 untouched.
- **F-GC4 — what dissolves and what survives.** H-M8 DISSOLVES
  (its question — which odd position of $08-$0F is unused — is
  mooted: disk is $07-$0B, legibly shown; the trigger "a legible
  reading of Figure 6-9 at that region" fired and answered). I-9
  and I-10 become TRANSCRIPTIONS (the numbers are printed);
  their in-order content was right, their anchors move −4.
  SRC-1 stays CLOSED, more simply (F-GC3). The R0412
  two-spelling guard (formula asserted against the grid) worked
  as designed against DRIFT and was blind to this COMMON-MODE
  error — both spellings came from the same wrong anchor; noted
  for the guide.
- **F-GC5 — the completeness family's FIFTH occurrence, named:**
  the corpus was text-complete but not source-complete (19
  image-only nodes; Figure 6-9 never opened; the grid anchored on
  axis-label proximity at R0395 under H-5's
  "discharged-by-arithmetic" — the arithmetic settled COUNTS,
  the anchors were never read). Mechanism A2 at corpus scale
  (the R0413 Gate 2 reviewer's own words). The protocol guide
  gains the occurrence; the corpus is NOW source-complete (all
  19 figures fetched into the session cache).

## Scope handed to Gate 1

One corrective concept: re-anchor the fixed grid and everything
that spells it. Blast radius = the sweep's normative-live class
(the grid function and comments, the sprite formula, the two
suites, the live register rows, ADR-0029/R0413's unfrozen docs);
ADR-0028 amended via ADR-0030's Amends block; frozen artifacts
untouched, pointed at by the erratum. NO behavior visible to the
CPU/Copper changes (all moved slots are odd). Gate 3's PRIMARY
test case, by Francesco's instruction: `test_chipset_slot_grid.c`.
