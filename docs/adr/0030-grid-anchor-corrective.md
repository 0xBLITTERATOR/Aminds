# ADR-0030 — The Grid Anchor Corrective

- **Status:** **Proposed** (2026-08-28). R0414 — authorized by
  Francesco in writing the same day ("Procedi con la release
  correttiva come proposta. Tratta test_chipset_slot_grid.c come
  test case primario del Gate 3").
- **Ground truth:** R0414's record F-GC1…F-GC5, standing on
  R0413's erratum dossier (the calibrated Figure 6-9 read, the
  corpus-wide blast-radius sweep — both archived in R0413's
  `docs/evidence/`).

## Context

Figure 6-9 — the source of the fixed DMA slot grid — was read for
the first time on 2026-08-28 (it exists only as an image; R0395
anchored the regions from axis-label proximity and H-5's
count-arithmetic, which settled the counts and never the anchors).
The figure's own cells, printed channel/sprite numbers, and three
captions place the regions two-to-four CCK lower than the frozen
grid. The parity rule, all counts, the in-order assignments and
R0410's bitplane pattern are UNTOUCHED; nothing CPU- or
Copper-visible changes (every moved slot is odd).

## Decisions

1. **The corrected grid (`am_chipset_slot_class`), one table:**
   refresh **$01/$03/$05**; disk **$07/$09/$0B**; audio
   **$0D/$0F/$11/$13** (channels 0-3 in order — now a
   TRANSCRIPTION, the numbers printed beneath the cells); sprites
   **$15-$33** (sprite n = $15+4n/$17+4n, pairs 0-7 printed
   beneath); **$35/$37 FREE** (odd — unused until the blitter);
   everything ≥ $38 unchanged (conditional bitplane territory).
   The parity rule unchanged and re-verified cell by cell.
2. **CC-24 — the fourth refresh cycle, unplaced:** the figure's
   own footnote says four refresh cycles exist and the "adjusted"
   chart draws one out of frame. The model's grid names THREE
   refresh slots; the fourth is a disclosed unplaced cycle with NO
   observable (refresh slots are odd, deny nobody, and nothing
   fetches on them). Row: trigger = a source placing it, or the
   blitter-era slot-request work; owner = the milestone release
   flow.
3. **The sprite engine re-anchors:** `spr_slot_owner`'s one
   spelling becomes $15+4n/$17+4n. Nothing else in the engine
   changes (the machine is beam-driven; slots are data). The
   steal table's sprite identities move per F-GC3 — node0089
   becomes exact and exhaustive (a $30 window can only ever
   touch sprite 7, never 6), and the $18 clamp's caption becomes
   arithmetically exact at BPU=4 (sprites 1-7 fully denied,
   sprite 0 untouched — "most of the sprites", 7 of 8).
4. **AMENDS (never edits):** ADR-0028's D2 slot map ($19+4n →
   $15+4n) and its steal-table consequences; ADR-0029/R0413's
   design (audio $0D+2x) — unfrozen, corrected directly; the
   live register: H-M8's row RETIRES (question mooted — the
   trigger fired and the figure answered a different layout),
   I-9's row updates (transcription; SRC-1's inherited residual
   DISCHARGES — the assignment is no longer an interpretation),
   R0412's rows re-point. Frozen artifacts (R0395's folder,
   R0412's documents, archived reviews, the campaign file) are
   NEVER touched — this ADR's erratum section is the pointer.
5. **Gate 3's primary test case (Francesco's instruction):**
   `test_chipset_slot_grid.c` is rewritten FIRST, against the
   figure: the three regions' every position, the free odd
   positions ($35/$37 and the sub-$15 fullness — refresh+disk+
   audio fill $01-$13's ten odd positions exactly), the
   channel/sprite assignments as sourced data, CC-24's
   three-not-four, and the parity rule. `test_sprite_dma.c`'s
   sixteen position assertions and steal-table rows recompute to
   F-GC3. Every prior suite except these two: zero numerical
   change expected — the moved slots are invisible to every
   other participant (asserted at Gate 4 by the per-suite diff).
6. **The guide gains the fifth founding case** (F-GC5):
   `GATE0_RESEARCH_PROTOCOL.md` Family A — mechanism A2 at corpus
   scale, with the R0395 citation and the common-mode note (a
   formula-vs-grid consistency guard cannot catch an error both
   sides inherit from the same unread source).

## Alternatives rejected

- **(A) Keep the frozen anchors as a disclosed deviation** —
  rejected: Historical Fidelity is priority 1, the primary source
  is legible beyond doubt (three independent captions), and the
  cost of correction is small and odd-slot-contained.
- **(B) Re-anchor only the sprite region** (the only one with a
  consumer whose identities change observably) — rejected: one
  table, one truth; a grid correct in one region and known-wrong
  in two others is No Magic's opposite.
- **(C) Model the fourth refresh slot at a guessed position**
  ($E2-area or $07) — rejected: §6.4; CC-24 discloses instead.

## Consequences

- Blast radius: exactly the sweep's normative-live class
  (`grid_erratum_sweep.txt`, archived): `am_chipset.c` (grid +
  sprite formula + comments), `am_chipset.h` (region comments —
  including the previously-unsourced "channels 0-3 in order"
  editorial line, now sourced and cited), the two suites, the
  live register, ADR-0029/R0413 docs. NO arbiter, bus, memory,
  trace or CPU-visible change (odd slots, structural).
- R0413 resumes AFTER this release freezes, on the corrected
  grid, applying its own Gate 2 findings.
- The erratum is the completeness family's FIFTH occurrence,
  recorded here, in the state file, and in the guide.
- Gate 2: independent review before freeze (amends a ratified
  ADR). Gate 3: the MAIN SESSION (rule 11's default — a
  corrective of existing mechanisms, no new architecture; the
  escalation trigger "genuinely new architecture or CPU state"
  is not met; recorded per rule 14), with
  `test_chipset_slot_grid.c` primary per Francesco's instruction.

## Future implications

- The blitter release inherits $35/$37 as the odd free slots and
  CC-24's refresh question alongside its slot-request scalar
  (C-15's row).
- Any future figure-derived claim cites the figure AS READ (crops
  archived), never axis-label proximity — the R0395 lesson.
- If hardware evidence ever contradicts the figure's anchors, the
  whole chain (grid, engines, suites, this ADR) moves together —
  one table, one truth.
