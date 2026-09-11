# ADR-0030 — The Grid Anchor Corrective

- **Status:** **RATIFIED by Francesco, in writing, 2026-08-28**
  ("ok ratifico ADR-0030."). Previously: Accepted subject to
  ratification (2026-08-28;
  Gate 2 PASS WITH CONDITIONS, all eleven applied — the reading
  independently confirmed by the reviewer's own decode,
  calibration and measurement, the counter-hypothesis killed six
  ways, every F-GC3 row reproduced, twelve suites proven
  byte-identical by build-and-diff). R0414 — authorized by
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
2. **CC-24 — the fourth refresh cycle, unplaced (corrected and
   sourced per Gate 2 C-6/C-9):** the figure DRAWS the fourth
   refresh cell IN FRAME at CCK −1 (not "out of frame" — rev 1's
   wording), disclaimed by its own footnote ("this timing chart
   has been 'adjusted'"). **node0042 corroborates IN TEXT** —
   "There are four refresh time slots", with the strobe ordinal
   structure (STREQU/STRHOR/STRLONG/STRVBL; STRLONG on the SECOND
   slot of long lines) — the corpus's one text-layer statement,
   found by this Gate 2's A-i sweep. The model names THREE slots;
   the fourth is disclosed-unplaced with two positions POSITIVELY
   EXCLUDED ($35/$37: the figure's "−2" wide-display fetch block
   covers $34-$37 as bitplane DMA). Row: trigger = **modelling
   the Agnus strobe registers** (the Denise/beam work's
   inevitability), or a source placing it; owner = the milestone
   release flow.
3. **The sprite engine re-anchors:** `spr_slot_owner`'s one
   spelling becomes $15+4n/$17+4n. Nothing else in the engine
   changes (the machine is beam-driven; slots are data). The
   steal table's sprite identities move per F-GC3 — node0089
   becomes exact from **BPU≥2 and vacuous at BPU 1** (C-11's
   qualifier, kept: this release exists because a qualifier was
   dropped once), a $30 window can NEVER touch sprite 6 at any
   depth, and the $18 clamp's caption becomes arithmetically
   exact at BPU=4 (sprites 1-7 fully denied, sprite 0 untouched —
   "most of the sprites", 7 of 8). **The NEW STRUCTURAL INVARIANT,
   stated (C-8): the DDF clamp sits INSIDE the sprite region, so
   refresh, disk, audio AND SPRITE 0 are structurally beyond any
   DDF program's reach** — the model form of the figure's own
   caption, and the first structurally undeniable fixed-grid
   client with a consumer.
4. **AMENDS, in the project's own convention (Gate 2 C-5 —
   ADR-0013's note: "an amendment is written in the amended
   document"):** ADR-0028 receives IN-PLACE annotations (status
   line, D2, D5 — D5 named explicitly: its slot identities,
   node0089's now-qualified exactness, and the clamp corollary);
   **ADR-0025 D6 likewise (Gate 2 C-4)** — both its halves
   falsified: "CHECKED: refresh/audio/sprite positions" overclaimed
   when written (counts were checked, anchors never), and H-M8's
   disk positions are wrong. ADR-0029/R0413's design (audio
   $0D+2x) — unfrozen, corrected directly. The live register:
   H-M8's row RETIRES with its full retirement reasoning WRITTEN
   INTO the row (C-10 — not merely discharged); I-9's row updates
   (transcription); SRC-1's row TEXT is REWRITTEN (its derivation
   sentence is false under the corrected map); the state file's
   narrative lines carrying old anchors are corrected. Frozen
   RELEASE artifacts (R0395's folder, R0412's documents, archived
   reviews, the campaign file) are never touched (§11.2 *[R0455, 2026-09-11: the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze]*) — this
   ADR's erratum section points at them; ratified ADRs are
   annotated in place, which is the convention, not an edit of
   substance.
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
  consumer whose identities change observably) — rejected: a grid
  correct in one region and known-wrong in two others is No
  Magic's opposite. (Precision, C-11: the map has TWO spellings —
  the grid function and `spr_slot_owner`'s closed form — joined by
  a test assertion; that guard catches drift and is BLIND to a
  common-mode error from a shared unread source, F-GC4's own
  finding. A shared anchor constant would not have caught this
  either; not introduced, per §6.5.)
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
