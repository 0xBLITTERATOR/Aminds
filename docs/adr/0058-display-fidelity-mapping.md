# ADR-0058 — The display fidelity mapping: what is presented, and in what shape

- **Status:** **RATIFIED by Francesco 2026-09-12 ("ratifico"), and
  target-validated on the Raspberry Pi 4 the same day.** How it was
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
  from the whole field (`main.c:1072`, `band = vpos * 8 / 313`), so after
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

> **PROPOSED 2026-09-22, revision 2 after one blind Gate 2 attempt (FAIL:
> 2 B / 8 C / 5 M, all verified and applied). Awaiting Francesco's
> ratification (§6.3), with ONE choice that is his (A2.D3).** Drafted the day
> he reported, from the board and beside Amiberry, that Capricorn One's
> opening pictures *"ballano"* on Aminds and stand still there
> (`PLATFORM_INPUT_MILESTONE_STATE.md`, row **R-VID1**). Gate 0 record:
> `releases/R0488_Interlace_Presentation/docs/gate0_research.md`. Blind
> Gate 2: `…/docs/gate2_blind_review.md`. No code is written until ratified.
>
> **Amends** (from a repository sweep): this ADR's **D3** (the row mapping
> under LACE), **D5**'s "progressive" reading and **D6.3**; **ADR-0044 D1**
> (its named accepted rework, the `on_frame` field-parity extension, is
> declined here — A2.D2) and **D5** (*"progressive for now … one field per
> draw"*); **ADR-0052 D6 C4** (re-homed by D6.3; closes with it at R0488's
> freeze) and — **only under option (a) of A2.D3** — **ADR-0052 A1.1**'s
> invariant *"nothing writes the half on screen"*. In place, to be
> annotated at Gate 3: `include/aminds/am_display_sink.h:56–63` and
> `src/hal/rpi4/am_fb_rpi4.c:556–559` (*"Progressive for now"*).

### A2.1 — Why: the trigger, and what was measured

**D6.3 said** *"the presentation is progressive and takes one field …
Trigger: interlaced software in scope. (A 512-row buffer takes an
interlaced 512-line picture at exactly ×1.)"* **The trigger has fired — and
D6.3's own wording was wrong about what the sink does:** it does not take
*one* field, it takes *every* field into the same rows, which is why the
picture moves. The residual's diagnosis is corrected here; its landing was
right.

**MEASURED, host** (`releases/R0488_Interlace_Presentation/tools/run_frames.c`
— a frame dumper over the host machine with the display sink attached,
hashing every published line of every field; the capture is committed at
`…/docs/host_capture_frames_2236_2247.txt`): Capricorn One at frames
2236–2247 runs with `bplcon0=$C004` — HIRES, BPU = 4, **LACE set**,
`timing.lace = 1` — and **every field is identical to the field two before
it and differs from the field one before it in 122 lines (vpos 107–229)**.
That is an interlaced picture, the two fields carrying the two halves,
exactly as ADR-0040's timing lets the model produce it.

**What the sink does with it [C]** (`src/hal/rpi4/am_fb_rpi4.c:553–648`,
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

### A2.2 — Ground truth: which field is which (the Gate 0 corpus sweep)

The whole ADCD 2.1 rendering was swept for *long frame / LOF / odd field /
even field / half line / interlace*; every hit is dispositioned in the Gate 0
record. The ones that carry the question:

- **node0074** (*Interlaced Mode*): *"Line 1 START, Line 2 START+40, Line 3
  START+80 …"*; *"For odd fields, the bitplane pointers begin at START. For
  even fields, the bitplane pointers begin at START+40."* — **the odd field
  carries the picture's lines 1, 3, 5, …; the even field lines 2, 4, 6, …**
  (lores, modulo 40).
- **node005C** (*Using the Copper In Interlaced Mode*), Figure 2-1: the odd
  field drawn as lines 1, 3, 5 **with line 1 at the top** — the picture order,
  as a figure.
- **node0069** (*Selecting Horizontal and Vertical Resolution*), Figure 3-5:
  *"In interlaced mode, the scanning circuitry vertically offsets the start
  of every other field by half a scan line"*, Odd Field → Line 1, Even Field
  → Line 2. **It does not say which field is offset** — that is the exact
  boundary of what the corpus states.
- **node02CD** (the manual's interlace example, hires, `BPL1MOD = 80`):
  *"If LOF = 0, this is a short frame and the bitplane pointers are set to
  point to $20050. If LOF = 1, then this is a long frame and the bitplane
  pointers are set to point to $20000. This keeps the long and short frames
  in the right relationship to each other."* — **the long frame shows the
  first line (START), the short frame the second (START + one 80-byte hires
  line)**. The read of VPOSR is made *"when the vertical blanking interval
  comes"*, i.e. inside the blank that precedes the field being set up.
- **node018A** (VPOSR): *"Bit 15 Long frame/short frame. 0=short frame"*;
  **node015F** (the beam counter): *"Bit 15 LOF (Long-frame bit). Used to
  initialize interlaced displays"*; **node0045** (the register summary's
  VPOSR/VPOSW row): *"LOF=Long frame (auto toggle control bit in BPLCON0)"* —
  LOF is VPOSR's bit, its auto-toggle is controlled by BPLCON0's LACE
  (node0045's BPLCON0 row is node0022); **node004D**: the long/short field
  alternation itself, already the source of `am_timing.c`'s field model
  (ADR-0040).
- The model's field flop `timing.lof` is *1 while the current field is the
  LONG one* (`am_timing.h:176–186`, ADR-0040), toggling **at the field wrap**
  — before the field it labels (`am_timing.c:184–196`) — while LACE stands,
  and forced to 0 when LACE is clear (C-IL2/C-IL3).

**F-IP1, decomposed honestly.** Two legs:

1. *The odd field is the picture's upper line of each pair* — **SOURCED**
   (node0074's table, node005C's figure, node0069's figure).
2. *The long frame (LOF = 1) is that field* — **INFERRED from node02CD
   alone**, through the premise that its VPOSR read in the vertical blank
   describes the field **about to be displayed** (the model's flop toggles
   at the wrap, before the field it labels, so the model satisfies that
   premise; if the hardware's LOF described the field just ended, leg 2
   would invert).

**Leg 2 corroborated on the host, MEASURED** (the same dumper; `docs/
host_capture_frames_2236_2247.txt`): weaving each field with its
predecessor both ways over the interlaced region (vpos 107–229) and
summing the vertical channel differences between adjacent rows gives
**76,608 with the long field on top (F-IP1) against 116,790 with the short
field on top — ratio 1.52, identical on every field pair of the run**. The
smoother weave is F-IP1's. *Caveat, stated:* this shows that **the demo
follows the AHRM convention**; it does not show that the hardware must. The
first revision of this instrument read `lof` at `on_frame`, which fires
*after* the wrap has toggled the flop, and reported the inverse; the
parity is now latched at the field's first window line — the same mistake
A2.D2 guards against in the HAL.

### A2.3 — The decisions

**A2.D1 — Under LACE, a field's line goes to ONE row: `2·(vpos − 44) +
parity`, parity 0 for the long field (`lof = 1`) and 1 for the short field
(`lof = 0`); nothing is doubled.** The 512-row buffer holds a 512-line
picture at ×1 (D3's geometry unchanged: width 640, the window, square
pixels), the two fields interleaved as the monitor interleaved them. Under
LACE = 0 the line is doubled exactly as D3 says today. The short-grant guard
becomes `top + parity < fb->height` under LACE (today `top + 1 <
fb->height`, which stays for the doubled case). **D3 is amended by this
clause and by A2.D3; D5's "progressive" sentence is amended to "progressive
under LACE = 0, woven under LACE = 1".**

**A2.D2 — The field's parity reaches the sink once per field, from the
timing's flop, read AFTER the wrap.** The HAL reads `timing.lace` and
`timing.lof` at the field boundary it already owns — `gov_present_and_track`
runs in `on_field`, which fires after the step that crossed vpos 0, when the
flop already carries the NEW field's value (`am_timing.c:184–196`;
`guest.c:850–854`) — and hands them to the sink
(`am_fb_rpi4_set_field(fb, lace, lof)`) before that field's window lines
arrive. **Why the latch is safe:** the window is lines 44–299; the wrap and
the boundary read fall within a line or two of vpos 0; lines 0–1 may be
published before the latch and are outside the window; every window line is
published inside its own field. The **44-line margin between the wrap and
the first window line** is the guarantee, not the last line's position.
*Declined, explicitly:* ADR-0044 D1's named accepted rework — `on_frame`
gaining field parity and length — is not taken: the HAL already reads the
timing directly at this boundary (the governor's `timing.cck`), and a
machine-side signature change for a value the HAL has is not the smallest
change (§6.5). `am_display_line_t` is not changed either.

**A2.D3 — The double buffer under LACE: ONE decision for Francesco, two
options, both exact.** ADR-0052 D2's zero-copy flip presents one half per
field and draws into the other. Under LACE a per-field flip would put every
long field in one half and every short field in the other, and each half
would show its other parity's rows stale. Two ways out:

- **(a) Write each line to BOTH halves at its parity row, flip per field as
  today.** Both halves stay woven; the flip continues at 50 Hz; each field
  appears as soon as it is drawn. **Cost:** the same number of stores per
  line as today (two rows → two halves; D4's figure does not move). **What
  it gives up:** ADR-0052 A1.1's ratified invariant — *"during a paced run
  NOTHING WRITES THE HALF ON SCREEN"* — because the second store lands in
  the half being scanned out; the rows a field touches can tear against the
  scan, and the dirty lines written there are cleaned only at the next flip
  that targets that half. Under LACE the two halves are byte-identical after
  each field, so the flip presents a buffer indistinguishable from the one
  on screen — the double buffer buys nothing there. Option (a) therefore
  **amends ADR-0052 A1.1** with a LACE exception, and R0456's coherency
  guarantee holds only under LACE = 0.
- **(b) Draw only into the back half; flip once per FIELD PAIR (after the
  short field).** Each half receives a long field then a short field at
  their parity rows, then is presented as one complete weave; the other
  half takes the next pair. **A1.1 intact, no copy, no front-buffer write,
  R0456's coherency untouched.** **What it gives up:** the presentation
  cadence of laced content is 25 Hz — the long field waits one field (up to
  20 ms) for its partner; a monitor drew it at once. The progressive case is
  unchanged (flip per field).

**Recommendation, recorded: (b).** It keeps a ratified invariant and the
coherency a release was written to obtain, at the price of one field's
latency on interlaced content; (a) keeps the latency and re-opens the
tearing class R0456 closed. Under §7.3 both are Historical Fidelity
trades of the presentation — neither touches the machine — and the ranked
tie-breaker, Architectural Correctness, favours the option that changes no
ratified rule. **Francesco decides; the amendment is written so that either
choice needs no further text beyond deleting the other.**

**A2.D4 — Transitions.** LACE 0 → 1: the two halves hold two consecutive
progressive fields, doubled; the first laced field (a long one, C-IL2)
overwrites its parity rows and the other parity's rows keep the previous
progressive lines for one field (under (b), until the pair completes) —
what a monitor shows for the same field. LACE 1 → 0: the flop is forced to
0 at the wrap (C-IL3) and the first progressive field doubles its lines,
overwriting both parities at once — no residue. Reset: `lace` and `lof` are
0 after reset (ADR-0040); the sink is told so at the next boundary. NTSC:
outside D3's presentation, unchanged here.

**A2.D5 — Acceptance.** *Host:* a host test in the release's own
`tests/host/` drives the sink's row-mapping function over both LACE states,
both parities, the transitions and the short-grant guard; the frame dumper
of A2.1, run through that mapping, shows the woven picture **unchanged from
field to field** where today it alternates; a per-step hash of the machine
is **identical** before and after (the machine does not change). *Board —
Francesco's, one boot:* the opening pictures stand still; the rest of the
demo unchanged; R0456's presentation counters unmoved. **Failure branch:** a
picture that still moves, or whose two halves are swapped top-for-bottom
(leg 2 of F-IP1 wrong), is reported as such; the swapped case is corrected
by inverting A2.D1's parity and recorded as F-IP1 falsified.

### A2.4 — Consequences and register

- **D6.3 (Residual — interlace) and ADR-0052 D6 C4 close at R0488's
  freeze**, after Francesco's boot — not here; this amendment is PROPOSED.
- New convention **C-IP1** (owner: Platform Output): the presentation weaves
  fields into a 512-row buffer at ×1; it does not simulate the monitor's
  half-line offset or interline flicker; under option (b) it presents laced
  content at 25 Hz.
- **F-IP1** (owner: Platform Output): leg 1 sourced, leg 2 inferred from
  node02CD and corroborated on the host (ratio 1.52); trigger: the
  acceptance's swapped case, or a hardware capture of an interlaced
  picture's first line against LOF.
- Programs that toggle LACE per frame or write BPLCON0's LACE bit mid-field
  see the parity of the field boundary they started in — a one-field
  latency the monitor also has.
- The register row R-VID1 is updated to carry C-IP1, F-IP1 and this
  amendment's sources.
