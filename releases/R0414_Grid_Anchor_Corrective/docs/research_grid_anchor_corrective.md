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

## The calibration, carried in full (Gate 2 C-6 — the load-bearing argument)

Corrections to the first telling, from the Gate 2 reviewer's
independent re-measurement (adopted verbatim; the reviewer decoded
the figure with their OWN decoder — byte-identical output — and
re-derived everything below):

- **The calibration is clean through $58, not "through $27".** Tick
  table: $0=39, $8=199, $10=359, $18=519, $20=679, $30=999,
  $38=1159, $40=1319, $48=1479, $50=1639, $58=1799 — all exactly
  39+20·CCK. The SINGLE anomaly is one misdrawn tick at $28
  (x=859, computed 839), contradicted by seven ticks, by the
  unlabeled leader line at x=1419 = **$45 exactly** (the figure's
  own caption: data fetched at $38 "will not be available for
  display until clock number $45"), and by **the figure's own
  scale bar**: the "280 ns" bracket spans exactly 20 px — one
  colour clock — the figure's own statement of its scale.
- **The cell lattice is perfectly uniform** at 40 px (2 CCK) from
  x=19 to ~1800 — no local stretch exists that could rescue the
  $28 tick or any alternative anchoring.
- **The even-parity argument (the answer to "why trust an
  admittedly adjusted chart"):** the chart's adjustment cannot have
  shifted the drawn cells relative to true cycle numbers, because
  the figure pins itself on two HARDWARE-EVEN values — DDFSTRT's
  limit $18 and the standard fetch start $38 both sit on cell
  boundaries that are even under this calibration, and "data fetch
  start can only be specified at even" clocks. A ±1 shift makes
  both odd, which the hardware forbids. The drawn axis IS the true
  axis; the adjustment's only casualty is the fourth refresh cell
  at CCK −1 — drawn IN FRAME (not "out of frame" as first told),
  fully, disclaimed by the footnote.
- **The region delimiters, measured:** bars at x = 19, 179, 299,
  459, 1079 → CCK −1, 7, 13, 21, 52: refresh −1…7 (four cells:
  −1, $01, $03, $05), disk 7…13 ($07/$09/$0B), audio 13…21
  ($0D-$13), sprite 21…52 ($15…$33, arrowhead at $34).
- **The digit rows, distinguished (C-10):** the channel/sprite
  numbers were read from the IN-BAR row (glyph centres under the
  audio cells and under each sprite pair's A slot); the legend's
  "decimal numbers below the illustration represent
  high-resolution cycles" governs the DIFFERENT row below the bar
  (−2, −1, 1…7, 38…41). Four glyphs under four audio cells and
  eight under eight sprite pairs, with the legend's own "2 words /
  channel", make the identification unambiguous. **$35/$37 FREE is
  an INFERENCE** (no glyph, the SPRITE arrow terminating at $34,
  and the "−2" fetch block covering $34-$37 as bitplane DMA), not
  a transcription — labeled as such.
- **The bare-pattern blast-radius re-sweep (C-3):** archived as
  `evidence/grid_sweep_v2_bare.txt`; its one NEW live-normative
  find is `CMakeLists.txt:1479-1484` (the steal-table comment
  naming the old flagship coordinates); all other new hits are
  coincidences (BCD immediates, register addresses, vector
  numbers, the R0411 comment's EVEN-slot sentence — parity, not
  regions). The v1 sweep's "33 files" claim is corrected: 33 + 1.
