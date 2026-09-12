# ADR-0058 — The display fidelity mapping: what is presented, and in what shape

- **Status:** PROPOSED, **revision 2**, 2026-09-12 (Gate 1 of R0461), after
  a blind Gate 2 returned FAIL on three blocking findings and a deep
  investigation overturned revision 1's central number. Gate 2 is a fresh
  blind review, then Francesco's ratification.
- **Release:** R0461, the first release of the Platform Output milestone.
- **It decides what the Roadmap named and reserved** (v1.4, §Platform
  Output): scaling, aspect ratio and scanline treatment. Frame pacing was
  settled by ADR-0052.
- **Amends:** ADR-0044 D5 (the sink's geometry); ADR-0052 D2 (the
  framebuffer request), A1.1 (the per-field clean's stated extent), A1.2
  (the init clear's extent) and D6 C4 (the interlace item's owner);
  `src/hal/rpi4/am_fb_rpi4.h`'s geometry constants and the comments
  deriving them. Nothing in `src/machine` changes.

## Context

### What the original was, in its makers' own terms

- **The standard PAL window** is `$2C81`/`$2CC1` — lines 44..299 and lores
  pixels 129..449 — that is **320 × 256** (AHRM ch. 3; the project's model
  derives the same from the same register values).
- **In the units the HAL is handed**, the Display Representation is in
  **hires pixel periods, four per colour clock**
  (`include/aminds/am_chipset.h`), so that window is **640 periods × 256
  lines**, periods 258..897 of the 908 a PAL line emits. *(Revision 1 said
  320 columns. It was wrong, and Francesco's photograph corroborates the
  640: the hand graphic sits where only a 640-period window can put it.)*
- **A PAL lores pixel is square.** Commodore published the figure for
  exactly these 1.3-era modes: *"PAL Lores 44/44"*, and *"On PAL displays,
  the pixels of Lores screens … are square … To draw a square 100 pixels
  wide in one of these PAL modes, you could simply draw a square that is
  100 pixels x 100 pixels"* (AmigaMail Vol. 2, V-11, Carolyn Scheppner,
  Commodore-Amiga Technical Support; the same number the OS reports in
  `DisplayInfo.Resolution`, "ticks-per-pixel X/Y"). Its NTSC sibling,
  44/52, agrees with the physical derivation to 1.3 %, which is what makes
  it a considered statement rather than a convenience. The excerpt and its
  reliability evaluation are committed under the release's `docs/sources/`.

### What Aminds presents today, and what the board does with it

- The framebuffer is requested at **912 × 313** — the whole field,
  blanking included.
- **The firmware scales it to the display preserving its aspect**,
  measured from Francesco's photograph: a band of ≈ 2.9 : 1 against
  912/313 = 2.91. *(One photograph is not a platform model: a second
  reading, integer ×2 scaling, also fits. D3 is chosen so that the
  outcome is acceptable under both — see D6.6.)*

### The decision Francesco made, and the one he corrected

Offered "the pixels or the proportions", he chose the proportions
(2026-09-12). **The investigation then showed the two were not opposites:**
for PAL lores, the original's declared proportions *are* square. Revision 1's
1.0667 assumed the window fills the 4:3 face — which the AHRM itself
refutes: *"A starting position of ($81,$2C) centers a normal size display,
**leaving a border of eight low resolution pixels around the display
window**."* Told that, he chose **square pixels, 640 × 512**.

## Decisions

### D1 — Only the normally visible window is presented

The presented rectangle is the standard PAL display window: **periods
258..897 and lines 44..299** — 640 × 256 — of what the model emits.

- **Blanking is not presented.** A real Amiga showed the border, never the
  blanking.
- **The rectangle is FIXED in beam coordinates.** It is not the program's
  current `DIWSTRT`/`DIWSTOP`: the model recomputes that window every
  colour clock, and a presentation that resized itself would be its own
  defect.
- **No border is added.** The tube did show one, and the only size a
  primary source gives is the AHRM's schematic *"eight low resolution
  pixels"* — written of an NTSC figure, inconsistent with the AHRM's own
  tables (which imply 24 a side horizontally), and its right edge would
  cross the beam's line wrap. **Presenting a border is registered as an
  alternative with a trigger (D6.2), not adopted on a schematic sentence.**
- Inside the window the border colour is presented as the machine emits
  it: `COLOR00` is machine state, not a platform choice.

### D2 — The pixel aspect is 1 : 1, Commodore's declared value

**A PAL lores pixel is presented square.**

- **Why.** It is the value Commodore published for this mode, the value
  the operating system reported to applications, and therefore the value
  the era's software was written against: a circle its author drew round
  in pixels is round. §1.5's target is *"preservation of the original
  interaction experience"*, and that experience was composed on this
  geometry.
- **The physical alternative, recorded: ≈ 1.040.** From the Amiga's pixel
  period (140.97 ns) and PAL's active area (≈ 52 µs, ≈ 287.5 lines;
  ITU-R BT.470-6), a lores pixel on a correctly adjusted tube was about
  4 % wider than tall. It is a clean derivation from outside the project's
  corpus, and it is **not** chosen: the difference is smaller than the
  variation between two sets, because the 1084S's only size control was a
  rear **Vertical Height** pot and it had no width control at all. A
  number that a screwdriver changed is not the number to build on.
- **1.0667 is rejected**, and not merely as unsourced: the AHRM's border
  sentence refutes its premise.
- **A correction independent of the choice:** revision 1 attributed the
  ratio 59 : 54 to ITU-R BT.601. **That ratio does not appear in
  BT.601-7**, which specifies 720 samples at 13.5 MHz for a 4:3 picture;
  59 : 54 is a downstream convention, and applied to an Amiga pixel rather
  than to a 13.5 MHz sample it collapses into the 1.040 above.

### D3 — The geometry: 640 × 512, and nothing is resampled

**The framebuffer becomes 640 × 512.**

- **Horizontally: 1 : 1.** Each emitted period is one column. **There is no
  column map at all** — hires content keeps every pixel, lores content
  keeps its two-period pairs.
- **Vertically: ×2, exact.** Each model line is written to two rows.
- **A lores pixel is therefore two columns by two rows — square** — and a
  hires pixel is one by two, which is what the machine's own geometry
  says it is.
- **The platform layer adds nothing and discards nothing.** Every output
  pixel carries a colour the machine produced, and every colour the
  machine produced in the window appears. This is the property the other
  candidate geometries could not have: 640 × 480 needed an irregular
  15/8 vertical, 1024 × 768 an irregular 8/5 horizontal, and 341 × 256
  discarded 47 % of the periods.
- **The virtual height doubles for the flip**, as ADR-0052 D2 requires:
  640 × 1024 × 4 bytes = 2,621,440 (today 2,283,648).

### D4 — The cost, computed and read where it is read today

Per field, against today's path (which draws all 313 lines × 908 periods):

| | today | D3 | ratio |
|---|---|---|---|
| framebuffer stores | 284,204 | 327,680 | **1.15×** |
| per-field cache clean (ADR-0052 A1.1) | 1,141,824 B | 1,310,720 B | 1.15× |
| allocation, flip included (A1.2) | 2,283,648 B | 2,621,440 B | 1.15× |

- **No host projection is offered.** This project has three records of
  off-target reasoning about this path failing on the board (R0440's DMA
  copy, R0441's RGB565, ADR-0052 A1.3's host/A72 disagreement), and the
  terms that dominate — DRAM traffic shared with scan-out, and cache
  maintenance — do not exist on the host.
- **The reading is the R-PO stage that already exists**, with its ratified
  bars: **capacity ≥ 115** (ADR-0056 D8.6) and **busy+output ≥ 1.15×**
  (RTF-3). At 1.15× on a draw that costs 7–8 points of capacity, the
  expected loss is about one point; that is a projection from the
  project's own readings, not a measurement, and the reading decides.
- **No sitting is opened for this alone.** It rides an already-scheduled
  one, **on its own image** — never on R0454's, whose D8.6 comparison is
  valid only on the image it was pinned to.
- **A photograph is part of the acceptance**, not an afterthought: a
  fidelity release that reads a number and never looks at the screen has
  checked the wrong thing.

### D5 — Scanline treatment: none

No scanline simulation, no filter, no shadow-mask emulation. A CRT's line
structure is an artefact of the display device, not of the Amiga; it would
cost per-pixel work on the path D4 guards; and it is **decided, not
deferred** — if it is ever wanted it is a new decision with its own cost.

### D6 — Platform Output conventions, residuals and what is registered

These are Platform Output conventions in Francesco's sense — presentation
choices of the platform layer, none of them machine behaviour.

1. **The presented rectangle** (D1), **the square-pixel convention** (D2)
   and **the no-filter rule** (D3/D5).
2. **Residual — no border, and overscan is clipped.** Owner: Platform
   Output. Trigger: a program in scope that opens a window wider, taller
   **or shifted** relative to the standard one; or Francesco seeing
   content cut off or the picture sitting off-centre.
3. **Residual — interlace.** The model has interlace timing (ADR-0040);
   the presentation is progressive and takes one field. This **re-homes
   ADR-0052 D6 C4**, whose owner was the Historical Boot milestone, closed
   2026-09-12. Owner: Platform Output. Trigger: interlaced software in
   scope. (A 512-row buffer takes an interlaced 512-line picture at
   exactly ×1.)
4. **Residual — the aspect convention.** 1 : 1 is declared; ≈ 1.040 is the
   physical alternative. Trigger: a Commodore source that revises 44 : 44,
   or Francesco judging the picture wrong on the screen.
5. **Disclosed, unsourced:** the horizontal position of blanking in beam
   coordinates is in no primary source; the AHRM gives 368 displayable
   lores pixels and the RKRM 362, a 1.6 % discrepancy inside Commodore's
   own documents; the emulator sources that do position it disagree with
   each other. **Nothing in D1–D3 depends on any of it** — the window's
   own coordinates are sourced — and it is registered so that a future
   border or overscan decision knows what it lacks.
6. **The firmware's own scale is the pipeline's last stage** (§21.3), and
   it is not modelled. Under a continuous aspect-preserving fit, 640 × 512
   becomes 1350 × 1080 on a 1920 × 1080 display; under integer scaling it
   becomes ×2 = 1280 × 1024. **Both are acceptable**, which is why this
   geometry does not need the platform question answered before it ships.
   Trigger: a display on which neither happens.
7. **The window's coordinates now exist in two layers.** The model derives
   them from `DIWSTRT`/`DIWSTOP`; the platform holds them as constants.
   Gate 3 gives them **one spelling** — named constants in a shared header
   with the AHRM citation attached — and a repository check that they
   appear once, in the style of `tests/check_bus_discipline.sh`.

### D7 — What Gate 3 must verify on the board, and what fails silently without it

- **The granted geometry**, read back from the mailbox: 640 × 512 with
  virtual 640 × 1024. If the firmware refuses the doubled height,
  `double_buffered` stays 0, the flip becomes a no-op and **tearing
  returns with no message**. The stage prints the grant; the acceptance
  reads it.
- **The window's placement**: that the presented rectangle is the window
  and not an off-by-one neighbourhood of it — checked on the host against
  the model's own gate, and on the board by the photograph.

## Alternatives

- **(A) Square pixels at 1 : 1 — adopted** (D2, D3).
- **(B) The physical convention, ≈ 1.040.** Recorded, not chosen (D2).
- **(C) 1.0667, the window filling 4:3.** Rejected: the AHRM's border
  sentence refutes its premise.
- **(D) Present the AHRM's unblanked raster, 368 × 283 lores.** Rejected:
  it is the area the beam sweeps, which the AHRM says is *larger than the
  face of the screen can display*; its horizontal position is unsourced;
  and its right edge crosses the line wrap. It would replace one
  unsourced premise with three.
- **(E) 640 × 480, 1024 × 768, 1280 × 960.** All exactly 4:3, all rejected
  with 1.0667.
- **(F) 1280 × 1024** — the same square geometry at ×2. Rejected on cost:
  4.6× the stores for a picture the firmware can produce by scaling.
- **(G) Keep the raw 912 × 313 field.** Rejected: it presents blanking as
  picture.
- **(H) A user-selectable mode.** Rejected under §7.2: a switch is not a
  decision.

## Consequences

- Every Amiga screen is presented as its own software was written to be
  seen, with nothing added and nothing discarded by the platform.
- The output path does 1.15× the writes it does now.
- ADR-0044 D5's identity mapping ends: for the first time what appears is
  not one-to-one with what the machine emits — it is one-to-two
  vertically, and a crop horizontally.
- Programs outside the standard window are clipped until D6.2 fires.

## Future implications

- A non-Pi ARM64 HAL inherits the decision but not the geometry: the
  convention is 1 : 1 and the window; the buffer size is that board's
  choice.
- The interlace residual has a clean landing here: 512 rows take a 512-line
  interlaced picture at ×1, with no change of shape.
- If the border residual ever fires, the rectangle grows and the aspect
  does not: the border is presented at the same 1 : 1.

## Decisions for Francesco

1. **Ratify ADR-0058 revision 2** — the window (D1), square pixels as
   Commodore declared them (D2), 640 × 512 with nothing resampled (D3),
   the cost read where it is read today (D4), and **no scanline
   simulation** (D5).
2. **Nothing else needs your time now.** The reading rides a sitting you
   are already going to have, and it is one image.
