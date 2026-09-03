# R0428 (Denise sprites) — Gate 0 research record

**Status:** KICKOFF 2026-09-03 — research in progress. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Custom Chipset —
the second release of the Denise phase (R0427 playfield frozen the same
day).

**Model in force for this step:** the session model — no project pin
(`.claude/settings.json` carries a `permissions` block only).

## Scope researched

The video side of the eight sprites on OCS Denise: the horizontal
comparator and the ARM latch (Figure 4-13, node00C8), the two
parallel-to-serial converters and their shift rate, the colour codes
(single and attached), the colour registers 16–31, the fixed
inter-sprite priority and the playfield placements (chapter 7, BPLCON2),
the merge into the playfield pipeline, what is displayed when sprite DMA
stops mid-sprite (node00BE), manual mode's display, clipping by the
display window, and the per-pixel presence R0429 needs.

## Inherited items positioned for this release

- **F-SP11 (R0412)** — the first element (serial output and video
  semantics of sprites, colours 16–31, attach, priority) is this
  release's; collision stays R0429's; the DMA-off bar is this release's.
- **R0412's stored state** — `spr_pos`, `spr_ctl`, `spr_data`,
  `spr_datb`, `spr_armed`, `spr_state`; HSTART derived = (POS & $FF) ≪ 1
  | CTL bit 0 (F-SP3), nine bits at lores-pixel resolution; ATT = CTL
  bit 7 of the odd channel; SRC-3 (CTL bit 3) recorded, not modelled —
  this release must say whether it consumes bit 3 (trigger).
- **R0427's Display Representation** — `den_line`/`den_code` per hires
  period; the merge point is ADR-0037 D3 step 5's output; `den_tick`
  runs after `spr_tick` (ADR-0037 D6 made the order free this release
  and predicted it becomes a constraint here).
- **BPLCON2 bits 5-0** stored by R0427 for this release; node0159's
  "PF2P2-0 are the priority bits for normal (non-dual) playfields".
- **Figures** — 4-11, 4-13, 7-2 opened at R0427 (in the mirror);
  **Figure 6-9 (node02D4)** must be opened here to close R0427's
  deviation row.
- **CC-20/CC-21** (sprite sequencing, field restart) — Agnus-side,
  unchanged.
- **Sprite trace gap** row — unchanged (sprites never contend with the
  CPU).

## Source plan

Family A: full-corpus body-text sweep for SPRxPOS/CTL/DATA/DATB,
sprite, attach, ATT, comparator, priority, PF1P/PF2P, transparent,
COLOR16–31, "vertical bar", manual mode, clipped; per-node dispositions;
figures by link opened. Family B: register summary over narrative;
worked vectors (node00BD/00C4/00C6/02D2) over glosses; recorded outliers
(SRC-3, I-9) stay recorded.

*(Research follows.)*
