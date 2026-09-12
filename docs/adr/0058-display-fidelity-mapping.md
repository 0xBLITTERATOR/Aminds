# ADR-0058 — The display fidelity mapping: what is presented, and in what shape

- **Status:** PROPOSED, revision 1, 2026-09-12 (Gate 1 of R0461). Gate 2 is
  a blind independent review; then Francesco's ratification.
- **Release:** R0461 (Platform Output — the display fidelity mapping), the
  first release of the Platform Output milestone.
- **It decides what the Roadmap named and reserved** (v1.4, §Platform
  Output): *"Mapping 320×256 PAL onto a modern HDMI output is a
  preservation decision … Integer scaling, aspect ratio, scanline
  treatment and frame pacing are all choices about what is being
  preserved. Named here, not decided here."* Frame pacing was settled by
  ADR-0052; this ADR settles the other three.
- **Amends ADR-0044 D5** (the sink's geometry) and **ADR-0052 D2**'s
  framebuffer request. Nothing in `src/machine` changes.

## Context

**What the original showed** (AHRM chapter 3, the passages committed in
`releases/R0461_Display_Fidelity_Mapping/docs/sources/`):
- *"The normal PAL DIWSTRT is ($2C81). The normal PAL DIWSTOP is
  ($2CC1)."*
- *"With a PAL system, the beam produces 312 lines, of which 256 are
  normally visible"*.
- *"In low resolution mode, the normal playfield has a width of 320
  pixels"*.
- *"Standard home television screens are best suited for low resolution
  displays"*.

The project's own model derives the same window from those register
values: lines **44..299** (256 lines) and lores pixels **129..449** (320
pixels).

**What Aminds presents today:** the whole field, **912 × 313**, blanking
included — one column per colour-clock period and one row per line
(ADR-0044 D5).

**What the board does with it, measured** from Francesco's photograph of
the Kickstart insert-disk screen
(`releases/R0454_Audio_DMA_Delivery/tests/target/05-R0454a2_bootA_hand_photo.jpg`):
the picture is a band across the full width, letterboxed above and below,
of measured aspect ≈ **2.9 : 1** against 912/313 = **2.91**. **The
firmware scales the framebuffer to the display preserving its aspect.**
So the shape requested is the shape that appears.

**The three consequences, none of them chosen:** blanking is presented as
picture; the 320 × 256 window appears at 1.25 : 1 where a 4:3 tube showed
it; and the picture occupies a fraction of the screen.

**Francesco's decision of 2026-09-12**, given the option space of Gate 0:
**"procediamo con B"** — present the window, and present it at the
original's proportions.

## Decisions

### D1 — Only the normally visible window is presented

The presented rectangle is the PAL standard display window: **320 × 256**,
lines 44..299 and lores pixels 129..449 of the beam.

- **Blanking is not presented.** A real Amiga showed the border, never the
  blanking.
- **The rectangle is FIXED, in beam coordinates.** It is *not* the
  program's current `DIWSTRT`/`DIWSTOP`: the framebuffer's geometry cannot
  follow a register the program may change per frame, and a presentation
  that resized itself would be its own fidelity defect.
- **A program that opens a wider window is therefore clipped.** That is a
  real consequence of this decision, it is registered with a trigger
  (D6), and it does not affect the Kickstart-era scope this milestone
  inherits.
- The border inside the window is presented as the machine emits it: it is
  `COLOR00`, which is machine state, not a platform choice.

### D2 — It is presented at 4:3, the tube's proportions

**The pixel aspect is 1.0667** — (4/3) ÷ (320/256) — so the 320 × 256
window appears as a 4:3 rectangle.

- **Why 4:3 and not square pixels:** §1.5's target is *"preservation of
  the original interaction experience"*, and the experience was a 4:3
  television. Square pixels would present every Amiga screen 6.7 % too
  narrow — a circle drawn by the machine would not be round.
- **Why 1.0667 and not BT.601's 59:54 (1.0926):** the digital-television
  sampling aspect describes 720 × 576 sampling of the analogue line, not
  the Amiga's 320 normally-visible lores pixels. The 2.4 % difference is
  recorded as an alternative considered and not chosen (Alternatives).
- **This is a convention, and it is declared as one.** What a given tube
  showed depended on its own adjustment; 4:3 is the standard the sets were
  built to, and it is the honest reference.

### D3 — How: an exact 4:3 framebuffer, integer rows, a fixed column pattern

**The framebuffer becomes 1024 × 768** — exactly 4:3 — and the window is
mapped into it with no interpolation:

- **Vertically: ×3, exact.** 256 × 3 = 768. Each model line is written to
  three consecutive rows.
- **Horizontally: 320 → 1024, the exact rational 16/5.** Every five source
  pixels become sixteen output pixels, in the fixed pattern 3, 3, 3, 3, 4.
  No blending, no filter: a **fixed column map**, deterministic, and
  identical every frame.
- **Nothing is resampled in the model's colour space**: the pattern
  repeats source pixels, so every output pixel carries a colour the
  machine actually produced. This is what keeps D2's aspect correction
  from becoming an image-processing step.

**Why not the cheaper 341 × 256** (one row per line, 320 → 341): it is
1.332 : 1, within 0.1 % of 4:3, and it costs no row tripling. It is
**pre-declared as the fallback**, not the choice, because its column
pattern doubles one pixel in fifteen — a visible irregularity at the
Amiga's coarse resolution, where 16/5 is uniform.

### D4 — The cost is measured before it is accepted

The line-copy path is the project's measured hot path on the output side
(R0440, R0442, ADR-0052 D5's capacity), and D3 multiplies its writes by
about 3.4 (1024 columns × 3 rows against 912 × 1).

**Pre-declared, before any target time is spent:**
1. Gate 3 measures the new path **on the host**, against today's, with the
   frozen method.
2. **If the host measurement projects capacity below 118** — three points
   above ADR-0056 D8.6's binding 115, the margin R0460's measured 6.3 %
   image variance makes prudent — **the fallback D3 names (341 × 256) is
   built instead**, and the ADR is annotated with the measurement that
   forced it.
3. Only then is a target reading asked for, and it is read on the R-PO
   stage that already exists. **No new sitting is opened for this alone**
   (Francesco's instruction of 2026-09-12).

### D5 — Scanline treatment: none

No scanline simulation, no filter, no shadow-mask emulation.

- What the machine produced is what is presented; a CRT's line structure
  is an artefact of the display device, not of the Amiga.
- It would cost per-pixel work on the path D4 is already guarding.
- **Decided, not deferred**: if Francesco wants it later it is a new
  decision with its own cost, not a gap in this one.

### D6 — Conventions, residuals, and what is registered

1. **Platform Output conventions** (Francesco's standing rule): the
   presented rectangle (D1), the 4:3 convention (D2), the no-filter rule
   (D3/D5) are presentation choices of the platform layer, recorded as
   such, and none of them is machine behaviour.
2. **Residual — overscan is clipped.** Owner: Platform Output. Trigger:
   the first program in scope that opens a display window wider or taller
   than the standard one, or Francesco seeing content cut off.
3. **Residual — interlace.** The model has interlace timing (ADR-0040);
   the presentation is progressive and takes one field. Owner: Platform
   Output. Trigger: a program that interlaces in scope.
4. **Residual — the 4:3 convention itself.** Trigger: a source that
   establishes the A500's own geometry on a specific reference monitor
   better than the standard does.
5. **The aspect claim rests on a mirror of the AHRM**, the canonical copy
   being unreachable behind an expired certificate. Trigger: any decision
   that turns on the wording rather than on these values.

## Alternatives

- **(A) Present the window with square pixels** (320 × 256, or an integer
  multiple). Sharpest, cheapest, and 6.7 % wrong in shape. **Rejected by
  Francesco's choice**, and the reason is §1.5: the experience, not the
  pixel grid, is what is preserved.
- **(B′) 4:3 by BT.601's 59:54.** 2.4 % different from D2. Not chosen: it
  describes digital sampling of the analogue line, not the Amiga's
  normally-visible window.
- **(C) Keep the raw 912 × 313 field.** Rejected: it presents blanking as
  picture, which nothing ever showed.
- **(D) Let the firmware correct the aspect.** Not available: the board
  preserves the framebuffer's aspect and letterboxes — the measurement in
  Context is what closes this door.
- **(E) A user-selectable mode.** Rejected under §7.2: a switch is not a
  decision, and this project ships one recorded behaviour.

## Consequences

- Every Amiga screen appears in the proportions the machine was seen in,
  filling far more of the display than today.
- The output path does about 3.4× the writes it does now, guarded by D4's
  pre-declared measurement and fallback.
- ADR-0044 D5's "units → columns, vpos → row" becomes "the window's units
  → the column map, the window's lines → three rows each", and ADR-0052
  D2's request changes from 912 × 313 to 1024 × 768 (virtual height
  doubled for the flip, unchanged in principle).
- Programs outside the standard window are clipped until the residual's
  trigger fires.

## Decisions for Francesco

1. **Ratify ADR-0058 revision 1** — the window (D1), 4:3 (D2), the exact
   4:3 buffer with no interpolation (D3), the cost guard (D4), and **no
   scanline simulation (D5)**, which is the one part of your "B" that this
   ADR decides rather than inherits.
2. **Nothing else needs your time now.** The cost is measured on the host
   first, and a target reading is asked for only if it passes.
