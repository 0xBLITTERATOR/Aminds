# ADR-0058 — The display fidelity mapping: what is presented, and in what shape

- **Status:** **RATIFIED by Francesco 2026-09-12 ("ratifico"), and
  target-validated on the Raspberry Pi 4 the same day. Amendment A2
  (interlace presentation, R0488) RATIFIED 2026-09-23 ("ratifico R0488"),
  option (b) of A2.D3 as recommended, and target-validated on the
  Raspberry Pi 4 the same day (the pictures stand still; D4's bars met).** How it was
  reviewed, what three blind Gate 2 passes changed, and what the board
  said, are in
  `releases/R0461_Display_Fidelity_Mapping/docs/adr_history.md`.
- **Release:** R0461, the first release of the Platform Output milestone.
- **It decides what the Roadmap named and reserved** (v1.4, §Platform
  Output): scaling, aspect ratio and scanline treatment. Frame pacing was
  settled by ADR-0052.
- **Amends** — from a repository sweep, not from recollection
  (`912`, `313`, `REQ_WIDTH`, `REQ_HEIGHT`, `on_line`, "full extent"):
  - **ADR-0044 D5** (the sink's geometry) and **D4** (the bring-up VERIFY
    list, which D7 extends — ADR-0049's in-place amendment of D4 is the
    precedent);
  - **ADR-0052 D2** (the framebuffer request), **A1.1** (the per-field
    clean's stated extent), **A1.2** (the init clear's extent) and
    **D6 C4** (the interlace item's owner) and **A1.6** (the tear
    residual's row count, which doubles; its extent in machine lines is
    unchanged);
  - `src/hal/rpi4/am_fb_rpi4.h`'s geometry constants and the comments
    deriving them;
  - **`src/hal/rpi4/main.c`'s two replica sinks** — `efficient_on_line`
    and `lut_on_line` — and the bands stage's "full extent" datum and its
    `912-pixel copy` comment. **This is the amendment the Gate 2 review
    caught: the R-PO stage does not draw through the shipped sink, and
    `+lut+audio` — the figure ADR-0056 D8.6 binds on — runs through
    `lut_on_line`.** Left unchanged under a 640 × 512 grant it would write
    periods 0..639 into rows 0..311, draw the wrong rectangle, read about
    30 % *cheaper* than today, and pass the bar on a path this release
    does not ship.
  - **Cited but not amended:** ADR-0047 `:394` and ADR-0048 `:89`, which
    state "912 × 313 × 4 bytes per frame" as a historical measurement; and
    ADR-0048 `:118`, `:122`, `:196`, which size the **unshipped** DMA
    staging path — precedent only.
  Nothing in `src/machine` changes.

## Context

### What the original was, in its makers' own terms

- **The standard PAL window** is `$2C81`/`$2CC1`. The gate is half-open —
  `p >= 129 && p < 449` and `vpos >= 44 && vpos < 300` — so the window is
  lores pixels **129..448** and lines **44..299**: **320 × 256** (AHRM ch. 3; the project's model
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
  Commodore-Amiga Technical Support). The same figure is what the display
  database's `DisplayInfo.Resolution` field holds, "ticks-per-pixel X/Y" —
  **a Release 2 interface, quoted here for what the number is, not as the
  1.3-era machine's own behaviour**. Its NTSC sibling,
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
- **The evidence is one document, and it is committed**:
  `releases/R0461_Display_Fidelity_Mapping/docs/investigation_pixel_aspect.md`
  carries the weighing, the ITU derivations, the 1084S facts and the
  59 : 54 correction; `releases/R0461_Display_Fidelity_Mapping/docs/sources/commodore_pixel_aspect.txt`
  carries
  the quotations.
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
- **The rule, in full, so Gate 3 invents nothing**:
  - a line with `vpos < 44` or `vpos > 299` is **dropped**;
  - otherwise source period `u`, for `258 ≤ u ≤ 897`, is written to column
    `u − 258`, and the line is written to rows `2·(vpos − 44)` and
    `2·(vpos − 44) + 1`;
  - periods outside `258..897` are **not written**;
  - **the second row may be written by any means Gate 3 chooses** — two
    pixel stores, or one store pass and a row copy. D4's store figure
    assumes the former; if Gate 3 chooses otherwise it re-derives that row
    in its brief;
  - **if a line publishes fewer than 898 periods** the missing columns are
    filled with the clear colour — **black, by C-PC1** (ADR-0052) — not
    left as they are: after the first
    two fields the back buffer holds the field-before-last's pixels, so
    "left alone" would show a two-field-old image rather than black;
  - **NTSC is out of scope** (Roadmap §12: A500 PAL), and an
    NTSC-configured machine is not presented by this decision.
- **A lores pixel is therefore two columns by two rows — square** — and a
  hires pixel is one by two, which is what the machine's own geometry
  says it is.
- **Within the presented rectangle, the platform layer adds nothing and
  discards nothing.** Every output pixel carries a colour the machine
  produced, and every colour the machine produced in the window appears.
  **Outside it, D1 discards by decision**: 268 of the 908 periods on every
  line and 56 of the 312 lines in every field. This is the property the other
  candidate geometries could not have: 640 × 480 needed an irregular
  15/8 vertical, 1024 × 768 an irregular 8/5 horizontal, and 341 × 256
  discarded 47 % of the periods.
- **The virtual height doubles for the flip**, as ADR-0052 D2 requires:
  640 × 1024 × 4 bytes = 2,621,440 (today 2,283,648).

### D4 — The cost, computed and read where it is read today

Per field, against today's path (which draws all 313 lines × 908 periods):

| | today | D3 | ratio |
|---|---|---|---|
| framebuffer stores | **312** × 908 = 283,296 | 256 × 640 × 2 = 327,680 | **1.16×** |
| per-field cache clean (ADR-0052 A1.1) | 1,141,824 B | 1,310,720 B | 1.15× |
| allocation, flip included (A1.2) | 2,283,648 B | 2,621,440 B | 1.15× |
| colour-LUT loads | 283,296 | 163,840 | **0.58×** |

*(A PAL field delivers **312** lines — `AM_TIMING_LINES_PER_FRAME_PAL`, and
`am_timing.c` forces the field flop to 0 with LACE clear. The
framebuffer's 313th row is the wrap line, which is why the clean and the
allocation rows use 313 and the stores row does not. Revision 2 used 313
throughout and reported 1.15×.)*

- **No host projection is offered.** This project has three records of
  off-target reasoning about this path failing on the board (R0440's DMA
  copy, R0441's RGB565, ADR-0052 A1.3's host/A72 disagreement), and the
  terms that dominate — DRAM traffic shared with scan-out, and cache
  maintenance — do not exist on the host.
- **The reading is the R-PO stage that already exists**, with its ratified
  bars: **capacity ≥ 115** (ADR-0056 D8.6) and **busy+output ≥ 1.15×**
  (RTF-3). The draw costs 7–8 capacity points (ADR-0048's `none` 125
  against the direct draw's 117/118), so at 1.16× the expected loss is
  **about one point** — a projection from the project's own readings, not
  a measurement.
- **The R-PO stage must implement D1 and D3.** Its two sinks are replicas
  of the shipped one (Amends, above). Any **drawing**
  configuration — `+fbeff`, `+lut`, `+lut+audio` — that does not implement
  the crop yields a **VOID** reading, whatever it says. The `none` control
  draws nothing by design and is unaffected.
- **What the reading can and cannot settle**. One point
  is an order of magnitude inside the **6.3 % image-level variance R0460
  measured and did not remove** — seven to eight points at these
  capacities. So this reading is a **bar check, not an attribution**: it
  answers "does the release still clear 115 and 1.15×?", and it cannot
  answer "what did D3 cost?". No later release may quote it as if it
  could.
- **If a bar is missed** (on ADR-0052 A1.7's precedent):
  the geometry stands — it is a ratified fidelity decision, not an
  optimisation — and **a cost lever opens as its own release** under
  §28.3, with the reading and the register row naming it. The geometry is
  not traded away on one capacity point.
- **Two ADR-0052 interactions, pre-disposed**:
  A1.3 attributes the clean's own share only on an image whose
  busy+output is within ±1 of 129, and D3 moves busy+output by design, so
  **on this image the clean's share is not attributable by A1.3's rule** —
  the binding bar alone decides. And **A1.4(b)'s trigger** (a clean share
  above 0.02×) may be in play at 1.15× and may not be readable; it is
  reported either way, and the row stays with its owner.
- **No sitting is opened for this alone: it is ONE EXTRA BOOT inside the
  sitting R0454 already needs**, on **R0461's own image** — never on
  R0454's, whose D8.6 comparison is valid only on the image it was pinned
  to. That boot's capture list is fixed here so it is conclusive in one:
  the R-PO capacity and busy+output lines, the granted geometry, the
  granted **virtual height** and **pitch**, `double_buffered`, and a
  photograph.
- **A photograph is part of the acceptance**, not an afterthought: a
  fidelity release that reads a number and never looks at the screen has
  checked the wrong thing.

### D4b — Why this comes out this way under §7.3

Written down because the release turns on two §7.3 questions and the order
decides both.

1. **Fidelity against fidelity** — 1 : 1 against ≈ 1.040. Rank 1 does not
   discriminate: both are defensible readings of the original, and the
   difference is smaller than the reference monitor's own height control
   produced between sets. **Rank 2, Architectural Correctness, decides**:
   only 1 : 1 admits an exact integer mapping from the Display
   Representation, so only 1 : 1 lets the platform layer present the
   machine without inventing or discarding pixels.
2. **Fidelity against performance** — the window at the declared aspect,
   bought at 1.16× the writes. **Rank 1 over rank 5**, with the cost
   guarded by a reading rather than allowed to decide the geometry (D4).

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
   Trigger: a display on which neither happens, **or a picture visibly
   softened**. A third reading — ×1, no scaling — is refuted by the
   photograph: 912 columns shown 1:1 would occupy under half the panel's
   width, and the band occupies about 95 % of it.
   **Under the continuous-fit reading the firmware performs a non-integer
   2.109× upscale**, and if its scaler filters then the exactness D3 buys
   ends at the framebuffer rather than at the panel. The stage is outside
   the project's control; it is named, not claimed.
7. **ADR-0052 A1.6's tear residual is stated in framebuffer rows**, and
   those now double: a step that crosses the field boundary carries twice
   as many rows of the next field into the half about to be presented.
   The tear's extent in **machine lines** is unchanged, which is what the
   residual is about; the row count in its text is not.
8. **The window's coordinates now exist in two layers.** The model derives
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
- **The bands stage looks different now, and that is expected, not a
  regression.** It renders through the shipped sink and picks its band
  from the whole field (`main.c:2618` — this line said `:1072` from R0461
  until 2026-09-23, stale since the file grew; corrected by ADR-0058 A2's
  sweep — `band = vpos * 8 / 313`), so after
  D1 only lines 44..299 are presented: **band 0 disappears** (it covers
  lines 0..38), band 1 shows its second half, and the rest are at doubled
  row height — **seven bands, the first partial**. Francesco inspects
  these captures himself, so the expectation is written before he sees
  it. If the stage's diagnostic value is wanted intact, Gate 3 may re-base
  the divisor on the presented span and record that.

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
- **(I) Publish the window's open range on the Display Representation** —
  a field on `am_display_line_t`, so the platform reads the window instead
  of holding its own copy. **It is the architecturally cleanest answer to
  the one boundary this release strains** (D6.7's two-layer spelling), and
  it is rejected here: it changes `src/machine` and the sink contract,
  which this release excludes, and §6.5 forbids the incidental refactor.
  Recorded so that D6.7's guard reads as a choice rather than the only
  idea.
- **(J) 960 × 768**, the deep investigation's own ×3 recommendation.
  Rejected: ×1.5 columns per period **resamples hires content**, which is
  the property D3 exists to keep.

## Consequences

- Every Amiga screen is presented as its own software was written to be
  seen, with nothing added and nothing discarded by the platform.
- The output path does **1.16×** the writes it does now (D4).
- ADR-0044 D5's identity mapping ends: for the first time what appears is
  not one-to-one with what the machine emits — it is one-to-two
  vertically, and **a crop on both axes**.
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

1. **Ratify ADR-0058 revision 3. RATIFIED 2026-09-12 ("ratifico").** — the window (D1), square pixels as
   Commodore declared them (D2), 640 × 512 with nothing resampled (D3),
   the cost read where it is read today (D4), and **no scanline
   simulation** (D5).
2. **One extra boot**, inside the sitting R0454 already needs, on R0461's
   own image, with D4's capture list — the R-PO capacity and busy+output
   lines, the granted geometry, virtual height and pitch,
   `double_buffered`, and a photograph. **Nothing beyond that.**

---

## Amendment A2 (R0488) — Interlaced fields are woven into the 512 rows; Residual D6.3's trigger has fired

> **RATIFIED by Francesco 2026-09-23 ("ratifico R0488"), option (b) of
> A2.D3 as recommended; TARGET-VALIDATED 2026-09-23** (Francesco's sitting:
> the demo's opening pictures stand still — "il video non balla più" — and
> the R-PO stage image read busy+output 135, capacity 132, D4's bars met;
> `releases/R0489_Audio_Status_Window/docs/board_sitting_2026-09-23/`).
> The amendment's drafting and review history — twenty blind Gate 2
> attempts, revision 21 ratified — is in
> `releases/R0488_Interlace_Presentation/docs/adr_history.md`, moved there
> at Gate 5 per the ratified-text rule. Drafted the day he reported, from the board and beside
> Amiberry, that Capricorn One's opening pictures *"ballano"* on Aminds and
> stand still there (`PLATFORM_INPUT_MILESTONE_STATE.md`, row **R-VID1**).
> Gate 0 record: `releases/R0488_Interlace_Presentation/docs/gate0_research.md`
> (all 50 corpus hits dispositioned). Blind Gate 2:
> `…/docs/gate2_blind_review.md`. No code is written until ratified.
>
> **Amends** (from a repository sweep whose SCOPE, terms and every hit's
> disposition are recorded in
> `releases/R0488_Interlace_Presentation/docs/amends_sweep.md` — written at
> revision 9 after eight attempts had each found a site a term-only sweep
> did not reach; the list below is that record's AMENDED rows): this ADR's **D2** (square pixels — under
> LACE a lores pixel is two columns by ONE row, the picture's aspect kept,
> A2.D1), **D3** (the row mapping, and its pixel-shape sentence — *"a hires
> pixel is one by two"*: one by ONE under LACE, A2.D1), **D4** (the cost table,
> A2.D3, and its parenthetical premise *"a PAL field delivers 312 lines"*,
> which holds with LACE clear only — under LACE the long field is 313 lines
> (`frame_line_count`, `am_timing.c:63–81`: `base + timing->lof`, with
> node004D's "312, then 313" at `:68–69`; `AM_TIMING_LINES_PER_FRAME_PAL 312u`,
> `am_timing.h:113`); the extra line, vpos 312,
> is outside the window 44–299, so the store counts stand and the premise is
> restated as LACE-clear), **D4b** (§7.3 weighing 2's *"bought at 1.16× the
> writes"*: 1.16× under (a), 0.58× under (b) — A2.D3; and D4's clean row,
> 1,310,720 B per field, which halves under (b) with LACE set), **D6.3** (whose
> "the presentation is progressive and takes one field" is the one
> "progressive" sentence this ADR carries), **D6.7** (*"those now double: a
> step that crosses the field boundary carries twice as many rows"* — under
> LACE a line is ONE row, A2.D1, so ADR-0052 A1.6's tear extent in rows
> equals its extent in machine lines there; the doubling D6.7 describes is
> the LACE-clear case only — and, from the same sweep, this ADR's own header
> Amends of **ADR-0052 A1.6** (*"the tear residual's row count, which
> doubles"*, `:19–21`) and A1.6's 2026-09-12 in-place annotation itself
> (`docs/adr/0052-real-time-governor.md:580–584`, *"rows DOUBLE … only the
> row count the eye sees doubles"*), both LACE-clear statements, annotated
> in place at Gate 3 with the LACE case), **D3 `:172`** (*"56 of the 312
> lines in every field"* — under LACE the long field is 313 lines and the
> discard is 57, vpos 312 being outside the window like the other 56),
> **this ADR's own header `:26–29`** (*"the R-PO stage does not draw
> through the shipped sink, and `+lut+audio` … runs through `lut_on_line`"*
> — the second clause is true; the first was over-broad WHEN RATIFIED:
> `+fb` and `+fb+audio` have drawn through `&g_fb_sink` since the RTF-3
> instrument's research commit `a2f5d0d0` (2026-09-06; `git log -S` on
> `r_fb = guest_measure_busy`), `busy+output`, capacity and paced since
> R0444 (`de32e155`, 2026-09-08; `git log -S` on `r_busyout`) —
> `main.c:3106`, `:3108`, `:3261`, `:3269`, `:3289` — and the replicas are the stage's
> OTHER sinks — corrected in place at Gate 3 with this note; the live
> register's replica row `PLATFORM_INPUT_MILESTONE_STATE.md:102` gains the
> same sentence), **and this ADR's own D4 `:207–211`** (*"Its two sinks are
> replicas of the shipped one (Amends, above). Any drawing configuration —
> `+fbeff`, `+lut`, `+lut+audio` — that does not implement the crop yields a
> VOID reading"*: the same over-broad premise, restated — the stage's
> drawing configurations also include `+fb`, `+fb+audio`, `busy+output`,
> `+pacing(capacity)` and `paced` through the shipped sink, which implement
> the crop by construction, and the replica list itself is short by one,
> `+fbeff+audio` (`main.c:3123`, printed `:3129`); corrected in place at
> Gate 3 with both completions; this ADR's own
> ratified body `:1–399` was read whole for this at revision 20 — attempt 19
> B-1 — and `:24–32`, `:201–211`, `:235`, `:327–333`, `:396` are its R-PO
> statements, the others already dispositioned), **ADR-0052 D2**'s 2026-09-12 annotation (*"horizontally 1:1 and
> vertically doubled"*, `0052:58–60`, and its `:63` *"the per-field clean's
> own figure"* under (b) — one of the five ADR-0052 items this
> ADR's header already amends; LACE-clear; annotated in place at Gate 3),
> this ADR's own header items `:17–18` (*"A1.1 (the per-field clean's stated
> extent)"* — per pair under LACE under (b)) and **D6.1** `:270` (*"the
> square-pixel convention (D2)"* — a summary of D2, amended with it), **D3
> `:158–162`**'s black-fill rationale (*"the back buffer holds the
> field-before-last's pixels"* — LACE-clear: under (a) the untouched parity
> row in the presented half is one field old, under (b) it is the other
> field of the current pair or, at a pair start, the pair-before-last; the
> rule stands, its reason is restated),
> **D7**'s fallback branch `:318–322` (under BOTH options of A2.D3 — (b)'s
> gated field shows a partially evicted picture there, (a) makes one store
> into the one buffer and combs for a field at LACE transitions), the Future-implications line `:384–385` "with no change of shape" (the pixel's
> shape does change under LACE, A2.D1), and this ADR's own **Consequences**
> — *"The output path does 1.16× the writes it does now"* (under LACE: 1.16×
> under (a), 0.58× under (b)) and *"one-to-two vertically"* (one-to-one
> under LACE); **R0461's frozen host test**
> `releases/R0461_Display_Fidelity_Mapping/tests/host/test_display_window.c`
> — the assertion at `:112–115`, *"the presented rectangle's ratio is the
> window's own, so lores pixels are square"*, the comments at `:100–101`
> and `:110–111` that state the two-row rule, the assertion at `:107–108`
> *"the window's last line is row 511"* (`2·(299−44)+1`: the LACE-clear
> second row; under LACE the long field's line 299 is row 510 and the short
> field's is 511), and the file header's *"the
> rectangle is square"* at `:14` — an
> older release's assertion amended in place because the ratified rule
> changes, stated in the assertion (CLAUDE.md's one permitted case); **ADR-0044 D1** (its named accepted
> rework, the `on_frame` field-parity extension, declined — A2.D2; and its
> `:69–74` sentence *"this release draws one field progressively"* with the
> 2026-09-08 re-deferral *"the interlace-to-rows mapping moves to the
> Historical Boot milestone, with real interlaced software as its
> trigger"* — the trigger A2.1 declares fired, the same sentence as `:300`), **D5**
> (*"progressive for now … one field per draw"*, `:197–199`, and its
> 2026-09-12 annotation *"each window line to TWO rows … two columns by two
> rows"*, `:207–209`) and its Future implication at `:300`; **ADR-0049 `:63`** ("progressive"); **ADR-0052 D6 C4** — whose
> R0461 annotation says *"write odd rows from the odd field"* in 1-based
> picture lines, which is A2.D1's parity 0 (row 0, 2, 4 …) in 0-based rows;
> the wording was reconciled in place AT DRAFTING (attempt 5, `0052:232–235`,
> labelled PROPOSED — the one in-place note that precedes Gate 3, because
> it changes no rule; its label is updated at Gate 3) — and, by A2.D3's chosen option:
> **under (a)**, **ADR-0052 A1.1**'s invariant *"nothing writes the half on
> screen"* AND the ratified statements that the double buffer REMOVES
> TEARING, which A2.D3 (a) concedes it no longer does under LACE — a
> seventh class, tear-freeness, distinct from A1.1's coherency and older
> than it (R0444): **D2** `0052:65–66` (*"double buffering to remove the
> tearing the single-buffer free-running draw had"*), **D2's close** `:81`
> (*"only tear-freeness is [affected]"*), **M1** `:85–86` (*"double buffering
> removes tearing, not the cadence beat"*) and **D4(b)**'s VERIFY item
> `:146–147` (*"a tear-free flip"*) — each annotated in place at Gate 3 with
> the LACE exception if (a) is chosen; under (b) all four stand; and, under
> (a) only, the two ratified TRIGGERS that detect that class stop
> discriminating designed behaviour from a regression — A1.6's
> scan-out-reads-RAM row `0052:569–573` (*"a streak reappearing"*, register
> twin `PLATFORM_INPUT_MILESTONE_STATE.md:105`) and A1.6's step-granular row
> `:590–592` (*"a tear observed at the frame boundary"*, register twin
> `:106`) — so under (a) both triggers are re-worded at Gate 3 to "on a
> LACE-clear display" and a laced-content streak or tear is charged to
> (a) by design; under (b) both stand as written; **under (b)**, **ADR-0052 D2** *"one mailbox message per field"*
> (`:73`), **A1** *"per field"* clean count (`:329–330`), **A1.1** *"18 calls
> per field"* (`:384–385`, and the shipped comment quoting it,
> `am_fb_rpi4.c:142`) and **A1.3(ii)** *"about 150 µs per field"* (`:442`) —
> once per field pair under LACE (a cadence, A2.D3); **ADR-0056 C-AD1's
> estimate** (`0056:351–355`, *"As an ESTIMATE, the picture itself is presented about one
> field (20 ms) after it is drawn … sound would trail the picture by roughly
> 22 ms"* — its arithmetic is offset = audio latency − video latency,
> 41.6 − 20): under (b) with LACE the long field is presented about two
> fields (≈ 40 ms) after it is drawn and the short field about one, so for
> laced content the offset is NOT uniform: about 41.6 − 40 ≈ 2 ms for the
> long field and ≈ 22 ms for the short — sound nearly in step with one
> field of each pair and trailing the other, an asymmetry within the pair,
> while the picture's own latency doubles for the long field. *(Revision 12:
> revisions 11 said "roughly doubled", which inverted C-AD1's subtraction —
> attempt 11 B-1.)* Disclosed here, annotated in place at Gate 3, and NOT
> re-tuned (`TARGET_FILL` is a queue-depth target, independent of video
> latency, set for the progressive case the R-PO stages measure; a
> laced-content offset is a Historical Validation observation, owner
> Platform Output, trigger: a laced program with synchronised sound whose
> offset is reported); **ADR-0056 A3.1** (`0056:1416–1418`, RATIFIED:
> *"It samples the whole queue once per field, in `gov_present_and_track`.
> That runs after the field's compute and its flip"*): under (b) the sample
> lives in the split-off per-field function, and on the gated field there
> is no flip and no clean, so the sample falls EARLIER by that work — the
> clean ≈ 150 µs (ADR-0052 A1.3(ii), `0052:442`) plus the mailbox
> round-trip, bounded by the ≤ 0.03× mandate (`0052:174–178`, ≈ 600 µs of a
> 20 ms field). What that moves, and what it does not, from the controller's
> own arithmetic (`am_audio_rpi4.c:777–789`: `err = fill − TARGET_FILL`,
> `dev_step = err·41/64`; `am_audio_rs_window.h:20–30`: `q_dl = fill −
> lead_us·55,441.5/10⁶`): an earlier sample finds the queue less drained
> by 55.44 pairs per ms, so the RAW `fill` — and with it `rs_step`, at
> A3's 35.5 units per ms (`0056:1429`) — alternates within the pair by
> roughly **5–21 units** at 25 Hz on laced content (0.15 × 35.5 = 5.3;
> 0.6 × 35.5 = 21.3); `q_dl` does NOT move, because the same Δt enters the
> lead with the same 55.44 pairs/ms and cancels — the missing work IS the
> late-sampling term with the opposite sign. What remains is second order:
> the alternating `rs_step` is itself the production rate, and ±21 units of
> 65,536 over a field's ≈ 1,109 pairs is ≈ ±0.35 pairs of `q_dl` motion —
> immaterial against A3.5's pre-declared `q_dl_dmax5` zones (39 pairs, 46 on
> Kickstart, `am_audio_rs_window.h:31–35`), which (b) therefore leaves
> standing; "unperturbed" means to that order, not exactly. *(Revision 13: revision 12 said the opposite of
> `q_dl` — attempt 12 B-1.)* Disclosed as (b)'s cost to the audio path, not
> hidden behind "the controller keeps running once per field", and
> observable by the very instrument R-AUD1 owes (the controller's per-window
> step range); trigger: that instrument showing a 25 Hz alternation on laced
> content, owner Platform Output. The shipped comment of A3.1's statement,
> `src/hal/rpi4/am_audio_rs_window.h:26–29`, and the live register's rows
> `PLATFORM_INPUT_MILESTONE_STATE.md:111` (the A3 window bound, *"sampling
> the queue at the field's compute-and-flip end"*) and `:113` (the pitch
> term, *"after the field's compute and flip"*) are annotated with it at
> Gate 3; **ADR-0052 M1**
> (`0052:83–88`, *"presenting 50 Hz PAL fields on a ~60 Hz HDMI scan-out
> beats at 10 Hz (some fields shown for two refreshes, some for one)"*):
> under (b) laced content is presented at 25 Hz, 60/25 = 2.4 refreshes per
> presentation — two or three — beating at 5 Hz; M1's figure is the
> progressive one; the root document
> `ANNEX_Latency_Budget_Platform_Output.md:62` (*"Tight double: +0–20 ms"*),
> the row C-AD1 cites, becomes +0–40 ms for laced content under (b), and the
> ANNEX's sums derived from it (`:66–68`, *"engineered configuration +8–35
> ms ≈ +0.5–1.5 PAL frames"*, and `:71–72`, *"sits at or under the
> threshold"* of the 20–50 ms band) become +8–55 ms for laced content:
> ≈ +0.4–2.75 PAL frames by exact division — the ANNEX's own "+0.5–1.5" for
> 8–35 ms follows no rule this amendment can reproduce (8/20 rounded up,
> 35/20 rounded down), so the annotation writes the exact-division figure
> and says so rather than inventing a second convention *(revision 16:
> revision 15 offered "+0.5–2.75" as the ANNEX's rounding, which it is
> not — attempt 15 C-2)*; at the top of the range the sum is above the
> band's upper edge.
> A fifth class follows from the fourth — the ANNEX's BUDGET and OBJECTIVE,
> stated as an allocation OF the amended table rather than a figure in it:
> §5 (`ANNEX:130–136`, *"end-to-end input-to-photon latency ≤ (measured
> typical A500+CRT chain) + 25 ms (one PAL frame), stretch objective +10
> ms; allocated per stage as in §3's engineered column"*), §4's *"this
> annex's +10 ms stretch objective is conservative"* (`:113–115`), and
> `ANNEX_Reactivity_Mechanisms.md:23–26`, which restates the objective:
> under (b) the display-buffering stage alone is +0–40 ms for laced
> content, so the +25 ms cap is exceeded at the top of the range and the
> +10 ms stretch is out of reach for laced content; both ANNEXes are
> non-normative and stated for the progressive case, and are annotated in
> place at Gate 3 with the laced-content exception and its reason — the
> figure is disclosed and not engineered away here (a 50 Hz laced
> presentation is option (a), or C-IP1's trigger). Under
> EITHER option `am_fb_rpi4.c:616–617` (*"the governor toggles back_parity
> each field, so the field is composed off-screen and presented by the
> flip"*) is false under LACE — under (b) the gated field neither flips nor
> toggles; under (a) the second store composes on-screen — and is
> re-derived at Gate 3, together with its declaration-site twin
> `am_fb_rpi4.h:91–94` (*"the governor toggles it each field and the flip
> presents the other half"* — "each field" wraps across `:92–93`, which is
> why the line-based cadence grep missed it; the header was not on the
> end-to-end read list either, and now is — attempt 18 B-1) and, under (b),
> the same header's `am_fb_rpi4_flip` contract `:142–143` (*"present the
> field"*: under LACE one flip presents a half holding a woven PAIR —
> A2.D3 (b)'s "every rule about WHAT a flip presents is untouched" names
> A1.1, the clean before the post and R0456's guarantee, and this
> statement of the flip's UNIT is the one it changes — attempt 19 C-3). In place, to be annotated at Gate 3: `include/aminds/
> am_display_sink.h:60–64` (the named rework); `src/hal/rpi4/am_fb_rpi4.h:35–36`
> (*"doubled vertically: 640 x 512"*) and `:45–49`;
> `src/hal/rpi4/main.c:1023–1025` (`gov_present_and_track`'s header, *"the
> per-field governor work … present the field by the zero-copy flip … then
> run the elastic audio controller once"* — the function (b) splits, the
> last clause the one it keeps per field) and `:1083–1084` (ADR-0056 A3.5's lead anchored to
> *"the controller's sample inside `gov_present_and_track`"*, re-anchored
> to the split-off per-field function); `:2156–2163` (the `gov_prime` idempotence comment,
> whose stated premise — "has just flipped to p" — is false on a gated field
> under option (b) while its conclusion, `back_parity == last_flip_parity ^
> 1`, still holds; the comment is re-derived — the register's R0475
> row `PLATFORM_INPUT_MILESTONE_STATE.md:241` — "R0475 GATE 4, FIRST
> SITTING" — repeats that premise as evidence of the day and is HISTORY,
> not amended);
> `src/hal/rpi4/am_fb_rpi4.c:557–559` (*"Progressive for now — interlace
> field alternation reaches rows at the pacing release"* — superseded by
> A2.D1, the comment re-derived), `:580–582` (*"rows 2·(vpos − 44) and +1,
> which makes a lores pixel two columns by two rows — square"* — the
> LACE-clear rule, the LACE case added), `:600–602` (the black-fill comment,
> D3 `:158–162`'s shipped twin: *"the field-before-last's pixels, because
> this is the back buffer"* — restated per option with the ADR sentence;
> *revision 18: revisions 13–17 covered all three sites with this third
> gloss — attempt 17 B-1*), `:639` (the second store, skipped under LACE
> under (b)), `:642–645` (the short line's black fill of `row2`: skipped
> under LACE under (b); under (a) blacked at the parity row in both halves
> — one spelling of this loop throughout, the `for` at `:642` to the brace
> at `:645`);
> and the two R-PO stage sinks `main.c:355` `efficient_on_line` and `:437`
> `lut_on_line` (with `nullfill_on_line`'s header at `:333–336`, *"640
> periods x 2 rows"* — a third R-PO sink that copies nothing),
> which replicate `top = win_row * 2` and the double store (`tests/
> check_display_window_spelling.sh` check 4 binds the three sinks to NAME
> the window constants, not their row arithmetic) — **they keep the
> progressive mapping unchanged, because the R-PO stages run the frozen
> guests with LACE clear (no R-PO guest sets BPLCON0's LACE bit:
> `guest_image_busy.h` writes `$1200`, the others touch no `$DFF1xx`), so
> the amended BRANCH is never entered on their workload; a comment at each
> replica says so.** The amended TEST is another matter: `fb_on_line` is
> the shipped sink of BOTH images, and the R-PO stage draws five of its
> readings through it — `+fb`, `+fb+audio`, `busy+output`,
> `+pacing(capacity)` and `paced` (`main.c:3106`, `:3108`, `:3261`, `:3269`,
> `:3289` pass `&g_fb_sink`; `:3252–3254`: *"same sink the pacing run draws
> through … this is the RTF-3 reading"*) — so the per-line `lace` test
> A2.D1 adds runs on the R-PO workload too. **Its placement is decided
> here, not left to Gate 3:** ONE test per line, at the top of `fb_on_line`
> where `top` is computed — selecting the row rule and the loop bodies (a
> doubled-store body and a single-store body, for BOTH loops that store:
> the pixel loop `am_fb_rpi4.c:628–640` and the short line's black fill
> `:642–645`) — never a per-pixel predicate
> inside a store loop; so the added cost on the LACE-clear workload is 256
> tests a field against 1,280 stores a line, which is what licenses the
> "unchanged within ±1" expectation below. **D4's board readings — R-PO capacity
> ≥ 115 and busy+output ≥ 1.15× (RTF-3) — are therefore re-owed in form**,
> and are read in the same sitting as the Kickstart boot, one extra boot of
> the stage image; the expectation, written before the reading: unchanged
> within the status line's ±1, and any drop attributed before the freeze.
> *(Revision 15: revisions 7–14 said the reading was "not re-owed" because
> "the R-PO stage cannot see it (it measures the replicas)" — false, attempt
> 14 B-1; the replicas are the stage's OTHER sinks.)*

### A2.1 — Why: the trigger, and what was measured

**D6.3 said** *"the presentation is progressive and takes one field …
Trigger: interlaced software in scope. (A 512-row buffer takes an
interlaced 512-line picture at exactly ×1.)"* **The trigger has fired — and
D6.3's own wording was wrong about what the sink does:** it does not take
*one* field, it takes *every* field into the same rows, which is why the
picture moves. The residual's diagnosis is corrected here; its landing was
right. **D6.3 CLOSED 2026-09-23 at R0488's Gate 5:** the woven presentation
shipped and was seen still on the board.

**MEASURED, host** (`releases/R0488_Interlace_Presentation/tools/run_frames.c`
— a frame dumper over the host machine with the display sink attached,
hashing every published line of every field; the capture is committed at
`…/docs/host_capture_frames_2236_2247.txt`): Capricorn One at frames
2236–2247 runs with `timing.lace = 1` (printed in the capture) and
`bplcon0=$C004` — HIRES, BPU = 4, LACE (read from the machine at vpos 44 of
the same frames, printed in the capture's revision 3), and **every field is
identical to the field two before it and differs from the field one before
it in 122 lines (vpos 107–229)**. That is an interlaced picture, the two
fields carrying the two halves, exactly as ADR-0040's timing lets the model
produce it.

**What the sink does with it** (read from the code: `src/hal/rpi4/am_fb_rpi4.c:561–646`,
`fb_on_line`): every window line is written to rows `2·(vpos − 44)` **and**
`2·(vpos − 44) + 1` — D3's line doubling — regardless of field. So the two
fields land on the same rows in turn and the picture alternates between
its two halves at 50 Hz: the dance. Amiberry is named only for what
Francesco saw beside it (an observation of another emulator, hypothesis
grade under the WinUAE/vAmiga policy); the diagnosis rests on the dump and
the code.

**Not a machine defect.** The model's fields are right; the mapping from
field to rows is a Platform Output convention, this ADR's subject.
`am_display_line_t`, `src/machine/`, the timing: untouched (§7.3 ranks 1–2
respected; §6.5).

### A2.2 — Ground truth: which field is which

The corpus was swept for *long frame / LOF / odd field / even field / half
line / interlace*: 50 nodes, every one dispositioned in the Gate 0 record.
The ones that carry the question:

- **node0074** (*3 / Modulo in Interlaced Mode*): *"Line 1 START, Line 2
  START+40, Line 3 START+80 …"*; *"For odd fields, the bitplane pointers
  begin at START. For even fields, the bitplane pointers begin at
  START+40."* — **the odd field carries the picture's lines 1, 3, 5, …; the
  even field lines 2, 4, 6, …** (lores, modulo 40).
- **node005C** (*2 / Using the Copper In Interlaced Mode*), Figure 2-1: the
  odd field drawn as lines 1, 3, 5 **with line 1 at the top**.
- **node0069** (*3 / Selecting Horizontal and Vertical Resolution*), Figure
  3-5: *"In interlaced mode, the scanning circuitry vertically offsets the
  start of every other field by half a scan line"*, Odd Field → Line 1, Even
  Field → Line 2. **It does not say which field is offset.**
- **node0083**: *"for interlaced mode the display window should be an even
  number of lines in height to allow for equal-sized odd and even fields"* —
  the 256-line window weaves to 512 rows whole.
- **node02CD** (the manual's interlace example, hires, `BPL1MOD = 80`):
  *"If LOF = 0, this is a short frame and the bitplane pointers are set to
  point to $20050. If LOF = 1, then this is a long frame and the bitplane
  pointers are set to point to $20000. This keeps the long and short frames
  in the right relationship to each other."* — **the long frame shows the
  first line (START), the short frame the second (START + one 80-byte hires
  line)**; the read is made in the vertical blank (*"it sits in a loop waiting for the
  vertical blanking interval. When it comes, you check the LOF …"*).
- **node018A** (VPOSR): *"Bit 15 Long frame/short frame. 0=short frame"*,
  and, two paragraphs below in the same node, in its list of the registers'
  positional resolution — a light-pen sentence: *"2 scan lines in interlaced
  mode (However, if you know which interlaced frame is under display, you
  can determine the correct position)"* — the frame under display is
  knowable; **that LOF, the bit this node defines, is what names it is this
  amendment's reading**, the premise leg 2 needs; **node015F**: *"Bit 15 LOF (Long-frame bit). Used to
  initialize interlaced displays"*; **node0045** (the register summary's
  VPOSR/VPOSW row): *"LOF=Long frame (auto toggle control bit in BPLCON0)"* —
  LOF is VPOSR's bit, its auto-toggle is controlled by BPLCON0's LACE
  (node0022); **node004D** and **node0085**: the long/short alternation and
  the line counts, already ADR-0040's sources.
- The model's field flop `timing.lof` is *1 while the current field is the
  LONG one* (`am_timing.h:176–186`, ADR-0040), toggling **at the field wrap**
  — before the field it labels (`am_timing.c:184–196`) — while LACE stands,
  and forced to 0 when LACE is clear (C-IL2/C-IL3).

**F-IP1, decomposed.** Two legs:

1. *The odd field is the picture's upper line of each pair* — **SOURCED**
   (node0074's table, node005C's figure, node0069's figure).
2. *The long frame (LOF = 1) is that field* — **DERIVED from node02CD
   (START ↔ LOF = 1) with node018A's premise that LOF names the frame under
   display**; the residual inference is that node02CD's read in the vertical blank
   precedes the frame it sets up — the
   model's flop toggles at the wrap, before the field it labels, so the model
   satisfies it.

**Leg 2 and the demo, MEASURED — and what the measurement can and cannot
say** (the same dumper; `docs/host_capture_frames_2236_2247.txt`): weaving
each field with its predecessor both ways over the interlaced region (vpos
107–229) and summing the vertical channel differences between adjacent rows
gives **76,608 with the long field on top against 116,790 with the short
field on top — ratio 1.52, on every field pair** (over the whole window,
76,644 against 116,952). **But the demo reads VPOSR exactly once per field**
(the same capture counts the CPU's `$DFF004` reads per field: the first
printed value, 496,002, accumulates from power-on to the first weave block;
every field after it reads 1) and chooses which half-picture to draw from the model's own LOF —
node02CD's idiom. So the measurement shows that **the model's LOF and the
demo's use of it are self-consistent under F-IP1's weave**: invert the
model's flop and the demo's content inverts with it, leaving both energies
where they are. It does **not** discriminate the hardware's LOF polarity,
and it says nothing about programs that alternate fields without reading
VPOSR, for which the absolute phase is derivation only. Leg 2 stands on
node02CD and node018A as derived above; the host figure is a consistency
check, not a corroboration. Revision 1 of this instrument read `lof` at `on_frame`,
which fires *after* the wrap has toggled the flop, and reported the inverse;
the parity is now latched at the field's first window line — the mistake
A2.D2 guards against in the HAL.

### A2.3 — The decisions

**A2.D1 — Under LACE, a field's line goes to ONE row: `2·(vpos − 44) +
parity`, parity 0 for the long field (`lof = 1`) and 1 for the short field
(`lof = 0`); nothing is doubled.** The 512-row buffer holds a 512-line
picture at ×1: width 640, the window, unchanged. **D2 is amended:** under
LACE a lores pixel is **two columns by one row** — an interlaced line is half
the height of a progressive one on the tube, so the picture's aspect is what
D2 declared; the pixel is not square there, and this ADR now says so — and
D3's *"a hires pixel is one by two"* becomes one column by ONE row under
LACE (the picture this amendment exists for is hires: `bplcon0=$C004` on
every captured field). Under LACE = 0 the line is doubled exactly as D3 says
today, and D6.7's row-doubling of ADR-0052 A1.6's tear extent holds there
alone: under LACE the tear's extent in rows is its extent in machine lines. The short-grant guard
becomes `top + parity < fb->height` under LACE (today's `top + 1 <
fb->height` stays for the doubled case). D6.3's "the presentation is
progressive and takes one field" is superseded by A2.1 and this clause;
ADR-0044 D5's "progressive for now … one field per draw" becomes
"progressive under LACE = 0, woven under LACE = 1".

**A2.D2 — The field's parity reaches the sink once per field, from the
timing's flop, read AFTER the wrap — by the governor's per-field function,
on every path that has a governor, whether or not that path draws; on the
paths that have no governor, the sink presents progressively by its initial
state, which `am_fb_rpi4_init` establishes.** The classification is by
GOVERNOR, because under option (b) the gated thing is the flip, and the
flip belongs to every caller of the split function, not only to the paths
that draw. **Paths with a governor** (`gov_field_paced` / `gov_field_measure`
→ the split `gov_present_and_track`, `main.c:1049`, `:1080`; five installs):
the Kickstart image's `guest_run_kickstart` (`:3049`, `ks_field`), the R-PO
stage's `+pacing(capacity)` and `paced` (`guest_measure_pacing`, `:3269`,
`:3289`, `on_field` at `guest.h:44–48`) — these three draw through
`fb_on_line` — and the two audio stages `guest_play_scale` (`:2915`) and
`guest_play_music` (`:2993`), which flip once per field through
`gov_field_paced` and never draw: the boundary read and the
`am_fb_rpi4_set_field` call live in the per-field function, so all five
receive them; on the two audio stages the flip gating is keyed on the same
`timing.lace`, which their guests never set (`k_guest_image_scale`,
`k_guest_image_valkyries` write no `$DFF100`; `BPLCON0` appears in
`tests/execution/busy.c:195` and `busy_real.c:186` only, both `$1200`), so
their flip stays per field — a premise stated, not assumed (§7.2).
**Paths without a governor** — the R-PO stage's `+fb`, `+fb+audio` and
`busy+output` (`guest_measure_busy`, `:3106`, `:3108`, `:3261`, `guest.h:26–29`,
no `on_field`) and the bands stage (`:2595–2596`, attached bare) — never
call `set_field`. **Rule:** `am_fb_rpi4_init` sets `lace = 0` and the field
parity to 0, explicitly, beside its existing `back_parity = 0` and
`last_flip_parity = 0` (`am_fb_rpi4.c:368`, `:371`; the header's `:126`
documents the latter); a path that never calls `set_field` therefore draws
every line doubled, exactly as today. Every such path runs a guest with
LACE clear (the R-PO guests, the bands stage's COLOR00 writer), so this is
also what they should show; a future guest that set LACE on such a path
would dance, as today, and its owner would add the governor. Seven draw
paths in all through `fb_on_line`, five flip paths; the two sets overlap in
three. *(Revision 17: revision 16 wrote "five shipped draw paths" over a
list of seven, and classified by drawing, which missed the two audio
stages — attempt 16 B-1/B-2. Revisions 1–15 stated the boundary read for
the governed draw paths only.)* The HAL reads `timing.lof` and
`timing.lace` at the field boundary it already owns — `gov_present_and_track`
runs in `on_field`, which fires after the step that crossed vpos 0, when the
flop already carries the NEW field's value (`am_timing.c:184–196`;
`guest.c:850–854`) — and hands them to the sink
(`am_fb_rpi4_set_field(fb, lace, lof)`) before that field's window lines
arrive. **Why the latch is safe:** the window is lines 44–299; the boundary
read falls within one step of vpos 0, and a step is one instruction with
its waits — Francesco's status lines of 2026-09-22, transcribed in
`releases/R0484_Denise_Serializer_Step/docs/board_sitting_2026-09-22/`,
record `max_step_cck` between 67 and 268 on the demo (`capture3_demo.txt`)
and 392 across a commit on the Workbench (`capture2_…txt`, t=140 s), i.e.
under two lines; the widest on the whole record is the Copper-held step of
68,241 CCK ≈ 300 lines (this amendment's conversion, 68,241 / 227; ADR-0052
A1.6 / G3-F1 state it as *"about 300 rows"* before R0461 and *"about 600
rows"* after, `0052:579` and `:582`;
`PLATFORM_INPUT_MILESTONE_STATE.md:106`), dissolved by R0458 for the
Kickstart boot only — see the residual below; lines 0–1 may be published
before the latch and are outside the window; every window line is published inside its own
field. **The 44-line margin between the wrap and the first window line is
the guarantee.** **C-IP2, a convention stated:** `timing.lace` is republished
from BPLCON0 every clock while the model fixes a field's laceness at the
wrap (C-IL1); a BPLCON0 write in the ~1 line between the wrap and the
boundary read would give the HAL a value the field did not use. The window
of exposure is one step after the wrap — under two lines on every capture,
up to R-IP1's class below — and the consequence one field's row mapping;
trigger: a program observed writing LACE in that window. **R-IP1, a residual
(owner Platform Output):** a single step that spans the wrap by more than
44 lines — the class of the Copper-held step G3-F1 recorded — would publish
window lines of the new field before the boundary read, with the previous
field's parity, for that one field; the demo's and the Workbench's steps
are under two lines, and R0458 dissolved the known case for the boot.
Trigger: any capture with `max_step_cck` above 44 lines × 227 CCK ≈ 10,000
on a laced display. *Declined,
explicitly:* ADR-0044 D1's named accepted rework — `on_frame` gaining field
parity and length — is not taken: the HAL already reads the timing directly
at this boundary (the governor's `timing.cck`), and a machine-side signature
change for a value the HAL has is not the smallest change (§6.5).
`am_display_line_t` is not changed either.

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **For the Kickstart image the parity is the marker's**, read at the wrap clock and carried in the log (`field_lace`, `field_lof`, D6); the governor's per-field body takes it as an argument and the board calls it after the drain, once per step (D8, Form H, decided by Q7); the paths without a log are unchanged.

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** R-IP1's trigger stands as written ("on a laced display"); the non-laced effect of a wrap-spanning step is a separate row (C-PRES-MIX). **R-IP1's exposure is unchanged** (HEAD's picture, Form H); **C-IP2 is closed for a logged machine** (the HAL's parity is the wrap tick's, D6) and unchanged for a machine without a log. The row's live owner is *Components on Cores* (ADR-0072 Register).

**A2.D3 — The double buffer under LACE: ONE decision for Francesco, two
options, both exact in what they present.** ADR-0052 D2's zero-copy flip
presents one half per field and draws into the other. Under LACE a per-field
flip would put every long field in one half and every short field in the
other, and each half would show its other parity's rows stale. Two ways out:

- **(a) Write each laced line to BOTH halves at its parity row; flip per
  field as today.** Each field appears as soon as it is drawn (50 Hz).
  **On the single-buffer fallback** (`double_buffered == 0`,
  `am_fb_rpi4.c:471`, `:621–624`: `back_off` is 0 and there is no second
  half — the allocation may be exactly `height` rows) the second store is
  NOT made: one store at the parity row into the one buffer, the flip a
  no-op as today, and the picture combs for one field at each LACE
  transition exactly as under (b) on that branch — stated so that "both
  halves" has a referent on every branch and a literal implementation
  cannot write past the allocation *(revision 20: attempt 19 B-2)*; D7's
  fallback branch gains this sentence under (a) as it gains (b)'s.
  **Cost:** the per-field stores are 256 × 640 × 2 = 327,680 — D4's figure,
  unchanged in count but not in reason (two halves, not two rows); the clean
  and the flip stay per field. **What it gives up:** ADR-0052 A1.1's ratified
  invariant — *"during a paced run nothing writes the half on screen"* — the
  second store lands in the half being scanned out **through the cached
  mapping** (`am_fb_rpi4.c:670–680`, R0436's finding), and that half is
  cleaned only at the flip that next presents it, two field boundaries
  later (the parities alternate: `main.c:1028–1032` cleans and presents
  `back_parity`, then toggles) — so what reaches the
  screen mid-field is whatever cache eviction has written back, in
  arbitrary order: the stale-row / streak class G4T-F1 that A1.1 was
  written to close, plus tearing against the scan (the flip itself still
  presents only what is in RAM: `am_fb_rpi4_flip` cleans the presented
  half before the mailbox post, so R0456's *guarantee* holds; its *freedom
  from tearing and staleness* does not);
  in steady state the two halves are byte-identical after each field, so
  under LACE the flip presents a buffer indistinguishable from the one on
  screen (during the 0→1 transient one parity is a field older in the half
  being drawn, A2.D4). Option
  (a) **amends A1.1** with a LACE exception.
- **(b) Draw only into the back half; flip once per FIELD PAIR.** The rule,
  in full, so Gate 3 invents nothing: at the boundary the HAL reads the NEW
  field's `lace` and `lof`. **If `lace` is clear: flip and toggle every
  field, exactly as today.** **If `lace` is set and the new field's `lof` is
  1:** the back half holds a complete pair (a long field at rows 0, 2, 4 …
  and a short field at 1, 3, 5 … — or, at the LACE 0→1 boundary, the last
  progressive field doubled) — flip and toggle. **If `lace` is set and the
  new field's `lof` is 0:** a long field was just drawn; do **not** flip and
  do **not** toggle, so the short field lands in the same half. **The elastic audio
  controller keeps running once per field** — only the flip and the parity
  toggle are gated; `gov_present_and_track` is split accordingly. **Cost:**
  per-field stores 256 × 640 × 1 = 163,840 (half of D4's row), the clean
  and the mailbox flip every other field; the progressive case unchanged.
  **What (b) amends in ADR-0052 — a CADENCE, stated so the comparison with
  (a) is honest:** D2's *"one mailbox message per field"* (`0052:73`), A1's
  *"one clean of … cache lines … per field"* (`0052:329–330`) and A1.3(ii)'s
  *"about 150 µs per field, for the clean"* (`0052:442`) all become
  once per FIELD PAIR under LACE; D4's clean row (1,310,720 B per field)
  halves there. Every rule about WHAT a flip presents — A1.1's *"nothing
  writes the half on screen"*, the clean before the post, R0456's
  guarantee — is untouched. **A1.1 intact, no copy, no front-buffer write, R0456 untouched.** **What it
  gives up:** laced content is presented at 25 Hz — the long field waits one
  field (up to 20 ms) for its partner; a monitor drew it at once. The region
  outside the window is never written by either option and is black from
  the allocation clear (C-PC1), so a two-field-old half shows no stale rows
  there. In the single-buffer fallback (`double_buffered == 0`,
  `am_fb_rpi4.c:741–747`) the flip's clean is the deliberate path that puts
  pixels into RAM, but lines are also evicted before scan-out in cache order
  (`am_fb_rpi4.c:670–675`); under (b) the clean runs once per pair, so during
  the gated field the screen shows whatever eviction has written — a
  partially updated, combed picture for one field, the stale-row class
  (a) is charged with — on that branch only. D7's fallback branch gains
  that sentence; the board's normal double-buffered path is unaffected.

**Recommendation, recorded: (b), with the weighing done at rank 1 first.**
Neither option touches the machine. At **rank 1 (Historical Fidelity of the
presentation)** each deviates from the monitor once: **(b)** presents a
laced field up to 20 ms late — the monitor drew each field as it arrived and
nothing on the machine ever held one — while **(a)** presents each field on
time but lets rows tear and go stale mid-field, which no monitor did either.
A late whole field against a torn one: the tube never showed the second, and
the first is what every deinterlacing display shows — rank 1 does not
settle it cleanly, and this ADR says so rather than pretending it does
(D4b's own manner). (b) also carries two audio-side consequences on laced
content, stated in the Amends: the A/V offset becomes asymmetric within the
pair (≈ 2 ms / ≈ 22 ms, ADR-0056 C-AD1's arithmetic) and the controller's
sampled lead alternates by the gated field's missing flip-and-clean work
(≈ 5–21 `rs_step` units at 25 Hz, ADR-0056 A3.1; `q_dl` unmoved); (a) carries neither, and
carries the stale-row class instead. At **rank 2 (Architectural Correctness)** the two
separate — not because one amends ADR-0052 and the other does not (both
do), but in WHAT they amend: **(a)** amends an INVARIANT, A1.1's coherency
rule, and re-opens the stale-row class R0456 closed; **(b)** amends a
CADENCE — how often the flip and the clean run under LACE — and leaves
every invariant about what a flip presents intact. A rate can be changed
without changing what is true of each flip; an invariant cannot. Rank 2
prefers (b). *(Revision 10: until revision 9 this sentence said "(b)
changes no ratified rule", which `0052:73` falsified; attempt 9 B-1.)*
**Francesco decides; the amendment is written so that either
choice needs no further text beyond deleting the other.**

> **[Annotated by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b").]** **The flip's unit** (ADR-0084 D4, Amends row 12): option (b)'s "the flip's unit is the half" holds for every image without the flip core; in the flip-core image the unit is a buffer index of the granted count, with the lace gating kept exactly (the parity travels with the post).

**A2.D4 — Transitions.** LACE 0 → 1: the two halves hold two consecutive
progressive fields, doubled; the first laced field is a long one (C-IL2) and
overwrites its parity rows; the other parity's rows keep progressive lines
until the first short field — one field under (a) (in the half being drawn;
the presented half is two fields old there), until the pair completes under
(b). LACE 1 → 0: the flop is forced to 0 at the wrap (C-IL3) and the boundary
takes the progressive path — it flips at once. Under (b), if the last laced
field was an unpaired long one, the half presented holds that long field at
rows 0, 2, 4 … against the short field of the PAIR BEFORE LAST at 1, 3, 5 …
— traced through the flip (`main.c:1026–1032`: present the completed half,
draw into the other): pair *n* completes in one half; at L(n+1)'s boundary
that half is presented and drawing moves to the other, which holds pair
*n−1*; L(n+1) overwrites its parity-0 rows and leaves S(n−1) at parity 1;
so the comb is L(n+1) against S(n−1), three fields older, not S(n), which
sits in the other half and is never shown combed *(revision 14: revisions
5–13 said "the pair before it" — attempt 13 B-1; the Amends' "at a pair
start, the pair-before-last" was already right)*:
**one field (≤ 20 ms) of comb is presented**, then the first progressive
field doubles its lines and overwrites both parities. Under (a) both halves
are woven and the transition shows no comb. Stated as the bounded transient
it is.
Reset: `lace` and `lof` are 0 after reset (ADR-0040); the sink is told so at
the next boundary. NTSC: outside D3's presentation, unchanged here.

**A2.D5 — Acceptance.** *Host, two clauses of different kind.* **(i) A
CTest-registered test** in the release's own `tests/host/` drives the
sink's row-mapping function over both LACE states, both parities, the
transitions, the flip gating of (b) and the short-grant guard — it needs
no ROM and no disk and runs on every `ctest`. **(ii) An instrument run**,
which needs the Kickstart 1.3 ROM and the Capricorn One ADF, neither of
which is in the repository: its source lives in this release's own
`tests/host/` beside clause (i) (CLAUDE.md's rule), it takes both as
`argv`, on the precedent of
`releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c` (ROM `argv[1]`,
ADF `argv[3]`), is run by the session at Gate 4 and its output committed to
the release's `docs/` as evidence — it is not part of `ctest`. In clause (ii) the frame dumper of
A2.1, run through that mapping, shows the woven
picture **unchanged from field to field** where today it alternates, **and
its vertical weave energy, computed on the MAPPED 512-row buffer over the
window's columns (periods 258–897) and the adjacent-row pairs (0,1) …
(509,510) — window lines 44–298 with their successors, as the instrument
computes it — and converted back to 12-bit units (the sink
expands each 4-bit channel by ×17, so the raw figure is 17 × the 12-bit
one), equal to the F-IP1 weave's — **76,644 in 12-bit units (1,302,948 raw) over
the whole window** on the demo's frames 2236–2247 (76,608 / 1,302,336 over
the changed region vpos 107–229 alone) — and not the inverse's (116,952 /
1,988,184 over the window; 116,790 over the region)** — the numeric criterion, computed downstream of the mapping so
that it fails if `fb_on_line`'s parity is inverted, because a parity
inversion does not swap the halves top-for-bottom, it combs the picture by
one row, and the eye may not see it; a per-step hash of
the machine is **identical** before and after. *Board — Francesco's, one
boot of the Kickstart image with the demo:* the opening pictures stand
still; the rest of the demo unchanged; the status line's existing fields
unchanged (the Kickstart image prints no flip read-backs — `flip_resp` /
`flip_yoff` are printed only by the R-PO stage, `main.c:3341–3344`, compiled
out of this image — and this amendment adds no field to the line), and
**the demo's heaviest-phase `ratio`, 98 at R0484, is read again in the same
boot**, and **the R-PO stage's capacity and busy+output (D4's bars, ≥ 115
and ≥ 1.15×) are read in one extra boot of the stage image in the same
sitting**: the per-line `lace` test A2.D1 adds to `fb_on_line` runs on every
progressive line of both images (the stage draws through `&g_fb_sink`,
`main.c:3261/3269/3289`), so both readings measure it — expectation,
unchanged within ±1; a drop is attributed before the freeze, not explained
away.
**Failure branch:** a picture that still moves is reported as such; a host
weave energy on the inverse's side means `fb_on_line`'s parity is wired
against A2.D1 — a Gate 3 defect, not a fact about F-IP1, which this criterion
cannot test (A2.2).

### A2.4 — Consequences and register

- **D6.3 (Residual — interlace) and ADR-0052 D6 C4 close at R0488's
  freeze**, after Francesco's boot — not here; this amendment is PROPOSED.
- New conventions, owner Platform Output: **C-IP1** — the presentation
  weaves fields into a 512-row buffer at ×1; it does not simulate the
  monitor's half-line offset or interline flicker; under option (b) it
  presents laced content at 25 Hz (trigger: a fidelity objective that names
  the half-line offset, the flicker, or a 50 Hz laced presentation —
  Historical Validation's presentation criteria, when written, are the
  expected source); **C-IP2** — the one-line exposure of the
  boundary `lace` read (A2.D2; trigger: a program observed writing LACE in
  that window); and, **under option (a) only, R-IP2** — laced content is
  presented with the stale-row / tear class G4T-F1 re-opened by design
  (owner: Platform Output; trigger: a streak or tear observed on a LACED
  display, or a fidelity objective that names tear-freeness for laced
  content — the two A1.6 triggers keep the LACE-clear display); under (b)
  R-IP2 does not exist. All triggers are carried in R-VID1.
- **F-IP1** (owner: Platform Output): leg 1 sourced, leg 2 derived from
  node02CD with node018A's premise; the host figure (ratio 1.52) is a
  self-consistency check of model and demo, not a corroboration of the
  hardware's polarity; **trigger: a hardware capture of an interlaced
  picture's first line against LOF, or a program that alternates fields
  without reading VPOSR and shows a combed picture under A2.D1** — the
  acceptance's energy criterion cannot fire it.
- Programs that toggle LACE per frame or write BPLCON0's LACE bit mid-field
  see the parity of the field boundary they started in — a one-field
  latency of the PRESENTATION, which follows the timing's C-IL1 (`lace` is
  consulted at the wrap and nowhere else). Nothing is claimed of the
  monitor: no node in the Gate 0 sweep says when a mid-field LACE change
  reaches the tube (node0069 says only that one field is offset by half a
  line), and this amendment does not guess it (§6.4).
- **R-IP1** (owner: Platform Output): the wide-step parity exposure, A2.D2.
- R-VID1 carries C-IP1, C-IP2, F-IP1, R-IP1, R-IP2 (under (a) only) and
  this amendment's sources.
