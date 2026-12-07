# ADR-0058 — The display fidelity mapping: what is presented, and in what shape

- **Status:** **RATIFIED by Francesco 2026-09-12 ("ratifico"), and
  target-validated on the Raspberry Pi 4 the same day. Amendment A2
  (interlace presentation, R0488) RATIFIED 2026-09-23 ("ratifico R0488"),
  option (b) of A2.D3 as recommended, and target-validated on the
  Raspberry Pi 4 the same day (the pictures stand still; D4's bars met).
  Amendment A3 (R0550, the presented area) RATIFIED 2026-11-02 ("R0550 A3:
  sì; D1 a; D2 a; D3 a; D4 a»", the closing guillemet his, as received) —
  D1 and D3 re-decided horizontally: the presented rectangle is the standard
  window plus node006F's eight lores pixels each side, 672 × 512, the six
  columns beyond the machine's line black; see the end of this document.** How it was
  reviewed, what three blind Gate 2 passes changed, and what the board
  said, are in
  `releases/R0461_Display_Fidelity_Mapping/docs/adr_history.md`.
  **Amendment A4 (R0554) RATIFIED by Francesco 2026-11-08 ("0554 A4: ratifico; R3 a.")** — the board scans out at CEA 31, 1080p 50 Hz (D1-A4), and the firmware's scaler is asked for nearest-neighbour with `scaling_kernel=8`, an option Raspberry Pi does not document (D2-A4, R-SCALEK-UNSRC); D6.6 and A3.D8 carry inline notes; the amendment is at the end of this document.
  **Amendment A5 (R0579) RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)")**, with his answers D1' "a: zona del manuale, centrata (Recommended)", D2 "a: restano 256 (Recommended)" and P "a: non adesso (Recommended)" - the presented rectangle is W-a, periods 186..969 (784 x 512, lores 93..485): the AHRM's unblanked band (node004C, read in its own frame) centred on the standard window; the columns past period 907 are the NEXT machine row's periods 0..29, those at or past period 938 black (the manual's blanking); the grant ladder is 784 -> 672 -> 640 -> 640 x 1,024; 256 lines unchanged. Placed 2026-12-04 at R0579's Gate 3, IMPLEMENTED on the host, NOT frozen; the amendment is at the end of this document.
  **Amendment A6 (R0581) RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)")** - the presented lines are every line the machine sends, lines 29..312 (284: node0085's first displayable line to the model's long field's last), centred in a 784 x 572 frame with two black lines at the bottom (his 0 a, 1 a); the field's last line has no tail (black), and line 311's tail and line 312's head are written black at vpos 311 in every field; the grant ladder gains a height rung (784 x 572 -> 784 x 512 -> 672 -> 640 -> 640 x 1,024, at most five requests; four buffers fall back to 256 lines, his 3 a); config.txt gains max_framebuffer_height=1500; the menu's top is 150 on the tall frame; the per-field clean skips the black rows (amending ADR-0052 A1.x and ADR-0084 D4.7). Placed 2026-12-06 at R0581's Gate 3, IMPLEMENTED on the host, NOT frozen; the amendment is at the end of this document.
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
  - **A3 (R0550), RATIFIED 2026-11-02:** D1, D3, D4, D6.1 (by reference,
    A3.D12), D6.2, D6.5, D6.6, D6.8, D7, Alternative (D), Consequences and
    Future implications; and, by A3.7, annotations in ADR-0044 D5, ADR-0052
    D2/A1.1/A1.2/A1.6, ADR-0072 A1.D3, ADR-0081 D8.3 (noted, unchanged),
    ADR-0082 D3 and ADR-0084 (A-3, D3.8's table, D8.5, the Consequences
    sentence at `0084-flip-core.md:344`, D16).
  - **A5 (R0579), RATIFIED 2026-12-04 ("a: ratifico (Recommended)"):** D1 (his D1'), D3 (the rule), D4, D6.1 (by reference), D6.2, D6.5, D6.6, D6.8, D7, Alternative (D), Consequences and Future implications; A3.D3, A3.D4, A3.D5, A3.D6, A3.D7; and, by A5.7, annotations in ADR-0044 D5, ADR-0052 D2/A1.1/A1.2/A1.6, ADR-0072 A1.D3, ADR-0081 D8.3 (noted, unchanged), ADR-0084 (A-3, D3.8's table, D4.1, D6.4) and ADR-0086 (A5, A1's five ranges).
  - **A6 (R0581), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"):** D1, D3 (the rule), D4, D5 (A5.D5, A3.D5), D6.2, D6.6, D7, Consequences; A5.D1, A5.D2, A5.D5, A5.D8, A5.D9; A3.D6, A3.D11; AMENDS ADR-0052 A1.x and ADR-0084 D4.7 (the per-field clean's range); and, by A6.7, annotations in ADR-0040 A1, ADR-0044 D5, ADR-0072 A1.D3, ADR-0081 D8.3 (noted, unchanged), ADR-0084 (A-3, D3.8's table, D4.1, D6.4) and ADR-0086 (A5's pin, D4.1, D4.4).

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
*[Amendment A3 (R0550), RATIFIED 2026-11-02: replaced horizontally (A3.D1): the rectangle is the standard window
widened by eight lores pixels = 16 periods on each side, **periods 242..913
and lines 44..299**; columns 908..913 have no machine data and are black
(A3.D3, C-PC1). The text below is kept as history.]* *[Amendment A5 (R0579), RATIFIED 2026-12-04: replaced by A5.D1: the presented rectangle is periods 186..969 (lores 93..485, 784 columns) and lines 44..299; A3's text and the text below are kept as history.]* *[Amendment A6 (R0581), RATIFIED 2026-12-06: replaced by A6.D1: the presented rectangle is periods 186..969 (784 columns) and lines 29..312 (284 lines), in a frame of 572 rows: line v is rows 2 (v - 29) and +1 (LACE clear) or the one row 2 (v - 29) + parity (woven); rows 568..571 (the lines 313 and 314 a field does not have) are black, keeping the standard window centred; the older texts kept as history.]*

- **Blanking is not presented.** A real Amiga showed the border, never the
  blanking.
- **The rectangle is FIXED in beam coordinates.** It is not the program's
  current `DIWSTRT`/`DIWSTOP`: the model recomputes that window every
  colour clock, and a presentation that resized itself would be its own
  defect.
- **No border is added.** *[Amendment A3 (R0550), RATIFIED 2026-11-02: replaced (A3.D1): a border is presented horizontally, the eight lores pixels of node006F; vertically none (A3.D6, his Q2 (a)).]* The tube did show one, and the only size a
  primary source gives is the AHRM's schematic *"eight low resolution
  pixels"* — written of an NTSC figure, inconsistent with the AHRM's own
  tables (which imply 24 a side horizontally), and its right edge would
  cross the beam's line wrap. **Presenting a border is registered as an
  alternative with a trigger (D6.2), not adopted on a schematic sentence.**
- Inside the window the border colour is presented as the machine emits
  it: `COLOR00` is machine state, not a platform choice. *[Amendment A3 (R0550), RATIFIED 2026-11-02: now "inside the rectangle" (A3.D1).]*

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

*[Amendment A3 (R0550), RATIFIED 2026-11-02: heading and rule amended (A3.D3): the framebuffer is **672 × 512**, column = period − 242, and the six columns beyond the machine's line are black; the text below is kept as history, with the figures annotated in place.]* *[Amendment A5 (R0579), RATIFIED 2026-12-04: replaced by A5.D2: a presented row is composed from two machine rows - column c is the period u = first + c, of row v if u < 908, of row v+1 (its period u - 908) if 908 <= u < 938, never written (black) if u >= 938; the framebuffer is 784 x 512 on the WIDE rung; the old text kept as history.]* *[Amendment A6 (R0581), RATIFIED 2026-12-06: added by A6.D2: a row w in 30..312 writes line w-1's tail and, in 29..312, line w's head; a row with vpos < 29 or past the frame's last line writes nothing; the field's last line has no tail (its columns 722..783 black); at the arrival of vpos 311, in every field, line 311's tail and line 312's head are written black and row 312 overwrites them; the framebuffer is 784 x 572 on the tall frame; the old text kept as history.]*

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
  - **if a line publishes fewer than 898 periods** *[Amendment A3 (R0550), RATIFIED 2026-11-02: fewer than 914 periods, true of every PAL line (908), by 6 columns, by design (A3.D3).]* the missing columns are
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
  line *[Amendment A3 (R0550), RATIFIED 2026-11-02: 242 (A3.D3)]* and 56 of the 312 lines in every field. This is the property the other
  candidate geometries could not have: 640 × 480 needed an irregular
  15/8 vertical, 1024 × 768 an irregular 8/5 horizontal, and 341 × 256
  discarded 47 % of the periods.

  > **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **And, while the disk menu is shown, the panel's rectangle**, whose pixels are the panel's (ADR-0086 D4, Amends row 17): an opaque 640 x 256 rectangle, rows 128..383, centred in the granted width.

- **The virtual height doubles for the flip**, as ADR-0052 D2 requires:
  640 × 1024 × 4 bytes = 2,621,440 (today 2,283,648). *[Amendment A3 (R0550), RATIFIED 2026-11-02: 672 × 1024 × 4 = 2,752,512 bytes (A3.D3); the flip core's five buffers are A3.D4.]*

### D4 — The cost, computed and read where it is read today

Per field, against today's path (which draws all 313 lines × 908 periods):

*[Amendment A3 (R0550), RATIFIED 2026-11-02: table recomputed at 672 × 512 in A3.D4 (stores 344,064, 1.050×; clean 1,376,256 B; allocation 2,752,512 B; five flip-core buffers 6,881,280 B; the presentation log's copy row added); the replicas rule restated there, proved by a byte-equality test of the three sinks.]* *[Amendment A5 (R0579), RATIFIED 2026-12-04: replaced by A5.D4: the cost from the board's measured rates (W-a adds 247,702-280,309 cycles a field on core 0), what a rule-L failure does (it returns to him; one base reading before any remedy after an unattributed failure), the copy range (0, 908) over 257 lines.]* *[Amendment A6 (R0581), RATIFIED 2026-12-06: replaced by A6.D4: on the tall frame the added cost is 223,253-245,034 cycles a field (149-163 us) after the clean skips the four black rows and with the 1,504 black stores of every field; rule L read against the base's own windows (R0580's F image); what follows a failure is his answer to Q-1 ((b): a lightening round at identical pixels inside R0581, a second sitting reads it); the per-field clean covers rows 0..567 on the tall frame (amending ADR-0052 A1.x and ADR-0084 D4.7).]*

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
- **The R-PO stage must implement D1 and D3.** *[Amendment A3 (R0550), RATIFIED 2026-11-02: as amended: the same rectangle by the same helpers (A3.D4).]* Its two sinks are replicas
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

1. **The presented rectangle** (D1) *[Amendment A3 (R0550), RATIFIED 2026-11-02: read D1 as amended (A3.D12).]*, **the square-pixel convention** (D2)
   and **the no-filter rule** (D3/D5).
2. **Residual — no border, and overscan is clipped.** *[Amendment A3 (R0550), RATIFIED 2026-11-02: horizontal: closed at R0550's freeze for every window the acceptance set opens that lies within lores 121..457, provided the sitting reads it; still clipped: windows to the left of lores 121 or to the right of the machine's line end; vertical: unchanged and open (his Q2 (a)); A3.D6 has the text and the triggers.]* *[Amendment A5 (R0579), RATIFIED 2026-12-04: replaced by A5.D6: horizontal: closed at R0579's freeze for every window the acceptance set opens that lies within the WIDE rectangle, provided the sitting reads it; the trigger stays; vertical: R-PA-VERT (A5.6).]* *[Amendment A6 (R0581), RATIFIED 2026-12-06: replaced by A6.D6: vertical: closed at R0581's freeze for every window the acceptance set opens within lines 29..312, provided the sitting reads it; lines above 29 are vertical blanking (node0085) and 313..314 do not exist; trigger "a window above line 29 or below line 312, or Francesco seeing content cut off" (R-PA-VERT, A6.6).]* Owner: Platform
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
   border or overscan decision knows what it lacks. *[Amendment A3 (R0550), RATIFIED 2026-11-02: the sentence "Nothing in D1–D3 depends on any of it ... what it lacks." is replaced by A3.D7's: the area's width and centring are node006F's statement for a normal display; that this strip is what a PAL A500 face or any monitor showed is not sourced and is Francesco's decision (Q0 (a)); the sentences on 368 and 362 stay.]* *[Amendment A5 (R0579), RATIFIED 2026-12-04: corrected by A5.D7: the sentence "the horizontal position of blanking in beam coordinates is in no primary source" is struck - AHRM node004C places horizontal blanking in colour clocks $0F..$35 of the line, after the counter's wrap, and the standard screen at $48, so the unblanked picture line is lores 93..469 relative to the picture (periods 186..937), to about one colour clock; what stays unsourced is whether a PAL A500 face or a given monitor showed that strip (R-PA-TUBE). The old text kept as history.]*
6. **The firmware's own scale is the pipeline's last stage** (§21.3), and
   it is not modelled. Under a continuous aspect-preserving fit, 640 × 512
   becomes 1350 × 1080 on a 1920 × 1080 display; under integer scaling it
   becomes ×2 = 1280 × 1024. *[Amendment A4 (R0554), RATIFIED 2026-11-08: history twice over: the board now scans out at 1080p 50 Hz (`hdmi_mode=31`, D1-A4) with nearest-neighbour requested (`scaling_kernel=8`, unsourced, D2-A4); height-limited, 2.109375, so 672 × 512 becomes about 1418 × 1080, with rows and columns uneven by one panel pixel (25 of 32 lines 4 rows tall, 7 of them 5; 57 of 64 columns 2 wide, 7 of them 3) (D3-A4). The trigger "a picture visibly softened" fired (his "immagine morbida").]* *[R0579 (A5), RATIFIED 2026-12-04: 784 x 512 becomes about 1,654 x 1,080; the scaler, the kernel and the unevenness are A4.D3's.]* *[R0581 (A6), RATIFIED 2026-12-06: 784 x 572 becomes about 1,480 x 1,080; the scaler, the kernel and the unevenness are A4.D3's.]* *[Amendment A3 (R0550), RATIFIED 2026-11-02: restated for the board's mode, 1280 × 720 at 50 Hz (`config.txt`: `hdmi_group=1`, `hdmi_mode=19`): height-limited, 720 / 512 = 1.40625, so 672 × 512 becomes 945 × 720 (was 640 × 512 becoming 900 × 720); the 1080p statement is history (A3.D8).]* **Both are acceptable**, which is why this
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
8. *[Amendment A3 (R0550), RATIFIED 2026-11-02: amended (A3.D10): the standard window's four constants keep their single definition (the model's); the rectangle's constants (`AM_FB_RPI4_PRES_*`) have one definition each in `src/hal/rpi4/am_fb_rpi4.h`, with the node006F citation attached, and every consumer uses the same helpers.]* **The window's coordinates now exist in two layers.** The model derives
   them from `DIWSTRT`/`DIWSTOP`; the platform holds them as constants.
   Gate 3 gives them **one spelling** — named constants in a shared header
   with the AHRM citation attached — and a repository check that they
   appear once, in the style of `tests/check_bus_discipline.sh`.

### D7 — What Gate 3 must verify on the board, and what fails silently without it

- **The granted geometry**, read back from the mailbox: 640 × 512 with
  virtual 640 × 1024. *[Amendment A3 (R0550), RATIFIED 2026-11-02: 672 × 512 and the virtual height in the flip-core images (N = 5 expected), 672 × 1024 in the double-buffered images; the boot line `[R0550] presented area:` says which rectangle is presented (A3.D11, A3.D5).]* If the firmware refuses the doubled height,
  `double_buffered` stays 0, the flip becomes a no-op and **tearing
  returns with no message**. The stage prints the grant; the acceptance
  reads it.
- **The window's placement** *[Amendment A3 (R0550), RATIFIED 2026-11-02: the rectangle's placement: columns 0..665 are periods 242..907, columns 666..671 black, nothing at period 241 or 914 (A3.D11).]* *[R0579 (A5), RATIFIED 2026-12-04: columns are periods 186..907 of the row, then periods 0..29 of the NEXT row, then black past period 937.]* *[R0581 (A6), RATIFIED 2026-12-06: rows are 2 (vpos - 29) (+1, or the parity) on the tall frame; rows 568..571 and the last line's columns 722..783 are black.]*: that the presented rectangle is the window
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
- **(D) Present the AHRM's unblanked raster, 368 × 283 lores.** Rejected: *[R0579 (A5), RATIFIED 2026-12-04: the third reason is answered, A5.D2; the first reason's position is now sourced (node004C, in its own frame).]*
  it is the area the beam sweeps, which the AHRM says is *larger than the
  face of the screen can display*; its horizontal position is unsourced;
  and its right edge crosses the line wrap. It would replace one
  unsourced premise with three. *[Amendment A3 (R0550), RATIFIED 2026-11-02: of these three reasons the second and third still hold and the first is replaced by node006F's own number (A3.5).]*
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
- Programs outside the standard window are clipped until D6.2 fires. *[Amendment A3 (R0550), RATIFIED 2026-11-02: the horizontal clip is narrowed to windows outside lores 121..457 (A3.D6).]*

## Future implications

- A non-Pi ARM64 HAL inherits the decision but not the geometry: the
  convention is 1 : 1 and the window; the buffer size is that board's
  choice.
- The interlace residual has a clean landing here: 512 rows take a 512-line
  interlaced picture at ×1, with no change of shape.
- If the border residual ever fires, the rectangle grows and the aspect
  does not: the border is presented at the same 1 : 1. *[Amendment A3 (R0550), RATIFIED 2026-11-02: it did: horizontally, at R0550.]*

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

> **[Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **A second per-line test: the panel row** (ADR-0086 D4.1, Amends row 18). It selects a panel variant of each of the two store bodies, in a separate `noinline` function; still never a per-pixel predicate. With the menu closed it is one compare and branch a drawn line, and the two existing store loops' generated code must be unchanged (ADR-0086 T-ID).

> **[Withdrawn by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18 ("a: ratifico (Recommended)" to A1-1 and "a: sì, anche aperto (Recommended)" to A1-2, as received).]** **The note above is withdrawn** (Amendment A1.10, row 18). The sentence of A2 it amended stands **unamended**: `fb_on_line` gains no test. The panel is selected once per presentation unit by the display sink's own function (ADR-0086 A1.1, A1.3), not by a per-line test.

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


## Amendment A3 (R0550) — The presented area horizontally is the standard window and eight lores pixels each side: the number and the centring are AHRM node006F's, their application to the PAL A500's visible face is Francesco's decision

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), Gate 1 default and Gate 0's decision for every Gate of R0550 (`gate0_research.md` 9). `.claude/settings.json` carries no model pin. No fallback observed. **Date** 2026-11-02. **Status: RATIFIED by Francesco 2026-11-02, verbatim: "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"** (D1 a, D2 a, D3 a, D4 a; the closing guillemet is his, as received). **Applied to this document at R0550 Gate 3 (2026-11-02).** **Revised 2026-11-02 after Gate 2 blind review 1** (`gate2_blind_review_1.md`, PASS WITH CONDITIONS C1-C9): C1 (A3 title, A3.0, A3.1, A3.3, A3.D7, A3.8), C6 (A3.5, A3.7, A3.9), C8 (A3.D4, A3.D5, new question D4) and the ladder's specification (C2-C4, in A3.D5 and the specification) are discharged in this text; the table is the Release Document's Gate 2 row.

**Decisions of Francesco this amendment applies, verbatim (2026-11-02): "R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c".** Q0 (a): the presented area is the standard window plus node006F's eight lores pixels each side, applied to the PAL face by his decision. Q2 (a): no vertical extension. Q4 (a): the image re-requests today's geometry by itself if the firmware grants fewer than five buffers. Q5 (a): this amendment, with annotations in ADR-0084 and in the ADRs 0058 already amends.

## A3.0 What this changes, in one paragraph

D1 presented the standard window and nothing around it, because the only border size a primary source gives was judged a schematic sentence. **That judgement is replaced, horizontally, by his decision (Q0 (a)).** What is sourced, and what is decided, in one place (detail in A3.3): **sourced (node006F, read in place):** a starting position of ($81,$2C) "centers a normal size display, leaving a border of eight low resolution pixels around the display window", and "the horizontal and vertical starting positions are the same both for NTSC and for PAL"; so the centring on the normal window and the eight-lores border of a normal display are the AHRM's statement, and by the same node its horizontal starting position is the same in PAL. **Not sourced, decided by him:** that the strip so described is what the PAL A500 face, or any given PAL monitor, actually showed (the node itself says "part of the display may not be visible"; Figure 3-9 is drawn for an NTSC 320 x 200 display; no admitted source measures a tube; residual R-PA-TUBE). The presented rectangle becomes **periods 242..913, lines 44..299: 672 × 512 framebuffer columns by rows** (the standard window, plus 8 lores pixels = 16 periods on each side, centred). **The machine emits periods 0..907 only, so the last 6 columns (periods 908..913) have no data** and are filled black by the rule D3 already has for columns a line does not publish (C-PC1). Vertically nothing changes (lines 44..299). Nothing in `src/machine`, `include/` or `reference/` changes; the model's `AM_CHIPSET_PAL_STD_WINDOW_*` stay the model's sourced standard window.

## A3.1 The sources, quoted (Manifest §6.4)

Read in place from `/home/francesco/ahrm_adcd21/txt` for this Gate; quoted, not paraphrased.

- **node006F** (*3 / Forming Basic Playfield / Defining the Size of the Display Window*): *"Although the coordinates begin at (0,0) in the upper left-hand corner of the screen, the first horizontal position normally used is $81 and the first vertical position is $2C. The horizontal and vertical starting positions are the same both for NTSC and for PAL."* and *"To overcome the distortion that can occur at the extreme edges of the screen, the scanning beam sweeps over a larger area than the front face of the screen can display. A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low resolution pixels around the display window. Figure 3-9 shows the relationship between the normal display window, the visible screen area, and the area actually covered by the scanning beam."* And also: *"The hardware allows you to specify a starting position before ($81,$2C), but part of the display may not be visible."* Figure 3-9 is drawn with *320* and *200*. **How the figure was read (Gate 2, C1):** the ASCII figure shows three nested rectangles: the outer one with the "(0,0)" arrow at its corner (the area the beam sweeps), an inner one around the window, the "#" band between them, and the window drawn dashed inside the inner one with a gap to it; the label "visible screen boundaries" has two arrows ending near the right-hand edges and the figure does not say, unambiguously, which rectangle the label names. **The sentence decides:** the eight lores pixels are the border between the display window and the edge of what the face displays; on either reading of the figure the eight runs from the window outward, and the "#" band is the beam-only area beyond it. The figure is schematic and not to scale (a border of eight beside a window of 320 would be drawn 2.5 % per side; the drawn gap is much larger). Nothing is measured from the figure.
- **node0085** (*3 / Bitplanes and Windows of All Sizes / Maximum Display Window Size*): *"No data can be displayed in the vertical blanking area."*; Table 3-13, PAL: *"Vertical Blank Stop $1D (29)"*, *"Displayable lines of screen video ... PAL Normal 283"*; and *"However, horizontal blanking actually limits the displayable video to 368 low resolution pixels (23 words). These numbers are the same both for NTSC and for PAL."*
- **node0067** (outside the window): *"COLOR00 is always reserved for the background color. The background color shows in any area on the display where there is no other object present and is also displayed outside the defined display window, in the border area."*
- **The model**, for the unit conversion and the line end (read, `include/aminds/am_chipset.h`, `include/aminds/am_timing.h`): a period is a hires pixel, four to a colour clock; a lores pixel is two periods (`am_chipset.h:1400-1401`: "A lores pixel is two periods, so the window is 640 periods: 258..897"); a PAL line is 227 colour clocks (`AM_TIMING_LINE_CCK_SHORT 227u`) and "a PAL line publishes 908" (`am_chipset.h:1370-1377`), the bound being `AM_CHIPSET_DEN_LINE_PERIODS 912u` (`am_chipset.h:1379`). Gate 0 measured 908 `units` on every row of lines 29-311 in all three titles (`gate0_research.md` 2.3).

## A3.2 The arithmetic (checked here against the code's constants, not taken from the brief)

| quantity | value | from |
|---|---|---|
| standard window, periods | first 258, count 640, last 897 | `AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD/_PERIODS` (`am_chipset.h:1398-1399`) |
| standard window, lores | 129..448 (half-open 129..449) | 258 / 2, 898 / 2 |
| border | 8 lores = **16 periods** each side | node006F; lores = 2 periods |
| presented, periods | first 258 - 16 = **242**, count 640 + 32 = **672**, last **913** (half-open end 914) | arithmetic |
| presented, lores | 121..456.5 (half-open 121..457) | 242 / 2, 914 / 2 |
| centre | 242 + 336 = 578 = 258 + 320 | the rectangle is centred on the standard window by construction |
| machine data | periods 0..907 (`units` = 908) | 227 x 4 |
| presented periods with machine data | 242..907 = **666** columns | 908 - 242 |
| presented columns with none | 908..913 = **6** columns (3 lores pixels, lores 454..456) = 0.9 % of 672 | 914 - 908 |
| discarded per line | periods 0..241 = **242** of 908 (was 268) | 242 |
| lines | 44..299 (256), discarded 56 of 312 (unchanged) | Q2 (a) |
| framebuffer | **672 x 512** XRGB8888, 2,688 bytes per row (if the firmware's pitch is the row), **1,376,256 bytes per buffer** = 21,504 x 64 (a multiple of the cache line), = 21 x 64 KiB exactly | 672 x 512 x 4 |
| the copy range of the presentation log | first 242, count **670** (242 + 670 = 912 = `AM_CHIPSET_DEN_LINE_PERIODS`); the log refuses first + count > 912 (`am_bus.c:1613`) | the rectangle's end 914 exceeds the slot by 2 |
| lores positions of the *Capricorn One* orange scene (Gate 0 2.2, the finding) | panel 97, logo 105, text ("p") 123 | after: the "p" is whole (123 >= 121, **a clearance of 2 lores = 4 columns**), the logo is cut by 16 lores, the panel by 24 |
| *State of the Art* (HSTART 113, line end 454) | left: periods 242..257 shown (226..241 still cut, 16 of the 32 cut periods are recovered); right: periods 898..907 shown (10 of 10), 908..913 black | Gate 0 2.2, 2.3 |

## A3.3 What is sourced and what is decided

**Sourced (node006F, read in place; the model for the units):** eight lores pixels; centred; around "a normal size display" at ($81,$2C); "the same both for NTSC and for PAL" for the starting positions, so for the horizontal position the normal display and its eight-pixel border are the same in PAL and NTSC; lores = 2 periods; the line has 908 periods. **Decided, not sourced** (Manifest §7.2, said here so it is not magic):

1. **That the sentence describes what the PAL A500's face, or any PAL monitor, showed.** The node gives the border for a normal display at the (same, in PAL) starting position and also says "part of the display may not be visible" for earlier positions and that the beam sweeps "a larger area than the front face of the screen can display"; Figure 3-9 is drawn for a 320 x 200 window, an NTSC figure (ADR-0058 D1 recorded this as a reason). Taking the eight lores pixels as the strip a PAL monitor showed is **his decision** (Q0 (a)), not a statement of the AHRM about what a given PAL monitor displayed.
2. **That node006F and node0085 do not contradict.** D1 recorded "inconsistent with the AHRM's own tables (24 a side)": 368 - 320 = 48, 24 a side. The two are read here as describing different things: node0085's 368 is the most the chips can display between horizontal blanking (a limit on programmable windows), node006F's 8 is the margin on the face of a monitor for the normal window. 336 (320 + 16) is below 368, so the two do not conflict numerically. **[inferred]**: no source says the second is the tube and the first is not.
3. **The six columns beyond the machine's line (periods 908..913) are black, C-PC1** (A3.4 D3). D1's third reason ("its right edge would cross the beam's line wrap") is **true and stands**: the rectangle's right edge is 914, the line is 908. The amendment does not remove the wrap; it names it and fills it.
4. **The vertical border is not presented** (Q2 (a)). node006F's sentence says "around the display window" and covers both axes; he declined the vertical.
5. **Whether lores 121..457 was what a real monitor showed.** No admitted source measures a tube; the release shows what the AHRM says of a normal display, it does not claim the tube did (residual R-PA-TUBE).
6. **Counter-evidence and comparisons, with their weight (Gate 0 Family B).** Hypothesis-grade, none a source (`docs/research/r_capri_leftcol/findings.md:40-45`): a YouTube capture of the *Capricorn One* orange scene, `X9lltOGiVLw`, shows about lores **107.6..448.3** (Francesco: "non credo sia un amiga vero"; whether its source was a real Amiga is not established); **Amiberry** shows **97.0..448.3**, the whole window. Neither supports a symmetric eight: both have the standard window's right edge (448.3) and a left edge to the left of 121; the capture's left edge is also to the left of 121 (107.6 < 121), so it would show more of the left than A3 does, not less. They are recorded as evidence neither for nor against A3's centred strip; the decision to centre rests on node006F's sentence and on his word.

## A3.4 The decisions (new wording; each replaces the quoted text in place, the old text kept as history under "A3:")

**A3.D1 — D1 is amended: the presented rectangle is periods 242..913 and lines 44..299.** Replace the first paragraph of D1 with: *"The presented rectangle is the AHRM's centred display (node006F): the standard PAL display window, periods 258..897 and lines 44..299, widened by eight lores pixels = 16 periods on the left and on the right: **periods 242..913 and lines 44..299, 672 x 256 line-columns** of what the model emits. The machine publishes periods 0..907; **columns 908..913 have no data and are black (A3.D3)**."* The bullets stand with these changes: *"Blanking is not presented"* stays; *"The rectangle is FIXED in beam coordinates"* stays; *"No border is added"* is replaced by **"A border is presented horizontally: the eight lores pixels node006F gives, which the machine emits as COLOR00 (or whatever the program paints there); the platform invents none of its colour. Vertically no border is presented (A3.D6, his Q2 (a))."** The sentence *"Inside the window the border colour is presented as the machine emits it"* now reads *"Inside the rectangle"*.

**A3.D2 — The standard window stays the model's; the rectangle is the platform's.** `AM_CHIPSET_PAL_STD_WINDOW_*` are unchanged, in `include/aminds/am_chipset.h`, and `reference/` is untouched. The rectangle's constants live in `src/hal/rpi4/am_fb_rpi4.h` (spec 1.1) as a **derived, declared superset** of the standard window: `AM_FB_RPI4_PRES_BORDER_LORES 8u` with the node006F citation attached, the margin in periods (16), and the first period and the count derived from the standard window's. D6.8's sentence *"the model authors it and the HAL consumes it; never the reverse"* is about the standard window and still holds; the rectangle is a platform presentation choice (D6 opening sentence: "presentation choices of the platform layer, none of them machine behaviour"), authored once in the HAL header, never in the model.

**A3.D3 — D3 is amended: the framebuffer is 672 x 512, column = period - 242, and the missing columns are black.** Replace the heading's *"640 × 512"* with *"672 × 512"*. The rule *"in full"* becomes: a line with `vpos < 44` or `vpos > 299` is dropped (unchanged); otherwise source period `u`, for `242 <= u <= 913` **that the line published**, goes to column `u - 242` and the line to rows `2·(vpos - 44)` and `+1` (LACE clear; A2.D1 unchanged under LACE); **periods the line did not publish are written black (C-PC1), not left**. *"If a line publishes fewer than 898 periods"* becomes ***"If a line publishes fewer than 914 periods"***: **this is now true of every PAL line (908), by 6 columns, by design**: the short-line rule is a standing 6-column fill. Within the rectangle *"the platform layer adds nothing and discards nothing"* becomes ***"adds nothing except those six black columns (0.9 % of the columns, three lores pixels) and discards nothing it presents"***; *"outside it, D1 discards by decision: 268 of the 908 periods ... and 56 of the 312 lines"* becomes ***242 of the 908 periods and 56 of the 312 lines***. The virtual height doubling stays (*"640 × 1024 × 4 = 2,621,440"* becomes ***672 × 1024 × 4 = 2,752,512 bytes*** for the double buffer; the flip core's five buffers are A3.D4). A lores pixel is still two columns by two rows (square); D2 is unchanged.

**A3.D4 — D4 is amended: the cost, recomputed and still read where it is read.** The table becomes (per field, LACE clear; "today" = D3 as ratified):

| | D3 as ratified | A3 | ratio |
|---|---|---|---|
| framebuffer stores | 256 × 640 × 2 = 327,680 | 256 × 672 × 2 = **344,064** | **1.050×** (1.21× the 912 × 313 path D4 first compared with: 283,296) |
| colour-LUT loads | 163,840 | 256 × 666 = **170,496** (the 6 black columns load nothing) | 1.041× |
| per-field cache clean (ADR-0052 A1.1) | 1,310,720 B | **1,376,256 B** | 1.050× |
| allocation, flip included (A1.2), double buffer | 2,621,440 B | **2,752,512 B** | 1.050× |
| allocation, five flip-core buffers (ADR-0084) | 6,553,600 B | **6,881,280 B** | 1.050× |
| **the presentation log's copy, bus-process side** (A3.2: the range grows from 640 to 670 periods a row; `colour[]` is `uint16_t`, 2 B a period; 256 rows a field) | 640 × 2 × 256 = 327,680 B | 670 × 2 × 256 = **343,040 B** (+15,360 B a field, +60 B a row) | **1.047×** |

The copy row is **computed, not measured**: it runs on the bus process's side, once a row, and is +15 KB a field against a field of 20 ms; it is listed so that the table is the whole cost (Gate 2 C8), and the sitting reads it through `ratio` and `fstall` with the rest. The *"about one point"* projection is scaled with D4's own rule (7.5 points for the draw × (ratio - 1)): **about +0.4 capacity point**, an order of magnitude inside R0460's 6.3 % image variance, so the bars (capacity >= 115, busy+output >= 1.15×) are **re-read, not re-bound**, and the sentence *"a bar check, not an attribution"* stands. **The replicas rule is restated and tightened:** `efficient_on_line` and `lut_on_line` (and `nullfill_on_line`'s documentation) present **the same rectangle by the same helpers as `fb_on_line`**, proved by a byte-equality test of the three sinks' framebuffers (spec 4, T-REPLICA); a replica presenting any other rectangle yields a VOID reading, as D4 says. The per-buffer clean is 21 × 64 KiB; with R0456's floor of 60-82 µs per 64 KiB (R0548 gate0 3.2) that is **1.26-1.72 ms** against 1.20-1.64 ms (computed, not measured; the clean on a drawing stage has never been measured). The audio margin (R0548 3.2: 23 ms against 14.0 ms plus the clean) is 15.7 ms < 23 ms.

> **[Annotated by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The panel's row** (ADR-0086 D4.6, Amends row 19): menu closed, one test a drawn line (256 a field); menu open, net no more than the span it replaces, under ADR-0086 D4.5's assumption (computed, not measured; R-DM-COST, the board reads it).

> **[Annotation rewritten by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18 ("a: ratifico (Recommended)" to A1-1 and "a: sì, anche aperto (Recommended)" to A1-2, as received).]** **The panel's row, under A1** (row 19): with the menu closed, the line function has nothing added. With the menu open, the copy of the span is **added** on the 128 covered lines: computed +340..375 µs a field, about half that under LACE (ADR-0086 A1.5). It replaces the note above.

**A3.D5 — The grant rule (his Q4 (a)): five buffers or today's geometry. This amends ADR-0084 D3.8's refusal table by inserting rows ahead of it** (an amendment of a ratified table, not an annotation; his "R0550 A3: sì" ratifies it, A3.9). The framebuffer is requested at **672 x 512 with 3,072 virtual rows** (six buffers asked, ADR-0084 D4.1: 8,257,536 bytes asked, was 7,864,320); **whether the request is 3,072 rows or 2,560 (five buffers only) was his ratification question D4, answered (a) 2026-11-02: 3,072** (A3.6 gives the consequences; the session recommends keeping 3,072, the request the firmware was measured against at 640 wide, so the first boot changes one thing, not two). Then, in the flip-core images (the shipped image) only:

| event | next request | note |
|---|---|---|
| the wide request is refused in both mailbox shapes | **640 x 512, 3,072 rows** (today's geometry) | before ADR-0084 D3.8's 1,024-row re-request, so the flip core is kept |
| the wide request is granted and the readback gives fewer than five buffers (`virt_h / 512 < 5`, **including a readback of 0**) | **640 x 512, 3,072 rows** | a silent clamp is the case measured at R0546 (`virt_h` = 2,560 of 3,072); the new geometry may be clamped lower |
| the 640 x 512 request is refused in both shapes | 640 x 512, 1,024 rows | ADR-0084 D3.8 row 1, unchanged |
| the 640 x 512, 3,072-row request is granted below five | none: the flip core is not started, R0543's double buffer | ADR-0084 D3.8 row 2, unchanged |
| the firmware grants a width below 672 for the wide request | the margin is taken from the **granted** width (`>= 672` gives 16, else 0) | the picture is always the rectangle the buffer can hold; **the boot line says so (the fourth form below)** |
| the firmware leaves the granted width at 0 | the width **of the request just made** is assumed (672 after a wide request, 640 after a fallback request), never the other (Gate 2 C3) | the same principle as ADR-0084 D3.8's N: a readback of 0 never takes the request of another shape |

At most three requests per boot. **The image says which rectangle it presents, at boot, one line, in four forms** (the line is built from the fields the ladder recorded, spec 1.4; **the digits are the firmware's grant for the request they name**, so the wide grant's `virt_h` and buffer count are saved before any second request and printed from the saved fields, and the grant in force after the fallback is appended): `[R0550] presented area: 672 x 512 ...` (wide, the margin is 16); after a short grant, `[R0550] presented area: 640 x 512 (periods 258..897, the standard window only): the firmware granted virt_h=<v> for 672 x 512, <k> buffers; 640 x 512 requested again ...`; after a refusal, `... the 672 x 512 request was refused; 640 x 512 requested again ...`; and, when the wide grant is narrower than 672 and the margin is therefore 0, `... the firmware granted width=<w> for the 672 x 512 request`. After any of the two fallback forms a tail names the request that was also refused, if one was (`; the 640 x 512, 3,072-row request was also refused, 1,024 rows requested`), and the grant now in force (`; in force: virt_h=<v>, <k> buffers`). **The cause is the first cause and is never overwritten:** a wide grant that was short and then a 640 request that was refused is "short", with the second refusal in the tail, not "the 672 request was refused". Nothing in the flip core, the cut or the worker changes: they take N, height and pitch from the grant. **What the rule cannot do:** if the **second** request is refused (the firmware refuses to reallocate after a granted allocation, which has no precedent for a changed size in any image; the bring-up images re-initialise the framebuffer more than once per boot, `main.c:3368, 3730, 3822` ff., with an unchanged geometry), `am_fb_rpi4_init` fails as it does today when no framebuffer can be had, and the boot line says so (ratification question D3).

**A3.D6 — D6.2 is amended: the horizontal residual is closed for the measured windows; the vertical stays open.** *[R0581 (A6), RATIFIED 2026-12-06: the vertical half is replaced by A6.D1 and A6.D6 (lines 29..312, closed for windows within them if the sitting reads it).]* *"Residual — no border, and overscan is clipped"* becomes: **horizontal: closed at R0550's freeze for every window the acceptance set opens that lies within lores 121..457** (*Capricorn One*'s orange scene's text; *State of the Art*'s right band; *Workbench 1.3*), **provided the sitting reads it**; **still clipped: windows to the left of lores 121 or to the right of the machine's line end** (the orange panel from lores 97 and the logo from 105 are cut by 24 and 16 lores; *State of the Art*'s left band periods 226..241), the same trigger: *"a program in scope that opens a window wider or shifted relative to the rectangle, or Francesco seeing content cut off"*. **Vertical: unchanged and open** (his Q2 (a)): *State of the Art* opens VSTART 28, VSTOP 318/308 and draws in lines 28-43 and 300-311; *Capricorn One* opens VSTART 34 in fields 8,849-9,892 with content on lines 34-43 (Gate 0 2.2, 2.3); node006F's border would give lines 36..307 and the AHRM's displayable band (node0085) is 29..311. Trigger: his word, or a title judged cut at the top or bottom.

**A3.D7 — D6.5 is rewritten: the area's number and centring are sourced; that it is what a PAL tube showed is not; blanking's position stays unsourced.** Replace the sentence *"Nothing in D1-D3 depends on any of it — the window's own coordinates are sourced — and it is registered so that a future border or overscan decision knows what it lacks."* with: ***"The presented area depends on none of it: its width and its centring are node006F's statement for a normal display (eight low resolution pixels around the display window at ($81,$2C), the same for PAL and NTSC), and its left edge is the standard window's left edge minus those eight lores pixels, not a measurement of the programs in scope. That this strip is what a PAL A500 face or any given monitor showed is not sourced: it is Francesco's decision (R0550, Q0 (a)). What also stays unsourced is where horizontal blanking falls in beam coordinates, and so which part of the 336 lores presented was visible on a real tube (R-PA-TUBE)."*** The sentences on 368 and 362 stay. *[R0579 (A5), RATIFIED 2026-12-04: replaced by A5.D7 (blanking's position is sourced: node004C read in its own frame); the old text kept as history.]*

**A3.D8 — D6.6 is re-stated for the board's mode.** *[Amendment A4 (R0554), RATIFIED 2026-11-08: superseded by D3-A4: the mode is 1080p50 since R0554.]* Replace the 1080p arithmetic by the mode `src/hal/rpi4/config.txt:48-49` sets (`hdmi_group=1`, `hdmi_mode=19`: 1280 x 720 at 50 Hz, R0510-A): **under a continuous aspect-preserving fit the framebuffer is height-limited, 720 / 512 = 1.40625, so 672 x 512 becomes 945 x 720 (was 640 x 512 becoming 900 x 720)**; a non-integer scale in either reading. That the firmware preserves the aspect at this mode is **[UNSOURCED]**; the sitting's photograph reads it (a known lores square). The trigger stays: *"a display on which neither happens, or a picture visibly softened."* The 1080p statement is history.

**A3.D9 — D6.7 and A2 are NOT changed (confirmed).** The rows are unchanged (lines 44..299, 512 rows): D6.7's tear-row doubling and A2.D1's row rule `2·(vpos - 44) + parity`, its origin and its short-grant guards stand as written. **Annotation only:** A2.D1's *"width 640"* reads 672; A2's replica statements ("keep the progressive mapping") are unchanged.

**A3.D10 — D6.8 is amended: the rectangle has one spelling, in the HAL header.** The four `AM_CHIPSET_PAL_STD_WINDOW_*` keep their single definition (the model's). The rectangle's constants (`AM_FB_RPI4_PRES_*`) have **one definition each, in `src/hal/rpi4/am_fb_rpi4.h`, with the node006F citation attached**, and every consumer (the shipped sink, the two replicas, the log's copy range) uses the same helpers. `tests/check_display_window_spelling.sh` gains the checks of spec 5.1 (one definition of each new constant; the citation; no bare literal of the new numbers; every sink names the helpers). **The old check (4) still holds** (each sink names the four standard constants).

> **[Annotated by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The panel's constants are spelled once, in `am_fb_rpi4.h`** (ADR-0086 D4.8, Amends row 20). The two R-PO replica sinks do not get the panel.

**A3.D11 — D7 is amended: what Gate 3 and the board verify.** *"The granted geometry ... 640 × 512 with virtual 640 × 1024"* becomes: **the granted geometry is read back from the mailbox and printed: 672 x 512 and the virtual height in the flip-core images (N = 5 expected, A3.D5), 672 x 1024 in the double-buffered images; the boot line of A3.D5 says which rectangle is presented.** *"The window's placement"* becomes the rectangle's placement: checked on the host against the model's own gate (columns 0..665 are periods 242..907, columns 666..671 black, nothing at period 241 or 914), and on the board by the photograph. The bands stage paragraph stands (band 0 disappears, doubled rows); only its fill is 672 wide when the firmware grants it. *[R0579 (A5), RATIFIED 2026-12-04: columns are periods 186..907 of the row, then periods 0..29 of the NEXT row, then black past period 937; the boot line is "[R0579] presented area: ..." with the granted width and pitch (A5.D5).]* *[R0581 (A6), RATIFIED 2026-12-06: rows are 2 (vpos - 29) (+1, or the parity) on the tall frame; rows 568..571 and the last line's columns 722..783 are black; the boot line is "[R0581] presented area: ..." with the granted width, height and pitch (A6.D5).]*

**A3.D12 — D6.1 is amended by reference.** D6.1's first item names *"the presented rectangle (D1)"*; it now means D1 as amended (A3.D1). No new wording is needed in D6.1 beyond a dated note "R0550 (A3): read D1 as amended" (C7: an earlier draft listed D6.1 among the amended decisions without giving text).

## A3.5 Alternatives considered (Gate 0's lettering, `gate0_research.md` 4.1)

- **O0, now (640 x 512).** Rejected by his Q0 (a): it cuts the "p" of *Capricorn One*'s orange screen, which he saw.
- **A (704, from lores 97) and B (714, 97..453.5), C (736, from 86).** Rejected: they cover lores 97 and so need a left edge **measured on our titles** (HSTART 97, 113), "No Magic" only if the edge moves by amendment; they put the standard window about 14 lores right of centre because the machine cannot supply the right-hand margin; and the 97 is not a source's statement. Q0 (a) replaced them with the sourced border.
- **D, E, F (lines 29..311, 566 rows).** Rejected by his Q2 (a): the picture would shrink by 9.5 % for every title (1.406 to 1.272 at 720p) and, if the firmware's cap is on rows, five buffers become four (`floor(2,560 / 566)` = 4) and tearing returns. Their trigger stays (A3.D6).
- **G, the whole raster (912 x 312), ADR-0058 Alternative (D)'s 368 x 283.** Rejected as before: the beam's area is larger than the face of the screen (node006F); the horizontal position of blanking is unsourced; its right edge crosses the line wrap. Of D's three reasons, the second and third still hold and **the first is replaced** by node006F's own number.
- **The six columns, the options considered:** (a) black, the existing C-PC1 rule, no code beyond the one that exists; (b) repeat the row's last published colour (or its COLOR00): a new platform rule that invents pixels, which D3 forbids; (c) stop the rectangle at the line end, 666 columns: nothing invented, the standard window 1.5 lores off centre. **Ratified 2026-11-02: (a)** (his D1 a).
- **A build option for the old geometry** (`-DAMINDS_PRESENTED_AREA=...`). Rejected **by the reasoning of ADR-0058 (H)** (*"a switch is not a decision"*): (H) rejected a **user-selectable display mode**, not a build option, so the citation holds **by analogy only**. The fallback of A3.D5 reaches the old geometry at run time, which is a rule, not a switch.
- **Keep the wide area with four buffers when the grant is short** (his Q4 (b)). Declined by his Q4 (a); ADR-0084's maths was done for five.

## A3.6 Consequences

- **Memory and bandwidth:** +5 % in every figure of A3.D4. The five buffers are 6,881,280 bytes, 327,680 more than today's grant (6,553,600). **If the firmware's cap is on bytes (not rows), five buffers do not fit: `floor(6,553,600 / 2,688)` = 2,438 rows = 4 buffers, and the fallback of A3.D5 fires; if the cap is on rows (2,560) the grant stays five.** Which it is, is unsourced (`gate0_research.md` 4.4) and decided by the first minute of the first boot. **The request size (ratification question D4):** under a **row cap of 2,560** both requests (3,072 rows, 8,257,536 B, or 2,560 rows, 6,881,280 B) are granted five buffers, the same picture; under a **byte cap of 6,553,600** both exceed it, both are clamped to 2,438 rows (four buffers) or refused, and the fallback of A3.D5 fires in either case; no modelled cap makes the two differ in the outcome. They differ in what the boot isolates: with 3,072 rows asked, the only change from R0546's measured request (3,072 rows at 640 wide, granted 2,560 rows) is the width; with 2,560 asked, a short grant could be the width or the rows. The sixth buffer is unusable either way (ADR-0084 A-1, A-2: offsets above 2,048 rows are not honoured, N_max = 5), so 3,072 rows buy nothing beyond isolating the variable. Recommendation: **keep 3,072**.
- **The tripwire:** R-GNG-TRIPWIRE (`T <= 96,450` cycles on *Capricorn One*'s heaviest phase, `throttled` = 0) was met and closed at R0542 and does not guard this release. The draw runs on core 0, the bus process's core, and adds 5 % of the draw to its line: the **sitting reads `ratio` = 100, `fstall` = 0 and `throttled` = 0 as hard stops**, as R0546's and R0549's did; a loss returns to Francesco, it is not repaired by the session.
- **Identity.** `src/machine`, `include/`, `reference/`, `golden/`, `tools/refexport`, `tools/oracle` byte-identical; the host Oracle at epsilon = 0 unchanged; **the board Oracle's compared quantity is not affected by construction** (the frame hash folds every delivered row before the crop, `am_fb_rpi4.c:715-721`; the H and W images declare no window). **Every image that links `am_fb_rpi4.c` changes in its HAL objects.** The pre-flip byte-reproduction promises (R0543's `ks-off`, R0546 D8.5's *"`-DAMINDS_FLIP_CORE=OFF` reproduces R0543's image byte for byte"*) **end at this amendment**, because the geometry is no longer an option; the image the promise described stays in the delivery directory (`kernel8-r0549-shipped.img`, tag `frozen-reference-r0549` for the Reference). The DISABLED identity scripts (`flip_identity`, `cores_offbuild_identity`, `cores_default_identity`, `r0546_off_identity`) compare against historical baselines and are not re-run; their records stay history (ratification question D2).
- **The six black columns** are a convention (C-PA1), visible on a title whose border is not black (measured on the Gate 0 frames, fields >= 300, every 50th field, rows 44..299: *Workbench 1.3* 100 % of rows end in a non-black pixel at period 907, *State of the Art* 79 % (40 % differ from COLOR00), *Capricorn One* 12 %). On the panel they are 6 x 1.40625 = **8.4 pixels of 1280**.
- **The "p" clearance is 2 lores.** The lettering's first pixel is at lores 123 and the rectangle starts at 121; the sitting's first check is sensitive to a two-lores error and will show it.
- **Amends rows for the repository sweep** (Gate 3 re-runs the terms `640`, `2,560`, `1,310,720`, `REQ_WIDTH`, `STD_WINDOW`, `258`, `897`, `ADR-0058 D1` in `src/hal`, `tests`, `releases/*/tests`, `docs/adr`; any hit not on this list is dispositioned in `gate3_implementation_notes.md`): ADR-0058 **D1, D3 (heading, rule, the two figures, the virtual-height figure), D4 (table, replicas), D6.1, D6.2, D6.5, D6.6, D6.8, D7, Alternative (D), Consequences ("clipped until D6.2 fires"), Future implications ("the rectangle grows and the aspect does not": it did)**; `src/hal/rpi4/am_fb_rpi4.h` (geometry comments `:35-62`), `am_fb_rpi4.c` (`fb_on_line`, `am_fb_rpi4_init`, `:557-602` comments), `main.c` (the two replicas `:405-575` and their header comment, `:3441`-`:3452` bands comments, `:3972-3979` the static asserts and the copy call), `flip_cal.c`'s comments (patterns 640 wide in a 672-wide buffer), `check_display_window_spelling.sh`, `check_component_observation.sh` R17 (e) (2)-(3), `mutate_window_check.sh` P39 (text of the index expression).

## A3.7 Annotations to apply (each is a dated in-place note, not a re-decision)

- **ADR-0044 D5** (the sink's geometry): *"R0550 (ADR-0058 A3): the sink's rectangle is periods 242..913 x lines 44..299; the column is `period - 242`; 672 x 512."*
- **ADR-0052 D2, A1.1, A1.2, A1.6** (the request, the clean's extent, the init clear's extent, the tear rows): *"R0550 (ADR-0058 A3): the width is 672; per-field clean 1,376,256 B; the init clear covers all granted buffers at 672 x 512; the tear residual's extent in rows is unchanged (A3.D9)."*
- **ADR-0072 A1.D3** (the copy range): *"R0550 (ADR-0058 A3): the declared range is the presented rectangle clipped to the log slot: first 242, 670 periods (242 + 670 = 912); the sink reads columns up to period 907, which the range contains. No machine change."*
- **ADR-0081 D8.3**: unchanged (H and W declare no window); noted so the sweep records the disposition.
- **ADR-0084** (the flip core): D4.1's *"granted rows / 512"* and the request *"6 x 512 = 3,072 rows (7,864,320 bytes)"* read **8,257,536 bytes asked at 672 wide**; A-1 and A-2's grant *"`virt_h` = 2,560 ... five buffers"* is the measurement at 640 wide; **annotation A-3: N = min(5, granted rows / 512) is unchanged, and whether the wide grant is five is read by R0550's first boot; if it is not, ADR-0058 A3.D5's fallback applies and ADR-0084's D3.8 table gains the first two rows of A3.D5 ahead of its own. ADR-0084 is not re-decided: its maths stays for five buffers. D3.8's table is amended by the two inserted rows (A3.D5): an amendment of a ratified table, ratified by his "R0550 A3: sì", not a note.**
- **The promises that end (C6): ADR-0084 D8.5 and the Consequences sentence at `0084-flip-core.md:344`** (*"for `-DAMINDS_FLIP_CORE=OFF` after it, the shipped image is R0543's, byte for byte"*), **D16** (its identity proofs, retired as history with the DISABLED scripts), and **ADR-0082 D3** (*"`-DAMINDS_SMP_CORES=OFF` is today's shipped image, byte for byte"*, `0082-cores-default-flip.md:69`): each gets a dated note "R0550 (ADR-0058 A3): the reproduction promise ends here; the image it described is `kernel8-r0549-shipped.img`, and the identity scripts of R0543/R0546 are history". The `CLAUDE.md` item 1 sentences that say `-DAMINDS_FLIP_CORE=OFF` reproduces R0543's image and `-DAMINDS_SMP_CORES=OFF` the pre-flip image are corrected at the freeze, as the file's own practice is (fixed, not worked around).
- **ADR-0058's own header** (*"Amends"*): add *"A3 (R0550): D1, D3, D4, D6.1 (by reference, A3.D12), D6.2, D6.5, D6.6, D6.8, D7"*.
- **The live register** (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`): R-CAPRI-LEFTCOL closes at the freeze if the sitting reads the "p" whole; new rows in A3.8; R-KBD-SOTA is read at the same sitting.

## A3.8 Register (owner Platform Output unless stated)

**[Annotated at the closure of Components on Cores, 2026-11-07, by Francesco's words "Chiudo Components on Cores. Q1 sì; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 sì in blocco."]** The six rows below are carried to *SIMD Paths*' register with their owner restated: Platform Output closed on 2026-09-13, so the owner is **the next release that edits the presented area (this ADR)**. The triggers are unchanged.

- **C-PA1**, the six columns beyond the line are black. Trigger: Francesco judging the seam wrong, or a PAL line that publishes more than 908 periods.
- **R-PA-VERT**, vertical bands still cut (A3.D6). Trigger: his word, or a title cut at top or bottom.
- **R-PA-TUBE**, whether lores 121..457 is what a tube showed; node006F gives the number and the centring for a normal display (the same in PAL) and says "part of the display may not be visible"; its figure is NTSC and schematic; the video and emulator comparisons of A3.3 item 6 are hypothesis-grade. Trigger: a hardware capture or a source that gives the visible area of a PAL A500 with the 1084S.
- **R-PA-FW**, the firmware's cap on the virtual framebuffer (rows or bytes) at 672 x 512 (unsourced, read by the first boot).
- **R-PA-720P**, the firmware's scale at 1280 x 720 @ 50 Hz (A3.D8), read by the photograph.
- **R-PA-REGRANT**, the firmware's behaviour on a second allocation of a changed size after a granted one (A3.D5); read only if the fallback fires.

## A3.9 What he ratifies (Manifest §6.3)

The rectangle (A3.D1-D3), the placement of its constants in the HAL header (A3.D2, D10), the six black columns (ratification question D1, answered (a)), the grant rule and its failure (A3.D5, question D3), the end of the pre-flip reproduction promise (question D2; the notes of A3.7 on ADR-0082 D3, ADR-0084 D8.5 and `0084:344` are its application), the close of D6.2 horizontally and the amended D6.5 sentence (A3.D6-D7), the sitting (spec 9), **the insertion of two rows into ADR-0084 D3.8's table (an amendment of a ratified table, A3.D5)**, **the request size (question D4, answered (a): 3,072 rows)**. Silence is not consent; the line is **"R0550 A3: sì"**.

## Amendment A4 (R0554) — the board scans out at 1080p 50 Hz, and the firmware's scaler is asked for nearest-neighbour

**Status: RATIFIED 2026-11-08, revision 2.** Francesco's words, verbatim: *"0554 A4: ratifico; R3 a."* (on `docs/domande_ratifica.md`, R1-R5; R3 = (a): R-PROBE-FWREV is read by re-probing at the next sitting).
- Revision 2 applies the blind Gate 2 (Sonnet, PASS WITH CONDITIONS, `docs/gate2_blind_review_1.md`): B-1 and conditions 5, 6, 10, 11, 12, 14 and 15, with notes 3, 7, 13, 16 and 17.
- The discharge table is in the Release Document.

**Model in force.** The session's model is Opus 5.5. The harness's environment block states it, and the repository's `.claude/settings.json` carries no pin. The policy default is Sonnet, so this is a rule 14 deviation, recorded here. Gate 2 ran on Sonnet.

**Release.** R0554 (`releases/R0554_Sharp_Presentation/`). It runs beside R0553 under the Concurrent Release Protocol. R0553 touches `src/machine/am_denise.c`; this release touches `src/hal/rpi4/config.txt` and the pin on it. They share no file.

**What opens it.** Francesco's words, verbatim and in order, 2026-11-08:
1. The request: *"Facciamo un ragionamento parallelo, vorrei valutare degli algoritmi di upscaling e dei filtri"*.
2. His answers: *"1.immagine morbida, 2 TV 1080p , non so se accetta i 50Hz. 3. Fissi, sceglierei il Migliore."*
3. After the three variants were tried on his TV: *"OK config-c-1080p50-nearest.txt"*. Then *"ok"*. Then, to the two questions put to him, *"Sì, provate, C migliore"* and *"Tutto ok"*.
   - The first question was: tried, and is C the best?
   - The second was: with C, is the picture there, the sound normal, and no tearing?

These words fire ADR-0058 D6.6's own trigger: *"a display on which neither happens, **or a picture visibly softened**"*.

### A4.1 — Why

**The chain at 720p50, before this amendment.**
- The machine presents 672 × 512 (ADR-0058 A3). In a non-interlaced field every Amiga line is 2 framebuffer rows.
- The board scans out CEA mode 19, 1280 × 720 at 50 Hz (`src/hal/rpi4/config.txt:48-49`, R0510-A).
- The firmware scales 512 rows to 720, a factor of 1.40625 (A3.D8) [computed].
- **His display is a 1080p TV** (his answer 2). It scales the 720-line signal to its 1080 lines, a factor of 1.5, with its own filter [inferred, not read: a fixed-pixel 1080p panel shows a 720p signal only by scaling it].

So the picture went through **two interpolations in series**, and he saw it soft (his answer 1).

**What was tried.** On 2026-11-08, on his TV, with the shipped kernel (`kernel8-r0551-shipped.img`, unchanged). Only `config.txt` differed:

| variant | `config.txt` | his reading |
|---|---|---|
| A | today's (`hdmi_mode=19`, 720p50) | the reference |
| B | `hdmi_mode=31` (1080p50) | tried |
| C | B plus `scaling_kernel=8` | **"C migliore"**; picture, sound and no tearing: **"Tutto ok"** |

- The three files are in the delivery directory, with their sha256 in `SHA256SUMS`.
- **No serial log and no photograph were committed or received.** The reading is his statement, the form R0546 (b2) and R0543 accepted for the tearing.

### A4.2 — The sources (Manifest §6.4)

**Source class.** These are facts about the Raspberry Pi firmware, not about the Amiga. The Authorized Technical Ground Truth (§4.3.1) does not cover them. ADR-0058 D6.6 already says the firmware stage *"is outside the project's control; it is named, not claimed"*. The firmware documentation is the only primary source there is.

- **Mode 31 = 1080p at 50 Hz [read].**
  - Raspberry Pi documentation, `legacy_config_txt.html`, "Legacy video options" > "HDMI mode" > `hdmi_mode`: *"These values are valid if `hdmi_group=1` (CEA):"* and the table row *"| 31 | 1080p | 50Hz | 16:9 | |"*.
  - The same page states that its options *"remain documented here as they can still be of benefit to you if you're doing bare-metal development"*.
  - [read at Gate 3, verbatim, from the documentation's source: `legacy_config_txt/video.adoc:159`, `:345-348`, at `raspberrypi/documentation` `21d772e7`; `docs/sources/rpi_docs_quotes.md`].
- **`scaling_kernel` is UNSOURCED.** At Gate 3, `grep -rl scaling_kernel documentation/asciidoc/computers` at `21d772e7` finds 0 files, current and legacy pages alike (`docs/sources/rpi_docs_quotes.md`). Value 8 selecting nearest-neighbour is a community report, not a document.

  **What is known is only what his eye read, once, on his TV, with the card's firmware (`fw-2026-10-06`):** with the line, the picture is sharper than without it, and it was displayed. Its mechanism is not claimed. Nothing is claimed for another firmware or another display.
- **That the firmware keeps the framebuffer's aspect at 1080p50 is UNSOURCED**, as it was at 720p50 (A3.D8). His reading saw no distortion; nothing was measured.

### A4.3 — The decisions

**D1-A4 — The board's scan-out mode is CEA 31, 1920 × 1080 at 50 Hz.**
- `hdmi_group=1`, `hdmi_mode=31` replace `hdmi_mode=19`.
- The field rate stays 50 Hz, so R0510-A's reason (each PAL field shown once) is kept whole. The flip's anchor still reads the firmware's vsync period and gates it to [19.5, 20.5] ms (ADR-0084 D3.8).
- A display that refuses 50 Hz shows nothing. The recovery is the one R0510-A wrote: restore the previous line. Its comment is kept and restated.

**D2-A4 — The firmware's scaler is asked for nearest-neighbour: `scaling_kernel=8`, declared unsourced.**
- It is a Platform Output convention, chosen by his eye on the board.
- It is meant to remove an interpolation, which agrees with D5 ("No ... filter"). That it does so is the community's report, not a document.
- Register row **R-SCALEK-UNSRC** (A4.6) carries its status.
- **What happens on another firmware is not known** [unsourced; observed once: on his board with `fw-2026-10-06` the picture was displayed]. The recovery is to delete the line, which gives variant B, also tried and also displayed.

**D3-A4 — The geometry, restated (replaces A3.D8's 720p sentence in D6.6).**
- Height-limited, 1080 / 512 = 2.109375, so 672 × 512 becomes 1417.5 × 1080, about 1418 × 1080 [computed, rounded]. Each Amiga line is 4.21875 panel rows.
- **Vertically,** without interpolation every 32 Amiga lines become 135 rows: 25 lines 4 rows tall and 7 lines 5 rows tall [computed: 25·4 + 7·5 = 135].
- **Horizontally the same factor applies.** Every 64 framebuffer columns become 135 panel pixels: 57 columns 2 wide and 7 columns 3 wide [computed: 57·2 + 7·3 = 135]. So a lores pixel (2 columns) is 4 or 5 panel pixels wide.
- **The uneven rows and columns are the cost of D2-A4, and they are declared here.** He saw no defect: the question he answered "Tutto ok" to named the scrolls.
- The alternative with even rows is integer ×2 (1344 × 1024) drawn by the platform. It is recorded with a trigger (R-PA-INT2) and not taken: it costs four times today's draw on a core.

**D4-A4 — What does not change.**
- The machine, the Frozen Reference, the Oracle, the presented area (672 × 512, A3), the pixel aspect (D2), D5 and the kernel.
- **No code changes, and the kernel is the same file:** `kernel8-r0551-shipped.img`, sha256 `45d86e42…` (`/home/francesco/aminds-target-images/SHA256SUMS`).
- The board Oracle's per-field hash exists only in the bench images H and W. It is `fb_on_line`'s first statement, under `#ifdef AM_CORES_FRAME_HASH`, before any return (`src/hal/rpi4/am_fb_rpi4.c:901-907`, ADR-0081 D8.4). It folds the rows the machine delivers, before the framebuffer and the firmware's scaler. So no hash depends on the HDMI mode.
- **The framebuffer request is unchanged:** 672 × 512 physical, the virtual height of A3.D5's ladder (3,072 rows). Whether the grant still reads five buffers at 1080p50 belongs to the boot log in A4.5 item 5.

**D5-A4 — The shipped `config.txt`.** The two option lines are exactly those of variant C. The comments are rewritten to cite this amendment. The firmware ignores lines beginning with `#` [read: the file's own lines 1-47 are comments the firmware has booted with since R0123]. So the shipped file and the one he tried differ only in comments.

### A4.4 — Alternatives

- **(K0) Keep 720p50.** Rejected: two interpolations, "immagine morbida".
- **(K1) 1080p50, the firmware's own filter (variant B).** It removes the TV's scale. He judged C better. Recorded as the fallback: deleting the `scaling_kernel` line gives B.
- **(K2) Integer ×2 drawn by the platform, a 1920 × 1080 framebuffer at 1:1.** Rows even, 1344 × 1024 with bands.
  - Cost: four times the draw [computed, model: 1,376,256 pixels a field against 344,064]. Today the draw runs where presentation runs.
  - A new design: a core, a cost reading, an ADR. Parked as R-PA-INT2.
- **(K3) CRT or scanline filters, pixel-art upscalers.** Not asked for: he asked for the sharpest picture. D5 stands.

### A4.5 — What Gate 3 and Gate 4 must satisfy

1. **`src/hal/rpi4/config.txt`.** The two lines of D1-A4 and D2-A4, the comments per D5-A4, nothing else changed.
2. **The pin, amended where it lives.**
   - `tests/check_smp_barrier.sh` B12 pins `config.txt` byte for byte to its base. B12 instead compares the file with **R0554's declared hunk reverse-applied**: `releases/R0554_Sharp_Presentation/tests/host/declared/src__hal__rpi4__config.txt.patch`, its sha256 pinned in B12.
      - So every other byte is still held, and a later edit still fails B12 until it is declared.
   - **How, given B12's code.** `unflip()` (`check_smp_barrier.sh:256-278`) first takes R0542's pre-view (`pre_r0542`), then reverse-applies only R0539's declared hunks, from a hard-coded directory. `config.txt` has no R0539 hunk, so today `unflip` returns the pre-view unchanged.
   - R0554's reverse-apply is therefore a **second step, applied to `unflip`'s output for `config.txt` only**, inside B12 and before the comparison with the base. The patch's sha256 is pinned there.
   - B12's pass text (`:1048`, "config.txt … equal the base") and the comment at `:970` are amended to say so.
   - R0539's frozen `untouched_set.sh` is not edited: it is frozen history and not part of `verify`.
3. **The full host verify passes.**
4. **The delivery directory:**
   - `kernel8-r0551-shipped.img` plus the new `config.txt`;
   - variants A and B kept for the record until the freeze, then removed (current sitting only).
5. **Gate 4 is his reading of 2026-11-08** (A4.1), if he confirms at ratification that it stands. The option lines he tried are the shipped ones.
6. **A residual, not a nicety: nothing was measured at 1080p50.** The flip's anchor, its phase and its latency were measured only at 720p50 (ADR-0084).
   - The active period is the same: 1080 of 1125 lines against 720 of 750, 0.96 × 20 ms = 19.2 ms in both [computed from the CEA totals; R0510's reading measured 720p50's period].
   - Still, the record must hold **one serial log booted with the new `config.txt`**, at R0553's next sitting. It should show:
     - a `672 x 512` granted line and no `640 x 512` fallback (R-PA-REGRANT dormant);
     - the flip anchored, with no `WARNING flip-anchor`;
     - the flip's `late`, `fdrop` and `frep` at their 720p values.
   - If they are not, that is a finding against D1-A4: the fallback is variant A, and the decision returns to him.
   - Register row R-PA-1080-LOG (A4.6).
7. **R-PROBE-FWREV fires.** Its retained trigger is "a changed `start4.elf` date, `config.txt` or a new NO MATCH on re-probe" (`SIMD_PATHS_MILESTONE_STATE.md:109`; ADR-0074 D11 at `0074:191`, and its register at `:259`). The probe compares the firmware's ARM stub, which an HDMI line is not expected to move [inferred]. The trigger names the file, though, so the decision is his (`docs/domande_ratifica.md` R3):
   - (a) re-probe at the next sitting: one boot of the probe image (R-PROBE-FRAGMENT, kept OFF for exactly this);
   - (b) rule that a display-mode line does not touch what the probe measures.

### A4.6 — Register

- **R-PA-720P** (the firmware's scale at 720p50, to be read by a photograph): **closed as superseded.** The board no longer scans out at 720p. Its owner, "the next release that edits the presented area", was a proxy for this release.
- **New, R-SCALEK-UNSRC:** `scaling_kernel=8` is undocumented by Raspberry Pi; its effect is read by his eye only.
  - Owner: Platform Output, held by the milestone.
  - Trigger: a firmware update on the card (`fw-2026-10-06` today), a display where the picture reads differently, or a source that documents the option. The fallback is to delete the line (variant B).
- **R-PROBE-FWREV:** fired by `config.txt` (A4.5 item 7); its reading follows his R3.
- **New, R-PA-1080-LOG:** no serial log yet at 1080p50 (A4.5 item 6).
  - Owner: R0554 until its freeze, then Platform Output.
  - Trigger: the next sitting's boot with the new `config.txt`. It closes when the log reads as item 6 says.
- **Recorded precondition of his reading:** his TV in Game/PC mode with overscan set to fit the screen (`LEGGIMI-config.txt`). `config.txt` sets no `disable_overscan`. On another TV the picture may be scaled again by the TV.
- **New, R-PA-INT2:** the even-row alternative (K2).
  - Owner: Platform Output.
  - Trigger: he sees uneven rows (lines 4 and 5 rows tall) in a scroll, or a display where D2-A4 is ignored.

### A4.7 — Annotations to apply at Gate 3

Each annotation is added in place and dated. The ratified text is not otherwise edited.

| where | the annotation |
|---|---|
| ADR-0058 Status line, and its Amends header line (A3's, `0058:1253`) | A4 ratified, with his words; A4 amends D6.6 and A3.D8 |
| ADR-0058 D6.6: its first sentence ("640 × 512 becomes 1350 × 1080", `0058:309-310`) and, after A3's note, the 720p sentence | both are history: the board scans out at 1080p50 (D1-A4), with nearest-neighbour requested (D2-A4, unsourced); 672 × 512 becomes about 1418 × 1080, rows and columns uneven by one (D3-A4) |
| ADR-0058 A3.D8 | superseded by D3-A4 |
| ADR-0084 D3.8, the U formula's sentence naming "the 720p50 mode's geometry" (`0084:245`) | the mode is 1080p50 since R0554; the period is still 50 Hz, and the active time is the same 19.2 ms (0.96 × 20 ms in both modes), so 26.7 rows/ms is numerically unchanged and nothing is re-bound |
| ADR-0084 `:330`, "`config.txt` (the 50 Hz mode stays)" | still true: the mode stays at 50 Hz; its resolution changed by R0554 |
| ADR-0074 D11 (`:191`) and register (`:259`), R-PROBE-FWREV | fired by R0554's `config.txt`; read per his R3 |
| `config.txt`: the header, *"Unchanged since R0123"* (`:3-4`), and the R0510-A comment (`:44-49`) | the header says what changed and when; the R0510-A comment is restated per D5-A4 |
| `SIMD_PATHS_MILESTONE_STATE.md` register | R-PA-720P closed as superseded; R-SCALEK-UNSRC, R-PA-1080-LOG and R-PA-INT2 added; R-PROBE-FWREV annotated |


## Amendment A5 (R0579) — The presented rectangle is widened to W-a, the AHRM's unblanked band centred on the standard window; the columns past the line come from the next row; the grant ladder gains a rung

**Status: RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"), revision 4.** His words, verbatim: *"a: ratifico (Recommended)"* (on `releases/R0579_Visible_Area/docs/gate2/domanda_ratifica.md`; recorded in `releases/R0579_Visible_Area/docs/gate2/risposte.md`), which ratified this text, `specs/visible_area.txt` revision 4 and the eight points of `docs/gate1/open_questions.txt`; point 4: R-PA-VERT stays open. Placed 2026-12-04 at R0579's Gate 3 from `releases/R0579_Visible_Area/docs/gate1/adr_0058_a5.txt` (revision 4), converted mechanically (its separator lines dropped, its section titles made headings, its PROPOSED status replaced by this one); IMPLEMENTED on the host at Gate 3; NOT frozen.

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the revision-4 session (Gate 2 round 2 applied; revision 3 was the substitution session; revision 2 was Gate 2's, Opus 5.5; revision 1 Gate 1's, Sonnet 5.5). No fallback observed. .claude/settings.json carries no model pin.
Date 2026-12-04. Release R0579 (releases/R0579_Visible_Area/). Specification: specs/visible_area.txt revision 4 (cited "SPEC VA-n.m"). What changed from revision 1, by
finding: docs/gate2/revision2_record.txt; from revision 2 to 3 (his answers substituted): docs/gate2/revision3_record.txt; from revision 3 to 4 (Gate 2 round 2): docs/gate2/revision4_record.txt.

MARKS (Manifest 7.2: no magic). Every statement is one of:
  [SOURCED]  read in place in the Authorized Technical Ground Truth (the AHRM at /home/francesco/ahrm_adcd21/txt, Manifest 4.3.1) and quoted, or computed from it or the model's constants.
  [DECIDED]  Francesco's decision (verbatim words quoted) or a technical choice of this release, said so; not a statement about the original machine.
  [HYPOTHESIS] hypothesis-grade (emulator source, Francesco's ruling of 2026-09-11): never decides what a primary source states.
  [UNSETTLED] no admitted source settles it; stated, not decided.
  <D1'> marked the one place his renewed answer fills; it is filled (W-a, 2026-12-04) and the text is resolved. The rows he did not choose (W-b, W-c, W-d) survive only as "not chosen" notes (A5.D1, A5.4).

Francesco's words this amendment applies, verbatim (docs/gate0/risposte.md, 2026-12-04):
  D2 "a: restano 256 (Recommended)": 256 lines, unchanged. STANDS.
  D1 "a: 362 punti (Recommended)": given on a premise found wrong at Gate 2 (the left edge read as lores 108; research.txt 11.4). SUPERSEDED by D1'.
  D1' "a: zona del manuale, centrata (Recommended)" (docs/gate2/risposte.md, 2026-12-04): W-a: 392 lores (93..485), 784 columns, centred on the standard window; the 16 lores
     past 469 black; 256 lines (his Gate 0 D2 a).
  (D3 "a: adotto come ipotesi (Recommended)" concerns R0580, the machine's window past the line wrap; it is not decided or touched here.)
  P "a: non adesso (Recommended)" (docs/gate2/risposte.md): no new RP2040 image in R0579; kernel8-r0575-shipped stays; rebuilt and booted with rule L at R0580's sitting;
     register row R-PA-PICO-LAG.
His opening words, 2026-12-03: "Io a video vedo molto meno di quanto mostra Amiberry o un A500 reale. Potresti verificare?" (the trigger of R-PA-VERT and of D6.2).


### A5.0 — WHAT THIS CHANGES, IN ONE PARAGRAPH

A3 presented lores 121..457 (672 x 512) and filled the six columns the machine's line does not reach with black. A5 presents the rectangle of his D1' answer (W-a: lores
93..485), whose columns past the line's last period (908) are the FIRST PERIODS OF THE NEXT MACHINE ROW up to the manual's first blanked period (938, i.e. 30
periods), because the AHRM's picture line continues past the horizontal counter's wrap [SOURCED]; any column at or past period 938 is black, because the AHRM's blanking has begun
there [SOURCED] (32 columns). The six black columns of A3 (C-PA1) end: on the old rectangle too they are the next row's periods 0..5. The grant ladder gains the old
rectangle as its first fall-back (WIDE -> 672 -> 640). Vertically nothing changes (lines 44..299, his D2 a). Nothing in src/machine, include/, reference/, golden/, tools/refexport,
tools/oracle changes. The window Denise keeps open past the wrap is R0580's.


A5.1 THE SOURCES (Manifest 6.4), read in place

[SOURCED] node004C (2 / WAIT / Horizontal Beam Position): "The horizontal beam position has a value of $0 to $E2. ... Horizontal blanking falls in the range of $0F to $35. The standard
  screen (320 pixels wide) has an unused horizontal portion of $04 to $47 (during which only the background color is displayed)." ... "In PAL, they are all 227 long."
  READ IN ITS OWN FRAME (research.txt 11.2): the two ranges are in one frame (the "horizontal beam position", Agnus's colour clocks). The standard screen's first position is $48
  (the first outside "$04 to $47"); 72 + 160 clocks ends at $04/$05 of the next line, so the sentence is consistent with itself to one clock. Blanking's end ($36 = 54) lies 18
  clocks = 36 lores BEFORE the standard screen's first pixel; blanking's start after the wrap (227 + $0F = 242) lies 170 clocks = 340 lores AFTER it. Relative to the picture
  (DIW 129, node006F's $81, period 258 of the model's row): the unblanked band is lores 93..469, periods 186..937, 376 lores, ending 30 periods into the next row. A difference of
  two numbers from one sentence: no assumption about how Denise's counter relates to Agnus's is needed (node0072's "$81/2 - 8.5 = $38" relates register values and holds in
  either; it does not decide it, and the rectangle does not need it decided).
  Cross-checked (B-i), for the ORDER and the WIDTH: node00C8 (sprite data fetched "during a horizontal blanking interval, far to the left of the start of the screen display"), Figure
  6-9 (sprite DMA at about $15..$34), node003F/node00A5, the PAL standard (a line blanking of about 12 us against node004C's 39 blanked clocks = 11.0 us), and node0085's
  arithmetic: unblanked = $36..$E2 (173 clocks) + $00..$0E (15) = 188 clocks = 376 lores, against "horizontal blanking actually limits the displayable video to 368 low resolution
  pixels"; without the 15 clocks after the wrap 346 lores, less than 368 and less than the 352 State of the Art opens. The manual's numbers agree only if the line continues past the wrap.
[SOURCED] node006F: "A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low resolution pixels around the display window." (A3's source; the MID rung.)
[SOURCED] node0085: 283 displayable PAL lines (VBSTOP $1D); node0063: "With a PAL system, the beam produces 312 lines, of which 256 are normally visible."
[SOURCED, quoted, no longer a coincidence with an AHRM edge] the RKRM's 362 (R0461's verbatim quote): revision 1 recorded that 108..470 is 362 wide; with the band read in its own
  frame the AHRM's edge is 93, and the 362 meets nothing in the AHRM. It was the width of W-c, his D1 a, superseded by his D1' a (not chosen).
[HYPOTHESIS, not a vote (B-iii)] WinUAE's OCS Denise blanking, lores 15..93 in its own counter, is node004C's $0F..$36 doubled less 15: its band 93..469 is node004C's own to the
  half clock. Revision 1 recorded it as dissent from the AHRM: it dissented only from the frame-mixed reading (Gate 2 round 1, B1). vAmiga (HBLANK $12..$23, which vAmiga says
  contradicts "Amiga Intern"'s $0F/$35) remains dissent (B-iv).
[UNSETTLED] whether a real PAL A500 matches the sentence (R-PA-TUBE; the one capture near 108, a YouTube video, is not established as a real Amiga and weighs nothing); the band's
  edges to one colour clock (the 227 / 227.5 reading moves the right edge from 469 to 470). [UNSETTLED, recorded for R0580] the model's Copper-to-picture phase against
  node004C's frame (research.txt 11.3).

Corrects two earlier records, by name. (1) Family A (research.txt 2.6): ADR-0058 D6.5 and A3.D7 say "the horizontal position of blanking in beam coordinates is in no primary source".
Wrong on a fact: node004C states it; the index entry "Horizontal blanking interval, 23" is node004C's page; R0461 read chapter 3 only. (2) This release's own Gate 0/1 (revision 1 of
this draft): "the first unblanked clock is $36, which is the presented rectangle's left edge, lores 108" mixed node004C's frame with the model's; the premise put to him in D1 rested on
it. Fixed, not worked around (A5.D7; research.txt 11).


A5.2 THE DECISIONS (each replaces the quoted text in place, the old text kept as history under "A5:")

A5.D1  D1 is amended: the presented rectangle is the WIDE row, W-a (his D1' answer), lines 44..299. [SOURCED band + DECIDED width]
  Replace A3.D1's first paragraph with: "The presented rectangle is periods 186..969 (lores 93..485, 784 columns) and lines 44..299. The AHRM places horizontal
  blanking, relative to the standard screen, so that the unblanked picture line is periods 186..937 (lores 93..469; node004C, read in its own frame). The machine publishes periods
  0..907 of each row; the rectangle's columns are, in order, periods 186..907 of the row, periods 0..29 of the NEXT row (A5.D2), and, past period 937, black (A5.D3)."
  W-a (his D1' "a: zona del manuale, centrata (Recommended)"): periods 186..969, 784 columns, lores 93..485: the band's left edge; centred on the standard window (its right 16 lores
    lie past the band and are black). DECIDED: the centring.
  NOT CHOSEN, his D1' a: W-b (periods 186..937, 752 columns, lores 93..469: the band exactly; the standard window 8 lores right of its centre); W-c (periods 216..939, 724
    columns, lores 108..470: his D1 a's numbers, 15 lores of the band cut on the left by choice); W-d (none: A3.D1 stands, "come oggi").
  - The border presented each side is 36 / 20 + 16 black lores of the standard window's border. node006F's eight remains
    the MID rung's number and the AHRM's statement about a normal display.

A5.D2  D3 is amended: a presented row is composed from two machine rows. [DECIDED, an architecture change of the sink; the data are SOURCED]
  Replace A3.D3's rule with: "Column c of line v's presented row is the machine's period u = first + c. If u < 908 it is period u of row v; if 908 <= u < 938 it is period u - 908 of
  row v+1; if u >= 938 it is never written (black, A5.D3). A row w in 45..300 writes into the rows of line w-1 the tail columns (its own periods 0..tail-1) and, if w is in 44..299,
  writes line w's head from its own periods first..907. The tail is written once, by the next row: until row v+1 arrives line v's tail holds the buffer's previous content, and if
  row v+1 never arrives it keeps it, as line v+1 itself does. The sink keeps no state between rows."
  - What this answers (Alternative (D)'s third reason, "its right edge crosses the line wrap"; A3.5 kept it): (i) the columns exist - the AHRM's picture line continues past the
    counter's wrap by 15 colour clocks (A5.1), so the next row's first periods ARE the end of this picture line; (ii) no pixel is invented, discarded or resampled: every presented
    column carries a colour the machine published, or black where the AHRM blanks (A5.D3) or the machine published nothing (C-PC1); (iii) the cost D feared (a sink that keeps
    state across rows) is avoided: the rule is keyed on the arriving row's own number. Alternative (D) itself (368 x 283, the whole raster) stays rejected: its vertical half is
    his D2 a; "the beam sweeps a larger area than the face of the screen can display" (node006F) still holds.
  - D3's "There is no column map at all": kept in the sense that matters (one period one column, nothing resampled); the map is now "u = first + c, row v or v+1, or blanked".
  - Scanline determinism (Manifest 4.4), above all: once rows v and v+1 of a field have arrived, line v's columns are a function of those two rows and the geometry only (SPEC VA-3.1;
    T-DET: in-clock and through the presentation log in four batch sizes, byte equality).
  - The flip core: unchanged. In the cut mode (the shipped image) the tail is written at row w's arrival into D, and D changes only at the cut after the marker row (>= 311), so line
    299's tail (row 300) is in D before the cut (SPEC VA-3.2). Outside the cut mode a parity toggle between two window rows leaves one line's previous tail in the shown buffer, in a
    frame already torn there by design (SPEC VA-3.2b). The buffer arithmetic is height-based (SPEC VA-3.4).
  - THE ROW ORIGIN BECOMES A CONTRACT (m-6). The tail relies on the machine's convention that a published row begins at Agnus hpos 0 (am_denise.c:1599-1605) and that its period u is
    the beam at hpos u/4 (p = 2 x hpos, am_denise.c:1647), so that row v+1's periods 0..tail-1 are the end of CRT line v. R0580 inherits that contract: it writes exactly into those
    periods. Register row R-PA-ROW-ORIGIN (A5.6).

A5.D3  C-PA1 is replaced. [DECIDED + SOURCED]
  The six black columns beyond the line (A3.D3, his D1 a at R0550; "nessuna" at the visit) are replaced, on every rung that exceeds the line, by the next row's first periods (6 columns
  on the MID rung, 30 on the WIDE rung). Black remains the rule for (a) columns the machine published nothing for: a short row (C-PC1, ADR-0052; unchanged); and, NEW, (b) columns at
  or past period 938, where node004C's blanking has begun: they are never written and keep the boot clear's black (SPEC VA-2.3b, VA-5.5). (b) is the hardware's black, not an
  invented one. C-PA1's trigger "a PAL line that publishes more than 908 periods" is answered by a different route (the columns exist in the next row).
  - Visible effects, computed from R0550's registers (research.txt 11.5): W-a (his D1' a): Capricorn One's orange panel (97) and logo (105) whole; State of the Art's frame (113)
    whole with 20 lores of border; Workbench 36 lores of blue on the left, 20 on the right. State of the Art's right stroke past lore 454 is R0580's on every row.
  - A visible consequence told in advance (SPEC 7.4 (b)): a Copper colour change in the first clocks of a line shows at the right end of the PREVIOUS picture row (one row out of
    step). That is the AHRM's beam. He judges it ("right_strip_wrong"); Gate 3 counts the rows where it can appear (SPEC VA-9.2).

A5.D4  D4 is amended: the cost, from the board's measured rates, and what a rule-L failure does. [measured rates, computed cost]
  Rates measured on this board: the draw 3.11-3.43 cycles a stored pixel (R0564), the clean 2,083 cycles a line over the field (R0562: 0.472 cycles a byte); the copy's rate is not on
  record (0.10-0.26 cycles a byte, inferred). Added to core 0 every field (SPEC section 2): W-a 247,702-280,309 cycles (0.82-0.93 % of the field's budget, 165-187 us at 1.5 GHz); the MID rung with the tail 12,000-31,500
  (the copy only). Memory: five buffers 8,028,160 B (six asked: 9,633,792); read only up to 6,881,280 B so far.
  - Rule L's accumulating windows are t = 10 and t = 120 on Spooky Town (a run of late fields adds up: lead = deadline - now). The one precedent, R0563, lost t = 10 by 37 ms and
    t = 120 by 7.7 ms for core 0 about 1.5 % slower per field. The shipped image is late in no field at t = 10 (+528, +584 us), and its t = 120 has never been read with the menu closed.
    A rule-L failure on Spooky Town is a REAL POSSIBILITY on the widened row: if the t = 120 point is like the earlier readings (-1.6 to -2.9 ms, menu closed), rule L FAILS (this release can move it by 4.2-4.8 ms against the 5 ms limit). Revision 1's "tens of microseconds against a 2.5-3.1 ms margin" was in the wrong
    units and is withdrawn.
  - A failure RETURNS TO HIM; the session does not tune the code. A failure at t = 120 is NOT ATTRIBUTED (the base's t = 120, menu closed, was never read): ONE base reading, BEFORE any remedy is chosen after an unattributed failure (round 2 MA-1): the image WITHOUT R0579's change, in force when Gate 3 builds (kernel8-r0577-shipped, or R0578's shipped image if it integrated first, rule 4; no build is needed), on the same sitting conditions (Spooky Town >= 150 s, menu closed, the same reader's row 5). It is PROPOSED to him with the failure, never pre-approved, and costs ONE second boot, only in this failure case. Base passes at t = 120: the failure is R0579's cost and the remedies apply. Base fails: it is the base's own condition, no width remedy would be a repair, and the finding returns to him as that. NOT TAKEN (the coordinator's decision): extending R0578's sitting S5 to read the base in its Spooky Town leg; R0578's plan is ratified and its rule L verdict would then block R0578 on a pre-existing condition. The remedies, each with what it recovers: (1) the MID rung with the tail (recovers 157-166 us, 8-21 us remain; this IS his option d of D1', so also a change of his D1'); (2) a narrower WIDE row
    (W-a -> W-c, 71-74 us: 105,796-110,711 cycles; a change of his D1', so also a return to him); (3) R2, a second copy range (5-14 us); (4) W-a -> W-b (21 us; likewise his D1'). R-CLEAN-CORE2 (parked, its own release) would recover more than this release adds.
  - The replicas rule stands: the two R-PO replicas present the same rectangle by the same helpers, proved by a byte-equality test of the three sinks over a full field (SPEC
    T-REPLICA); a replica presenting another rectangle yields a VOID reading.
  - The copy range: (R1, taken) one range (0, 908) over 257 lines, inside ADR-0072 A1's one-range contract; (R2, not taken, remedy 3) two ranges per row, [first, 908) and [0, tail)
    over 257 rows: 386,528 B against 466,712, an ADR-0072 A1 contract amendment on the machine side.

A5.D5  A3.D5's grant rule is amended: the ladder has three rungs. [DECIDED; promised to him at Q1: "oggi tornerebbe al solo schermo normale: lo cambiamo, e il cambio te lo porto da ratificare"]
  The framebuffer is requested at 784 x 512 with 3,072 virtual rows. In the flip-core images only (this AMENDS ADR-0084 D3.8's table by inserting a row ahead of A3.D5's two, an
  amendment of a ratified table, ratified by his "A5: ..."):
    the WIDE request refused in both mailbox shapes, or granted with fewer than five buffers (a readback of 0 included)  -> 672 x 512, 3,072 rows (today's rectangle)   [NEW]
    the 672 request refused, or granted below five                                                                     -> 640 x 512, 3,072 rows                 [A3.D5's rows, one rung down]
    the 640 x 512, 3,072-row request refused in both shapes                                                            -> 640 x 512, 1,024 rows                 [ADR-0084 D3.8 row 1, unchanged]
    the 640 x 512, 3,072-row request granted below five                                                                -> none: the flip core is not started    [ADR-0084 D3.8 row 2, unchanged]
  At most FOUR requests per boot. A grant's width decides the rectangle: >= C_W the WIDE one (a wider grant leaves its extra columns unwritten, black, and the boot line says so),
  >= 672 the MID one (no second request), below 672 the standard window; a zero readback takes the width of the request just made. The first cause is never overwritten; the second is
  recorded beside it. The boot line, "[R0579] presented area:", says which rectangle is presented AND the granted width and pitch, from the grant, in every form (SPEC VA-6.2).
  - Non-flip images (the R-PO stage and bench images; not sat here) request the WIDE rectangle once, as A3 did for 672: a refusal there is an init failure where 672 might have been
    granted (m-9). Stated; R-PA-FW carries it.
  - Why the old rectangle in the middle: his D1 asked it ("l'immagine torna da sola al quadro di oggi"). The alternative (WIDE -> 640) would present LESS than the release ships today.
  - Nothing in the flip core, the cut, the worker or the calibration image changes (N = min(5, granted rows / 512)). R-PA-REGRANT widens to up to three reallocations.

A5.D6  D6.2 is amended: the horizontal residual, restated. [DECIDED]
  Horizontal: closed at R0579's freeze for every window the acceptance set opens that lies within the WIDE rectangle, PROVIDED THE SITTING READS IT. W-a (his D1' a): Capricorn One's
  orange scene whole on the left, State of the Art's frame whole, Workbench 1.3. State of the Art's last word's pixels past lore 454 are R0580's, not a clip of this rectangle. The trigger stays: "a program in scope that opens a window wider or
  shifted relative to the rectangle, or Francesco seeing content cut off". Vertical: A5.6 (R-PA-VERT).

A5.D7  D6.5 and A3.D7 are corrected. [SOURCED]
  Replace the sentence "What also stays unsourced is where horizontal blanking falls in beam coordinates, and so which part of the 336 lores presented was visible on a real tube
  (R-PA-TUBE)." with: "Horizontal blanking falls in colour clocks $0F..$35 of the line (AHRM node004C, cross-checked for its order and width by node00C8, Figure 6-9, node0085 and the
  PAL standard): after the counter's wrap. The same sentence places the standard screen at $48, so the unblanked picture line runs from 36 lores before the standard window to 20
  lores after it: lores 93..469 relative to the picture (periods 186..937), to about one colour clock. What stays unsourced: whether a PAL A500 face or any given monitor showed that
  strip (R-PA-TUBE)." The D6.5 sentence "the horizontal position of blanking in beam coordinates is in no primary source" is struck and replaced by this one, the old text kept as
  history. (Revision 1 of this decision said "the first unblanked clock is $36, which is the presented rectangle's left edge, lores 108": that mixed two frames and is NOT
  carried into ratified text, B1.)

A5.D8  ADR-0072 A1.D3 (the copy range) is amended by annotation. [DECIDED]
  "The declared range is (lines 44..300, periods 0..907) on the WIDE and MID rungs (257 lines: the sink reads periods [first, 908) of rows 44..299 and [0, tail) of rows 45..300) and
  (44..299, 258..897) on the standard rung." One contiguous range per row, inside the contract (first + periods <= 912).

A5.D9  ADR-0086 A5 (the menu frame) is annotated, not amended. [his numbers unchanged]
  The panel keeps its numbers (640 x 272, TOP 120, 78 columns) and its rule, centred in the presented width: px0 = (cols - 640) / 2 = 72 (WIDE), 16, 0. On every rung
  it covers exactly the standard window's columns. It never
  meets the tail or the black columns (asserted: px0 + 640 <= head columns on each rung).

A5.D10 R-WINDOW-COUPLING fires; its check is re-pointed. [DECIDED, mechanical]
  fb_on_line's reads change (the colour[] index forms, the guards, the declared lines); tests/check_component_observation.sh R17 (e) is amended in the same commit (SPEC section 4).


### A5.3 — WHAT IS SOURCED AND WHAT IS DECIDED

SOURCED: the unblanked band relative to the picture, lores 93..469 (node004C in its own frame; one clock); that the picture line continues past the wrap (node004C, node0085's arithmetic,
node00C8, Figure 6-9, the PAL standard); the black of the columns past period 937 (node004C's blanking); node006F's eight (MID); 256 lines normally visible and 283 displayable
(node0063, node0085).
DECIDED (his words): the WIDE row (D1' "a: zona del manuale, centrata (Recommended)"); 256 lines (D2 a "a: restano 256 (Recommended)"); the RP2040 image not delivered (P "a: non adesso (Recommended)"). DECIDED (this release's technical choices, said so): the composition by two rows with the tail written once by
the next row (T4); the copy range R1; the ladder's middle rung; the panel's existing centring formula; the tag "[R0579]"; the granted width and pitch on the boot line.
HYPOTHESIS: WinUAE's band (agrees, not a vote); vAmiga's 72 (dissent).
UNSETTLED: R-PA-TUBE; the band's edges to one clock; the firmware's grant above 6.88 MB (U-FW; the first boot reads it); rule L at the new cost (the sitting reads it; a real
possibility of failure, A5.D4); the one-row notch of A5.D3 on a title with a Copper bar; the model's Copper-to-picture phase (R0580's Gate 0).


A5.4 ALTERNATIVES CONSIDERED (research.txt 11.5's lettering; his answers in brackets)

- W-d today (672): NOT CHOSEN (his D1' a). Keeps what he saw; no cost.
- W-a the band, centred (784, black past the band): CHOSEN (his D1' "a: zona del manuale, centrata (Recommended)"). Shows the manual's whole band with the standard window where it is today; costs the most (A5.D4).
- W-b the band exactly (752): NOT CHOSEN (his D1' a). The same content as W-a for about 21 us a field less and 0.33 MB less; the standard window 8 lores right of centre.
- W-c his D1 a (724, 108..470): NOT CHOSEN (his D1' a). Centred; cheapest of the three; cuts 15 lores of the manual's band on the left by choice.
- Revision 1's F2 (752 as 108..484): withdrawn (frame-mixed; B1).
- F3 minimal (today's rectangle, only C-PA1 replaced): it is the MID rung, delivered as the fall-back and remedy (1) of A5.D4.
- F4/F5 (lines 29..311; 368 x 283): rejected by his D2 a; recorded with R-PA-VERT.
- F6 a switch on the SD card: rejected by ADR-0058 Alternative (H) and A3.5 ("a switch is not a decision"). Not offered again in D1'.
- THE TAIL (technical, ours): (T4, TAKEN in revision 2) the tail written only by the next row; no eager black; stateless; the absent-row case leaves one line's tail in the same
  pre-existing class as the absent row itself; saves 16,384 stores a field (34-37 us at the measured rate) against T1. (T1, revision 1's rule, now rejected) eager black then
  overwrite: stateless too; its only gain, a black rather than stale tail when the next row never arrives, is in a case where the next line is stale anyway. Under Manifest 7.3 v2.x
  Performance ranks above Maintainability and both are deterministic, so the ground for choosing between them is Architectural Correctness (both have no cross-row state) and then
  Performance: T4. (Revision 1 cited "determinism above all, then fidelity, then performance" to reject T2 below; T2 and T4 are both deterministic; the real ground against T2 is
  Architectural Correctness, m-4.) (T2) lazy with a pending-row word: rejected - a state word crossing rows, a reset path and a cut path to prove, for nothing T4 does not give.
  (T3) delay each line's whole write by one row from a sink-held copy: rejected (a 692-period copy a row and a state word).
- THE PAD (technical, ours): (P1, taken) columns past period 937 never written, black from the boot clear; (P2) written black every field: +16,384 stores a field on W-a for the same
  pixels; rejected on Performance. (P3) present them as the machine publishes them (border colour): rejected on fidelity - the manual says they are blanked.
- Compose the tail from a field published in the Display Representation (ADR-0058 Alternative (I)): rejected again; it changes src/machine and the sink contract (6.5).
- The ladder: (L-a, taken) WIDE -> 672 -> 640 -> 640 x 1,024; (L-b) WIDE -> 640 (A3.D5 unchanged): rejected by his D1 text; (L-c) keep WIDE with four buffers: not taken (ADR-0084's
  maths is for five).
- The panel on W-b (moot: W-b was not chosen; on W-a the existing formula covers the standard window's columns): (taken) the existing formula, centred on the TV; (alternative) px0 = the left margin, over the standard window: an edit of fb_on_line_panel's logic and of
  ADR-0086's "centred" for one row of D1'; not taken.


### A5.5 — CONSEQUENCES

- Memory: five buffers of the WIDE row (A5.D4); the firmware has been read only up to 6.88 MB. The ladder answers every outcome; the first boot line reads it, with the granted width
  and pitch (a wider grant, a padded pitch, a narrower grant are all printed and read, SPEC 7.1 row 4b).
- Core 0's cost: A5.D4. Rule L on Spooky Town is a hard row at the sitting; a failure returns to him with its remedies.
- Identity: the machine, the Reference, the goldens and the host Oracle byte-identical; the board Oracle's compared quantity unaffected by construction (the hash is fb_on_line's first
  statement). Object-level identity is not image-level under -flto: check_cck_structure.sh is the image-level property and its verdict is reported with every delivered image (SPEC
  VA-10.3). Every image that links am_fb_rpi4.c changes; the RP2040 image is built but not delivered, his P a (rollback order unchanged: kernel8-r0577-shipped, then
  kernel8-r0575-shipped).
- The menu: unchanged in size; centred in the presented width (A5.D9).
- A5 makes the next release's pixels visible and fixes what it inherits: R0580 (the machine's window past the wrap) writes into periods 0..29 of the next row, which the tail presents;
  the meaning of a row's first periods as the previous CRT line's end is now a contract R0580 inherits (A5.D2; R-PA-ROW-ORIGIN).


A5.6 REGISTER (owner Platform Output; "the next release that edits the presented area (this ADR)")

He decides each at ratification (point 4):
- R-PA-VERT: the trigger FIRED on 2026-12-03 and he DECIDED on 2026-12-04: D2 a, "restano 256". Recommendation: recorded as decided and KEPT OPEN with a restated trigger ("his word
  again, or a title judged cut at the top or bottom once he has seen the wider picture, or a source that gives the lines a PAL A500 tube showed"); closing it is open to him. Reopening
  would need U3, the probe boot, ADR-0084's four-buffer decision and ADR-0086 A5's pins.
- R-PA-TUBE: STAYS OPEN, restated: "the presented rectangle is W-a, 784 columns (lores 93..485), against the AHRM's unblanked band lores 93..469 relative to the picture (node004C in its own frame, one
  clock); whether a PAL A500 face or a given monitor showed that band is unsourced". Trigger: a hardware capture or a source that gives the visible area of a PAL A500 with a 1084S.
- C-PA1: REPLACED (A5.D3); closes at the freeze if the sitting's right_strip_wrong reads no. New C-PA2 carries the convention.
- NEW C-PA2: "the presented line's last columns are the NEXT row's first periods (to period 937), so a Copper colour change in the first clocks of a line shows one row out of step at the
  right of the previous row; the convention follows the AHRM's beam". Trigger: Francesco judging it wrong, or a title whose first-clock changes look broken.
- NEW R-PA-ROW-ORIGIN (m-6, No Hidden Coupling, Manifest 16.3): "the HAL's tail rule depends on the machine's row origin (a published row begins at Agnus hpos 0, am_denise.c:1599-1605)
  and period frame (period u = beam at hpos u/4); R0580 writes into exactly those periods". Trigger: a release that changes where a published row begins, the periods a PAL row
  publishes, or what periods 0..tail-1 carry. Its check: R17 (e) (R-WINDOW-COUPLING) plus a host test that a row's period 0 is published at hpos 0 (Gate 3 names it).
- R-PA-FW: fires at the WIDE width; the row's text restates "at 784 x 512 with 3,072 rows asked" and gains "or a non-flip image's init failing at the wide request" (A5.D5).
- R-PA-REGRANT: may fire; read from the boot line.
- R-WINDOW-COUPLING: fires (A5.D10).
- R-ROW-ALIGN: does not fire.
- NEW (his P a, decided): R-PA-PICO-LAG "for one release the RP2040 image (kernel8-r0575-shipped) presents A3's rectangle while the USB image presents A5's"; closes at R0580's
  sitting, where the RP2040 image is rebuilt and booted with rule L on Spooky Town (HANDOFF, SPEC VA-10.5). Closing path that does not depend on R0580 alone (round 2 m-6c): if R0580 is held or abandoned, the trigger passes to the next release that delivers images. The R0579-only Pico build is KEPT (bytes, sha256 in r0579_images.txt; check_cck_structure.sh run on it on the PC) to split a Pico rule-L failure at R0580; the MA-1 rule applies to it (kernel8-r0575-shipped's t = 120, menu closed, is unread). The handoff is docs/gate2/handoff_to_r0580.txt and, at his ratification, SIMD_PATHS_MILESTONE_STATE.md and a dated note in R0580's Release Document (m-6b).
- R0580's own rows are proposed by R0580's Gate 0/1; research.txt 11.3 (the Copper-to-picture phase) is handed to it as a reading item.


A5.7 ANNOTATIONS TO APPLY AT GATE 3 (each a dated in-place note, not a re-decision)

| where | the annotation |
|---|---|
| ADR-0058 Status line and the Amends header | A5 (R0579), RATIFIED <date> with his words: D1 (D1'), D3 (rule), D4, D6.1 (by reference), D6.2, D6.5, D6.6, D6.8, D7, Alternative (D), Consequences, Future implications; A3.D3, A3.D4, A3.D5, A3.D6, A3.D7 |
| ADR-0058 D1, D3, D4, D6.2, D6.5, A3.D7 | in-place notes "R0579 (A5): replaced by A5.D1/D2/D4/D6/D7"; the old text kept |
| ADR-0058 D6.6 (the figures 1418 x 1080 etc.) | "R0579 (A5): 784 x 512 becomes about 1,654 x 1,080; the scaler, the kernel and the unevenness are A4.D3's" |
| ADR-0058 D7 and A3.D11 (placement) | "R0579 (A5): columns are periods 186..907 of the row, then periods 0..29 of the NEXT row, then black past period 937" |
| ADR-0058 Alternative (D) | "R0579 (A5): the third reason is answered, A5.D2; the first reason's position is now sourced (node004C, in its own frame)" |
| ADR-0044 D5 (the sink's geometry; "the field's lines to rows", 0044:189-231) | "R0579 (ADR-0058 A5): the sink's rectangle is periods 186..969 x lines 44..299; the arrival of row w now also writes into the rows of line w-1 (the tail): a sink write keyed on one line lands in another's rows" (m-5) |
| ADR-0052 D2, A1.1, A1.2, A1.6 | "R0579 (A5): the width is 784; the per-field clean <bytes>; the init clear covers all granted buffers and is what keeps the columns past period 937 black" |
| ADR-0072 A1.D3 | A5.D8's text |
| ADR-0081 D8.3 | unchanged (H and W declare no window): noted |
| ADR-0084 (annotation A-3, D3.8's table, D4.1) | "R0579 (A5): the request is 784 x 512 with 3,072 rows; D3.8's table gains A5.D5's first row; at most four requests; N = min(5, granted rows / 512) unchanged" |
| ADR-0084 D6.4 (the mix counter) | "R0579 (A5): the arrival with vpos 300 now writes into D (line 299's tail) and is counted when the rung has a tail" (m-5) |
| ADR-0086 A5 | A5.D9's text |
| ADR-0086 D4.1 (the five ranges of a panel row) | "R0579 (A5): a panel row of the picture now has a sixth range, the tail from the next row (and the unwritten black past period 937); the panel never meets either" (m-5) |
| ADR-0085 / the Oracle texts | none (the machine is untouched) |
| SIMD_PATHS_MILESTONE_STATE.md register | A5.6; and at his ratification (m-6b) R-PA-PICO-LAG with its closing path, the handoff (docs/gate2/handoff_to_r0580.txt) and the base-reading rule (MA-1), so that R0580's Gate 1 reads them; a dated note in R0580's Release Document (the coordinator) |
| CLAUDE.md item 1 | at the freeze: the shipped image's name and sha256; the rollback order |


A5.8 WHAT HE RATIFIES (Manifest 6.3; silence is not consent; the line is "R0579 A5: ratifico" with his answers to the points below)

0. ANSWERED 2026-12-04 (docs/gate2/risposte.md): D1' "a: zona del manuale, centrata (Recommended)" and P "a: non adesso (Recommended)".
1. The rectangle: W-a, 784 columns, lores 93..485, lines 44..299 (A5.D1), against the AHRM's band lores 93..469 read in its own frame (one clock); the correction that the earlier 108 was a frame-mixed
   reading.
2. The composition rule: a presented row's columns past period 907 are the next machine row's first 30 periods, written once by that row (T4), and black past period 937 where the
   manual blanks; C-PA1 replaced; the answer to Alternative (D)'s third reason; the visible one-row notch of a Copper colour change (C-PA2).
3. The ladder: WIDE -> 672 -> 640 -> 640 x 1,024, at most four requests, a grant read from its width and printed with its pitch (A5.D5): the change he was promised at Q1 and an
   amendment of ADR-0084 D3.8's table.
4. The register: R-PA-VERT kept open with its new trigger, or closed; R-PA-TUBE restated; C-PA2 and R-PA-ROW-ORIGIN new; R-PA-PICO-LAG new (his P a).
5. The correction of D6.5 / A3.D7 in its corrected form (A5.D7).
6. The sitting (SPEC 7; docs/gate1/sitting_plan.txt): one boot, the reading rule, the failure modes.
7. The cost on core 0 and what follows a rule-L failure (A5.D4): a real possibility on every widened row; if the t = 120 point is like the earlier readings, rule L fails; a failure at t = 120 cannot be attributed from one capture, so ONE base reading (a second boot, only then, his decision) precedes any remedy; it returns to him; the remedies with what each recovers: 672 with the tail (his option d) 157-166 us, 8-21 us remain; 724 columns 71-74 us; a second copy range 5-14 us; 752 columns 21 us.
8. The RP2040 image: his P a, applied: built, not delivered in R0579; rebuilt and booted with rule L at R0580 (the handoff, VA-10.5; R-PA-PICO-LAG), with the R0579-only build kept and a closing path if R0580 is held.


## Amendment A6 (R0581) — The presented lines are widened to every line the machine sends, lines 29..312, centred in a 784 x 572 frame; the grant ladder gains a height rung; config.txt gains one line

**Status: RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), revision 3.** His words, verbatim: *"a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"* (on `releases/R0581_Full_Height/docs/gate2/domanda_ratifica.md`; recorded in `releases/R0581_Full_Height/docs/gate2/risposte_ratifica.md`), which ratified this text (points 1-10 of A6.8, the menu's number 150 included), `specs/full_height.txt` revision 3, the clean line's amendment of ADR-0052 and ADR-0084 D4.7, and the sitting plan revision 3; Q-1 (b): a lightening round of core 0's draw inside R0581 at identical pixels is authorised in advance if rule L fails (arm64's advanced instructions admitted; the graphics accelerator, R-CLEAN-CORE2 and the second copy excluded); Q-2: the -DAMINDS_USB_HOST=OFF recipe keeps compiling (no P image). Placed 2026-12-06 at R0581's Gate 3 from `releases/R0581_Full_Height/docs/gate1/adr_0058_a6.txt` (revision 3), converted mechanically (its separator lines dropped, its section titles made headings, its PROPOSED status replaced by this one); IMPLEMENTED on the host at Gate 3; NOT frozen.

Model in force: Sonnet 5.5 (claude-sonnet-5-5), Gate 1. No fallback observed. .claude/settings.json carries no model pin. Release R0581 (releases/R0581_Full_Height/). Specification: specs/full_height.txt revision 3 (cited "SPEC FH-n.m").

MARKS (Manifest 7.2: no magic). Every statement is one of:
  [SOURCED]    read in place in the Authorized Technical Ground Truth (the AHRM at /home/francesco/ahrm_adcd21/txt, Manifest 4.3.1) and quoted, or computed from it or from the model's constants.
  [DECIDED]    Francesco's decision (verbatim words quoted) or a technical choice of this release, said so; not a statement about the original machine.
  [OBSERVED]   read on this board in a capture (probe A and B, docs/gate0/reading_probe.txt; the 96 earlier flip-core captures); hypothesis-grade for the firmware's RULE, exact for the numbers read.
  [HYPOTHESIS] hypothesis-grade (emulator source, a forum post): never decides what a primary source states.
  [UNSETTLED]  no admitted source settles it; stated, not decided.

Francesco's words this amendment applies, verbatim (docs/gate0/parole_apertura.md, risposte.md; 2026-12-05 and 2026-12-06):
  opening  "Voglio 283 righe, tutto quello che Amiga puo' mandare"
  0 a      "a: 284, tutto quello che manda (Recommended)"                      the lines 29..312
  1 a      "a: centrate, come in larghezza (Recommended)"                       572 rows, the standard screen centred, two black lines at the bottom
  2 a      "a: si', prima un avvio di prova (Recommended)"                      the probe boot (done; reading_probe.txt)
  3 a      "a: resta 256 righe, la domanda torna a me (Recommended)"            four buffers: the picture stays 256 lines, the question returns to him
  config   "a: si', metti la riga (Recommended)"                                max_framebuffer_height=1500 in the shipped config.txt
  Pico     "OK annulliamo la seduta PIco"; "c: non mi serve piu' il Pico"       no P (RP2040) image from now on; kernel8-r0580-p-shipped is the last
His opening words of 2026-12-03 (R0579): "Io a video vedo molto meno di quanto mostra Amiberry o un A500 reale." His D2 of R0579 ("a: restano 256 (Recommended)") is superseded by 0 a for the vertical extent.


### A6.0 — WHAT THIS CHANGES, IN ONE PARAGRAPH

A5 presented lines 44..299 (256 lines, 512 rows). A6 presents LINES 29..312 (284 lines), the lines the AHRM calls displayable after "Vertical Blank Stop $1D (29)" up to the last line of the model's long field (313 lines, R0565),
in a frame of 572 rows: 284 lines x 2 rows, plus two black lines (four rows) at the bottom, so that the standard window (lines 44..299) stays centred (30 rows above, 30 below). The columns are A5's, unchanged (784, periods
186..969). The last line of the field (312) has no next row in its field, so its tail (30 columns) and pad (32) are black. The grant ladder gains a rung at the top (784 x 572, then A5's three, then ADR-0084 D3.8's re-request): when
the firmware grants only four buffers at 572 rows - which an image booted with an old config.txt gets - the picture stays today's 256 lines with five buffers and the boot line says so (his 3 a). The shipped config.txt gains
"max_framebuffer_height=1500", which the probe boot read to move the firmware's cap on virtual rows from 2,560 to 3,000, giving five buffers of 572 rows. The F12 menu's top moves from 120 to 150 on the tall frame (the same Amiga
lines, 104..239). Nothing in src/machine, include/, reference/, golden/, tools/refexport, tools/oracle changes. The Frozen Reference is not corrected. No P image is built.


### A6.1 — THE SOURCES (Manifest 6.4), read in place

[SOURCED] node0085, "Maximum Display Window Size": "No data can be displayed in the vertical blanking area. The following table shows the allowable vertical display area." PAL: "Vertical Blank Start 0", "Vertical Blank Stop $1D (29)";
  "Displayable lines of screen video": Normal 283, Interlaced 567 "=625-(29*2)". The FIRST displayable line is 29.
[SOURCED] node004D: "In NTSC, the fields are 262, then 263 lines and in PAL, 312, then 313 lines"; node015F (VPOSR V8: "Allows PAL line counts (313) to appear"); node0053 ("the end of the display ... (226,312) PAL"): the long field's last
  line is 312.
[SOURCED, the MODEL's field] ADR-0040 Amendment A1 (R0565, RATIFIED 2026-11-22, his Q3 a): "after Kickstart 1.3's write at field 105 every non-interlaced field is long, 313 lines" (am_timing.c:203-210). So the displayable lines are
  29..312 = 284 in a long field, 29..311 = 283 in a short one; interlaced, the fields alternate: 284 + 283 = node0085's 567. REVISION 2 (MA-4): node0085's "283" is the NORMAL (short, 312-line) field's lines 29..311, as ADR-0040 A1 weighed it ("node004D's 312 and Table 3-13's 283 describe the normal, short field", 0040:687-690), and 567 = 283 + 284 follows from the two fields; the reading "the manual's halving of 567" is WITHDRAWN (it contradicted that recorded weighing; no new evidence reopens it). Line 312 is presented because the MODEL sends it (G1 + the convention G2, his Q3 a), NOT because node0085 names it: node0085's lines end at 311. node005C ("PAL has 312 lines normally and 625 in interlaced mode") and node004D's "312, then 313" are dissent from the model's 313-line field, resolved by ADR-0040 A1 (docs/gate2/research_addendum_r2.txt). A release that re-decides G2 makes line 312 stop arriving (R-PA-VERT trigger, A6.6).
  REVISION OF AN EARLIER READING, by name: Gate 0's revision 1 read include/aminds/am_timing.h:176-186 ("the normal frame IS the short field") and wrote 283; that header text is stale (R0565 re-decided C-IL3). Fixed, not worked around:
  the numbers here cite am_timing.c, not the header; the header is a comment-only chore outside this release (SPEC FH-11.1).
[SOURCED] node004C (R0579 A5.1, unchanged): the unblanked line continues past the counter's wrap; the picture line ends 30 periods into the next row (period 938).
[SOURCED] node0071 and node0084 (VSTOP and its MSB): a display window may close at or past line 312; one open to the field's end is legal (what State of the Art and Capricorn One write).
[OBSERVED] the grant (probe A, B; docs/gate0/reading_probe.txt, research 5): 784 x 572 with 3,432 virtual rows asked: virt_h = 2,560 without the config line (four buffers); virt_h = 3,000 = 2 x max_framebuffer_height with
  "max_framebuffer_height=1500" (five buffers; offsets 0..2,288 echoed exactly; 2,860 rows asked were granted whole); 784 x 512 with 3,072 rows asked: 2,560 (five buffers), as the 96 flip-core captures.
[HYPOTHESIS] the firmware's rule "the virtual height is capped at 2 x max_framebuffer_height" is a 2017 statement by a Raspberry Pi forum engineer (Pi 1-3 firmware), observed here on firmware fw-2026-10-06 only; Raspberry
  Pi's own legacy options page lists the option without a default. R-PA-FW-CAP carries it.
[UNSETTLED] whether a PAL A500 face showed lines 29..312 (R-PA-TUBE; node006F: "part of the display may not be visible"); at which horizontal position vertical blanking begins (the last line's tail, A6.D2).


### A6.2 — THE DECISIONS (each replaces or annotates the quoted text in place, the old text kept as history under "A6:")

A6.D1  D1 is amended: the presented rectangle is the TALL frame, lines 29..312 and two black lines, 784 x 572. [SOURCED lines + DECIDED centring]
  Replace A5.D1's "lines 44..299" with: "The presented rectangle is periods 186..969 (lores 93..485, 784 columns) and lines 29..312 (284 lines), in a frame of 572 rows: line v is the framebuffer rows 2 (v - 29) and 2 (v - 29) + 1
  (LACE clear), or the one row 2 (v - 29) + parity (LACE set, A2.D1). The four rows 568..571 are the lines the field does not have (313 and 314) and are black: they keep the standard window (lines 44..299, rows 30..541) centred."
  DECIDED (his 0 a, 1 a). The two black lines are the vertical analogue of A5's black pad: black where the hardware has no signal, so that the standard screen stays centred. The standard window is NOT centred in 29..312 (15 lines
  above, 13 below): the centring is by the frame, as in width.
  - NOT CHOSEN (his 1 a): V-b, 568 rows, "le 284 righe esatte": the standard window one line below centre, the menu's top 148, the last line black in alternate interlaced fields (his Q1 b). 566 rows (lines 29..311, node0085's literal 283)
    was never offered: it would cut line 312, on which State of the Art draws (research 9.3), against "tutto quello che Amiga puo' mandare" (his 0 a chose 284 over 283).
  - 256 lines (his R0579 D2 a) remain the ladder's fall-back (A6.D5).

A6.D2  D3 and A5.D2 are amended: a presented row's rule keeps A5's composition; the field's last line has no tail. [DECIDED, an engineers' choice on SOURCED data, told to him]
  Add to A5.D2: "A row w with w in 30..312 writes line w-1's tail and, with w in 29..312, line w's head. A row with vpos < 29 writes nothing. A row past the frame's last line writes nothing. The last line of the field (312 in
  a long field, 311 in a short one) has no next row in its field, so its tail columns (722..751, periods 908..937) are never written and, with the pad (752..783), the right end of that line is black."
  - Why not take the next field's row 0: it arrives after the flip core's cut and would be written into a buffer the cut has closed (ADR-0084 D4.3, D6.1, invariants M1/M5) and would make line 312's tail a function of the NEXT field
    (Manifest 4.4); and the beam there is in node0085's vertical blanking. R0580 writes that continuation (its den_vprev rule); it is produced and not presented.
  - The honest limit [UNSETTLED]: where horizontal blanking is entered during vertical blanking is in no source; if after the wrap, hardware would show up to 15 colour clocks of that line's end. He is told the right end of the
    last line is black on every title.
  - REVISION 2 (MA-3): the old bullet here said a SHORT field's line 311 tail and line 312 rows "keep the buffer's previous content". WITHDRAWN: that showed an EARLIER field's (after a reset, an earlier program's) pixels, against C-PC1 and node0085's "no data in vertical blanking". A short non-interlaced field occurs in the first 105 fields of a boot AND AFTER EVERY RESET (am_machine.c:275, am_timing.c:211), and every second field interlaced. THE RULE NOW (SPEC FH-2.3b, REVISION 3 / MA-R2-1: replaces revision 2's parity-keyed rule, wrong for the first field after every keyboard reset, which starts "long" and ends short): on the TALL frame only, at the arrival of vpos 311, IN EVERY FIELD, the sink writes BLACK line 311's columns 722..751 and line 312's head columns 0..721 (rows 564..567 progressive; row 564 + parity's tail and row 566 + parity's head, woven); row 312, when it arrives, overwrites them. Stateless, keyed on vpos alone; 1,504 stores in every progressive field (3.1-3.4 us), which is paid in the long fields rule L is read over.
  - REVISION 2 (m-6): U3 (where vertical blanking begins and ends horizontally) is recorded at BOTH edges: line 312's end below and line 28's end above line 29. Line 312's black tail rests on the cut and determinism (sufficient alone), not on a frame argument.
  - The sink keeps NO state between rows, still; the rule is keyed on the arriving row's own vpos. Scanline determinism (Manifest 4.4): once rows v and v+1 have arrived, line v's columns are a function of those rows, the parity and the
    geometry (SPEC FH-3.1). The cut follows the marker row, and a row's on_frame follows its on_line (am_bus.c:1984-1987): every row 29..312 is in D before the cut (SPEC FH-3.2).

A6.D3  A5.D3 is annotated: black where the manual blanks, in three places now. [DECIDED + SOURCED]
  Black remains the rule for (a) a short row's missing columns (C-PC1), (b) columns at or past period 938 (the pad, A5.D3), and, NEW, (c) rows 568..571 and the right end of the field's last line, and (d) REVISION 2 (MA-3) a SHORT field's lines 311 tail and 312 head (A6.D1, A6.D2). C-PA2 (the
  one-row notch of a Copper colour change at the line's end) and the new C-PA3, C-PA4 carry the conventions (A6.6).

A6.D4  D4 is amended: the cost, from the board's measured rates, and what a rule-L failure does. [measured rates, computed cost]
  [Annotated by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.] (A-4.6 row 14) The per-field clean's range (rows 0..567 x pitch on the tall frame, height x pitch on the 512 frames) is carried by ctl.clean_len to core 2, which cleans it in the flip-core images; T-TCLEAN reads core 2's range.
  The rates are A5.D4's. Added to core 0 every field (SPEC section 2): stores +42,052 (427,076), clean +188,160 B, copy +49,032 B: 224,497-245,796 cycles = 0.746-0.817 % of a field's budget = 150-164 us at 1.5 GHz; REVISION 2 (MA-2): AFTER the clean skips the four black rows (below) 218,576-239,875 cycles = 146-160 us, and with FH-2.3b's 1,504 black stores in every field (REVISION 3, MA-R2-1) 223,253-245,034 cycles = 149-163 us (126-140 us if Gate 3 also skips the pad's two cache lines a row).
  - REVISION 2 (MA-2) AMENDS ADR-0052 A1.x and ADR-0084 D4.7 ("height x pitch"): on the TALL frame the per-field clean covers rows 0..567 (568 x pitch), never the black rows 568..571; on the 512 frames it is unchanged; the boot clear still zeroes the whole grant, which keeps the uncleaned rows black and coherent. Behaviour-identical; invariant: every sink store lies inside the cleaned set (SPEC FH-3.5, T-TCLEAN). One decided line, ratified with A6. Memory: a tall
  buffer is 1,793,792 B; five 8,968,960 B; six asked 10,762,752 B; the firmware grants 3,000 rows (9,408,000 B) with the config line.
  - RULE L IS READ AGAINST THE BASE'S OWN WINDOWS (A5's M1, MA-1): the base is R0580's F image, whose Spooky Town windows are on file (r0580_s2_f.log): t = 10 -1,226 us, 43 late; t = 120 -872 us, 51 late; worst of 78 windows -2,507 us
    (t = 350). The one precedent of a presentation cost, R0579 (0.87 %), moved t = 10 by about 3.8 ms; scaled to 0.75-0.82 % that is 3.1-3.8 ms [inferred, one point]: t = 10 would land at -4.3 to -5.0 ms against the -5.0 ms limit.
    A rule-L failure on Spooky Town is a REAL POSSIBILITY; the PC cannot decide it; the sitting does.
  - REVISION 2 (MA-1) CORRECTED: R0579's base was R0578's image (t = 10 +431 us, 0 late; NOT R0577's +528..+584), which read -3,231 us: a shift of 3,662 us for 165-187 us a field. By that ratio 2.9-3.6 ms here (REVISION 3, n-R2-1); from -1,226 us: -4.1 to -4.8 ms; with the spread of the windows (R0580 S1 -> S2 moved t = 10 by +2.0 ms at identical presentation code, but TWO IMAGES: REVISION 3, MA-R2-2: Denise lightened and core 0's loop reshaped by the LTO link, F-R2-8; one image repeated moves 0.06-0.15 ms) the honest band is -2.1 TO -6.8 MS AGAINST -5.0: A FAILURE AT t = 10 IS ABOUT AS LIKELY AS A PASS and the PC cannot narrow it. The earlier "within 0.0-0.7 ms" precision is withdrawn; the t = 120 prediction (-3.9 to -4.7) is withdrawn [no calibration point]. Gate 0's "il lavoro in piu' e' piccolo" understated the risk and the ratification text says so. The base windows are the capture's FIRST leg only; the reader prints the check_cck_structure.sh verdict beside the base lead.
  - REVISION 2 (MA-1, MA-2): WHAT FOLLOWS A FAILURE IS HIS ANSWER TO Q-1 AT RATIFICATION (docs/gate2/domanda_ratifica.txt), not a default: (a) the release returns to him; (b) [RECOMMENDED] he authorises now a lightening pass at the same pixels, as at R0580; (c) R0561 rebased and merged first; (d) the 256-line frame. The session does not tune on its own authority. Remedies that change his answers, with yield: the 256-line frame; a second copy range (6-15 us; an ADR-0072 A1 contract amendment); R-CLEAN-CORE2 (parked, about 560 us; its trigger FIRES on a rule-L failure). Gate 1's "568 rows for 572, 4 us" is DROPPED: the clean skips the black rows for free.
  - The replicas rule stands: the two R-PO replicas present the same frame by the same helpers, proved by a byte-equality test of the three sinks (SPEC T-TREPLICA); a replica presenting another frame yields a VOID reading.

A6.D5  A5.D5's grant rule is amended: the ladder has a height rung and at most five requests. [DECIDED; his 3 a]
  The framebuffer is requested at 784 x 572 with 3,432 virtual rows (6 x 572). In the flip-core images only (this AMENDS ADR-0084 D3.8's table by inserting a row ahead of A5.D5's three):
    the TALL request refused in both mailbox shapes, or granted with fewer than five buffers (a readback of 0 included), or [REVISION 2, MA-5, SHORTH] granted with five buffers but a HEIGHT below 572  -> 784 x 512, 3,072 rows (today's frame)        [NEW; his 3 a]
    then A5.D5's rows, unchanged: 784 x 512 short or refused -> 672 x 512; 672 short or refused -> 640 x 512, 3,072 rows; 640 x 512 refused -> 640 x 512, 1,024 rows (D3.8 row 1); 640 x 512 short -> the flip core is not started (D3.8 row 2).
  At most FIVE requests per boot. The vertical mode is decided by the GRANTED height (572 or more: the tall frame; less: the 512 frame), the horizontal margin by the granted width (A5.D5), each once, never from a request. The boot line
  "[R0581] presented area:" says which frame is presented, the granted width, HEIGHT and pitch, and, when the tall request was not granted, why with the grant's own digits (SPEC FH-6.2; REVISION 2, MA-5: a short-height grant reads "granted height=<h>", the reader's cause GEOMETRY, NOT TALLER).
  - THE CASE HIS 3 a NAMES: four buffers at 572 rows (virt_h 2,560: the firmware's cap without the config line) are an UNDERGRANT; the next request is 784 x 512 with 3,072 rows, granted 2,560 (or 3,000) rows, five buffers: the flip core
    runs (N = 5), the picture is today's 256 lines, the boot line says so, and the question returns to him. The flip core is never left off by the height rung. An image of this release booted with an OLD config.txt is this case.
  - The request's shape, 6 x 572, keeps ADR-0084 D4.1's "six requested" (A-1: the sixth offset is not honoured; N_max 5). The alternative 5 x 572 = 2,860 (probe row P5, granted whole) is recorded and NOT taken: it would amend D4.1's
    ratified request to save 0.44 MB the clamp already limits. [DECIDED, Gate 2 to attack]
  - The four-buffer tall picture (his 3 b / the config question's c, "284 righe con 4 immagini") was NOT chosen: by ADR-0084 D4.1's own model about 3 fields in 8 would be dropped at the cut (36-38 %), a stutter; "5 or 6" stands.
  - Non-flip images (the R-PO stage and bench images; not shipped, not sat) request 784 x 512 once, as A5 did; they have no tall frame.

A6.D6  D6.2 is amended: the vertical residual, restated. [DECIDED]
  Vertical: closed at R0581's freeze for every window the acceptance set opens within lines 29..312, PROVIDED THE SITTING READS IT: State of the Art's bars above line 44 and below line 299 (15 and 13 lines), Capricorn One's first scene's
  lines 34..43 and 300..309, Workbench's border. Lines above 29 are in the AHRM's vertical blanking and are not presentable; lines 313..314 do not exist. The trigger stays: "a program in scope that opens a window above line 29 or
  below line 312 (it cannot be displayed: node0085), or Francesco seeing content cut off". R-PA-VERT (A6.6).

A6.D7  config.txt is amended: one line. [DECIDED: his "a: si', metti la riga (Recommended)"; the rule OBSERVED, hypothesis-grade]
  src/hal/rpi4/config.txt gains "max_framebuffer_height=1500" with its comment (SPEC FH-7.1). The firmware's cap on the virtual height is 2 x that value (probe B: 3,000 granted for 3,432 asked; probe A without the line: 2,560): five
  buffers of 572 rows need 2,860 rows. 1500 is the value the probe read, not a derived minimum (the smallest satisfying 2 x line >= 2,860 is 1,430). It costs at most about 1.4 MB of GPU memory. Every folder delivered by R0581 carries it;
  the ROLLBACK folders keep their config.txt without it (his answer). The rule comes from a 2017 forum post and is read on this firmware only: R-PA-FW-CAP. A scaling_kernel=8-style document gap (R-SCALEK-UNSRC) applies: the option is
  documented by Raspberry Pi without a default, and whether it changes anything else is NOT KNOWN; the sitting reads the picture and firmware_same.

A6.D8  ADR-0072 A1.D3 (the copy range) is amended by annotation. [DECIDED]
  "The declared range is (lines 29..312, periods 0..907) on the tall frame (284 lines: the sink reads periods [first, 908) of rows 29..312 and [0, 30) of rows 30..312; there is no row past 312), (lines 44..300, periods 0..907) on the
  WIDE and MID 512 frames (257 lines), and (44..299, 258..897) on the standard rung." One contiguous range per row, inside the contract (first + periods <= 912; first_line + lines <= 313).

A6.D9  ADR-0086 A5 (the menu frame) is amended: one of his numbers. [HIS TO RATIFY]
  AM_FB_PANEL_TOP, the framebuffer row of the panel's first row, was 120 = (512 - 272) / 2, a literal pin of his number (R0575 A5, ratified 2026-11-29, "a: ratifico, due avvii (Recommended)"). On the TALL frame it is
  (572 - 272) / 2 = 150 (AM_FB_PANEL_TOP_TALL), a literal pin; the panel stays centred and covers EXACTLY the same Amiga lines (104..239: 29 + 75 .. 29 + 210) it covers today (44 + 60 .. 44 + 195). 120 stays for the 512 frame
  (the fall-back). Everything else of A5 (640 x 272, the 78 columns, the 2-pixel border, the 6-pixel margin, the palette, the font) is unchanged; its asserts are re-pointed ("inside the display window" reads the frame's first
  line and lines). The panel shrinks about 10 % on the TV with the picture (about 1,208 x 514 TV pixels, today 1,350 x 574) [computed]. It is "forced by the frame, not a new choice", and still a number he ratified: it returns to him.

A6.D10 R-WINDOW-COUPLING fires; its check is re-pointed. [DECIDED, mechanical]
  fb_on_line's reads change (the first line, the lines, the copy declaration); tests/check_component_observation.sh R17 (e) is amended in the same commit (SPEC section 4).

A6.D11 The scaler. [COMPUTED; premise R-SCALEK-UNSRC]
  At 1080p50 with nearest-neighbour the factor is 1080 / 572 = 1.8881 (A5: 2.1094); 784 columns become about 1,480 of 1,920 panel pixels (A5: 1,654); the standard window's 512 rows occupy 967 TV rows. The factor stays not an integer:
  a framebuffer row or column is 1 or 2 TV pixels (about 11 % of them 1). A4.D3's unevenness statement stands; R-PA-INT2's trigger becomes likelier.


### A6.3 — WHAT IS SOURCED AND WHAT IS DECIDED

SOURCED: the first displayable line 29 (node0085); the field's lines, long 313 / short 312 (node004D, node015F, node0053, R0565's ratified model); the picture line's columns (A5.1); the black where a field has ended (node0085, "No
data can be displayed in the vertical blanking area").
OBSERVED: the grant at 784 x 572 with and without the config line; the 512 control (docs/gate0/reading_probe.txt, probe A and B, 2026-12-06).
DECIDED (his words): 284 lines (0 a); the centring and the two black lines (1 a); the probe boot (2 a); 256 lines at four buffers (3 a); the config line (config a); no Pico image (his c). DECIDED (this release's technical choices, said so):
the last line's tail black; the vertical mode from the granted height; the tall request 6 x 572; the ladder's new row; the copy range (29, 284, 0, 908); the panel's top 150 (his to ratify); the tag "[R0581]" and the height in the line.
HYPOTHESIS: the cap rule (2 x max_framebuffer_height).
UNSETTLED: R-PA-TUBE; line 312's and line 28's horizontal blanking (U3, both edges); rule L at the new cost (A6.D4: about as likely a failure as a pass; REVISION 2: "the short field's stale class" is GONE, FH-2.3b); whether the config line changes anything else.


### A6.4 — ALTERNATIVES CONSIDERED (his answers in brackets)

- 283 lines, 566 rows (lines 29..311): NOT CHOSEN (his 0 a). Cuts the line State of the Art draws on.
- 568 rows exactly (V-b): NOT CHOSEN (his 1 a). A woven picture would have its last row black in alternate fields; the menu's number 148.
- 256 lines (his R0579 D2 a): the ladder's fall-back, and the answer to four buffers (his 3 a).
- Four buffers at 572 rows with a cut drop of about 3 fields in 8: NOT CHOSEN (his 3 a; the config question's c).
- REVISION 2 (MA-2): CLEAN ONLY THE ROWS THAT CHANGE (compare with what D holds): rejected, state across fields (A5.D2, MT34) and a compare as costly as the draw; THE CLEAN RANGE 568 rows: TAKEN (A6.D4, free); the pad's two cache lines: Gate 3's choice.
- THE LAST LINE'S TAIL: (T-last-a, TAKEN) black, never written, no state, determinism intact. (T-last-b) the next field's row 0: rejected - crosses the cut (ADR-0084 M1/M5) and makes a line a function of the next field.
  (T-last-c) a one-row-delayed copy held by the sink: rejected - a state word crossing rows (A5.4's T3).
- THE REQUEST: (R-a, TAKEN) 6 x 572, D4.1's shape; (R-b) 5 x 572: rejected as above; (R-c) 4 x 572: his 3 a / c, no.
- THE VERTICAL MODE: (M-a, TAKEN) from the granted height; (M-b) from the request: rejected - a grant narrower or shorter than the request would present a frame the buffer does not hold (A5.D5's lesson: the margin follows the grant);
  (M-c) a new boot-line flag the sink reads: no, the helpers read the struct.
- THE CONFIG LINE: (C-a, TAKEN) max_framebuffer_height=1500 in the shipped config.txt (his config a); (C-b) not shipping it: the tall frame would never be granted five buffers on any card using the shipped file; (C-c) a larger value:
  nothing needs it, and the probe read 1500.
- THE PANEL: (P-a, TAKEN) centred in the frame, top 150; (P-b) top 120 on the tall frame, i.e. the panel 30 rows higher in the picture and on different Amiga lines (74..209): rejected - it would move the menu's place in the picture
  for no reason.
- A P (RP2040) image: NOT BUILT (his c).


### A6.5 — CONSEQUENCES

- Memory: five tall buffers 8,968,960 B (granted 9,408,000 B); the firmware has been read at 3,000 rows only on probe B and at the tall height never at the sitting: the first boot line reads it.
- Core 0's cost: A6.D4. Rule L on Spooky Town is a hard row at the sitting; a failure follows his answer to Q-1 (REVISION 2), attributable to the IMAGE from the base's windows on file and to cost or reshape from the cck verdict.
- Identity: the machine, the Reference, the goldens and the host Oracle byte-identical; the board Oracle's compared quantity unaffected by construction (the hash is fb_on_line's first statement). Object-level identity is not image-level
  under -flto: check_cck_structure.sh (F image, its R0580 base) is the image-level property, its verdict reported with the image. Every flip-core image linking am_fb_rpi4.c changes; the delivered image is F alone; the H image is built for the
  identity row only. No P image: kernel8-r0580-p-shipped is the last for the Pico (rollback order: kernel8-r0580-shipped, then kernel8-r0579-shipped, kernel8-r0578-shipped, kernel8-r0577-shipped, then the Pico images).
- The menu: same Amiga lines, number 150 on the tall frame, 120 on the fall-back (A6.D9).
- Lines 0..28 and the lines of vertical blanking are produced by the machine and not presented; any defect of the model confined to lines 29..43 and 300..312, invisible to him and to the Oracle alike until now (research 3.4),
  becomes visible: the sitting looks.


### A6.6 — REGISTER (owner Platform Output; "the next release that edits the presented area (this ADR)")

He decides each at ratification (point 5):
- R-PA-VERT: closes at R0581's freeze for windows within lines 29..312 if the sitting PASSES (D6.2's vertical half; R0579 closed the horizontal half). Restated trigger: "a window above line 29 or below line 312 (not displayable: node0085),
  or Francesco seeing content cut off".
- R-PA-TUBE: STAYS OPEN, restated: "the presented rectangle is 784 x 572, lines 29..312 (node0085) with the standard window centred, against what a PAL A500 face or a given monitor showed (node006F: 'part of the display may not be visible');
  unsourced". Trigger unchanged.
- NEW R-PA-FW-CAP: "the firmware caps the virtual framebuffer height at 2 x max_framebuffer_height (a 2017 forum rule, [HYPOTHESIS]; OBSERVED on firmware fw-2026-10-06: virt_h 3,000 with the line at 1500, 2,560 without, at 784 x 572; probe A and B,
  2026-12-06); the shipped config.txt carries the line; five tall buffers need 2,860 rows". Trigger: a firmware change on the card, a boot line whose digits differ from 3,000 / 5 at 572, or a source for the option. Fallback: the 256-line frame
  (A6.D5 does it by itself). The rule may also change other firmware behaviour: not known (A6.D7).
- C-PA1: REPLACED by A5.D3 (the state file still reads "black": its row is updated here and at A5's freeze-note; R0580's freeze did not).
- C-PA2: NOT FOUND in SIMD_PATHS_MILESTONE_STATE.md at this head (grep "C-PA2": no match) although A5.6 proposed it and he ratified A5: ENTERED HERE as a register gap of R0579's freeze: "the presented line's last columns are the NEXT row's first periods
  (to period 937), so a Copper colour change in the first clocks of a line shows one row out of step at the right of the previous row; the convention follows the AHRM's beam". Trigger: Francesco judging it wrong.
- NEW C-PA3 (REVISION 2, MA-3, m-6: true for the short field too, BOTH vertical edges recorded; REVISION 3: the short field's black is written at vpos 311 in every field): "the right end of the field's last line (line 312 in a long field, 311 in a short one: columns 722..783 of 784), and in a short field line 312's rows, are black: no row of its field follows it, and the next field's row 0 is in the AHRM's vertical blanking; the hardware
  may show up to 15 colour clocks (U3)". Trigger: Francesco judging it wrong, or a source for where vertical blanking begins horizontally.
- NEW C-PA4: "the frame's rows 568..571 (the Amiga lines 313 and 314, which a PAL field does not have) are black, to keep the standard window centred (his 1 a)". Trigger: Francesco judging it wrong.
- R-PA-ROW-ORIGIN (A5.6; entered at R0580's freeze): its text gains "and the vertical origin: line 29 is the first presented line and the last presented line is the field's last (vpos 312 long, 311 short)"; it does not fire for R0581
  nothing changes where a row begins or what periods 0..29 carry), and the tail of line 312 is not read from the next field. REVISION 2: trigger gains "a release that re-decides ADR-0040 A1's G2 (line 312's existence)"; REVISION 2 (m-9): cross-referenced with R-PA-FW and R-PA-FW-CAP (the firmware rows).
- R-PA-FW: fires at the tall height; its text restates "at 784 x 572 with 3,432 rows asked, and five buffers with the config line".
- R-PA-REGRANT: may fire; up to five allocations a boot; read from the boot line. REVISION 2 (m-4): it has a first reading: probes A and B made seven allocations of changed sizes in one boot each, all granted consistently (r0581_probe_a.log, _b.log).
- R-PA-INT2: its trigger becomes likelier (A6.D11); told to him, not fired.
- R-WINDOW-COUPLING: fires (A6.D10). R-FLIP-HOLD: does not fire (N = 5). R-FLIP-FIRMWARE: the sitting reads his "firmware unchanged" word. R-ROW-ALIGN: does not fire. R-DM-CALFONT: does not fire (flip_cal.c is annotated only,
  if at all). R-SCALEK-UNSRC: unchanged. R-DN5 (NTSC): unchanged: the new machine refuses NTSC; the numbers here are PAL's (NTSC would be $15 (21), 241 / 483 lines, re-derived by the release that admits it).
- R-RP-IMAGE: CLOSED by his decision (main 2d3cc191); R-PA-PICO-LAG: closed at R0580's freeze. No P row is opened by R0581.
- The stale header include/aminds/am_timing.h:176-186 (R0431's C-IL3 text, re-decided by R0565): a comment-only chore PROPOSED outside this release (SPEC FH-11.1).


### A6.7 — ANNOTATIONS TO APPLY AT GATE 3 (each a dated in-place note, not a re-decision)

| where | the annotation |
|---|---|
| ADR-0058 Status line and the Amends header | A6 (R0581), RATIFIED <date> with his words: D1, D3 (rule), D4, D5 (A5.D5, A3.D5), D6.2, D6.6, D7, Consequences; A5.D1, A5.D2, A5.D5, A5.D8, A5.D9 |
| ADR-0058 D1, D3, D4, D6.2 | in-place notes "R0581 (A6): replaced by A6.D1/D2/D4/D6; lines 29..312, 572 rows"; the old text kept |
| ADR-0058 D6.6 (the figures) | "R0581 (A6): 784 x 572 becomes about 1,480 x 1,080; the scaler, the kernel and the unevenness are A4.D3's" |
| ADR-0058 D7 and A3.D11 / A5 placement | "R0581 (A6): rows are 2 (vpos - 29) (+1 or the parity); rows 568..571 and the last line's columns 722..783 are black" |
| ADR-0058 A3.D6 (no vertical border) | "R0581 (A6): replaced by A6.D1" |
| ADR-0044 D5 (the sink's geometry) | "R0581 (ADR-0058 A6): the sink's rectangle is periods 186..969 x lines 29..312 on the tall frame; the first line comes from the frame (fb->tall)" |
| ADR-0052 D2, A1.1, A1.2, A1.6; ADR-0084 D4.7 | REVISION 2 (MA-2): AN AMENDMENT, not an annotation: "R0581 (A6): the height is 572 on the tall frame; the per-field clean covers rows 0..567 x pitch on the tall frame (the black rows never), height x pitch on the 512 frames; the init clear covers all granted buffers and is what keeps the black rows and the last line's tail black" |
| ADR-0072 A1.D3 | A6.D8's text |
| ADR-0081 D8.3 | unchanged (H and W declare no window): noted |
| ADR-0084 D3.8 (the table), D4.1, A-3 | "R0581 (A6): D3.8's table gains A6.D5's first row; at most five requests; D4.1: the request is 784 x 572 with 3,432 rows, 10,762,752 bytes asked (granted 3,000 rows with the config line); N = min(5, granted rows / height); the six-requested rule and A-1 are unchanged" |
| ADR-0084 D6.4 (the mix counter) | "R0581 (A6): counts the arrivals that write into D: vpos 29..312 on the tall frame" |
| ADR-0086 A5 (the pin P_TOP 120) | A6.D9's text (the pin's amendment, his ratification) |
| ADR-0086 D4.1 | "R0581 (A6): the panel's rows are TOP_TALL .. + 271 on the tall frame" |
| ADR-0085 / the Oracle texts | none (the machine is untouched) |
| ADR-0040 A1 | annotation: "R0581 reads the model's long field (313 lines) as the source of the presented lines; the header include/aminds/am_timing.h:176-186 is stale" |
| SIMD_PATHS_MILESTONE_STATE.md register | A6.6 |
| CLAUDE.md item 1 | at the freeze: the shipped image's name and sha256; the rollback order |


### A6.8 — WHAT HE RATIFIES (Manifest 6.3; silence is not consent; the line is "R0581 A6: ratifico" with his answers to the points below)

0. ANSWERED (docs/gate0/risposte.md): 0 a, 1 a, 2 a, 3 a, the config line a, the Pico (his c).
1. The frame: lines 29..312, 784 x 572, two black lines at the bottom, the standard window centred (A6.D1).
2. The rule at the field's last line: its right end (columns 722..783) black, nothing taken from the next field; REVISION 2 (MA-3): in EVERY field of the tall frame line 311's tail and line 312's head are written black at vpos 311 and row 312 overwrites them, so a short field ends black (A6.D2, FH-2.3b, REVISION 3); line 312 exists by ADR-0040 A1's G2 (MA-4).
3. The ladder: 784 x 572 -> 784 x 512 -> 672 -> 640 -> 640 x 1,024, at most five requests; four buffers at 572 rows fall back by themselves to today's 256 lines with five buffers, and the boot line says so (his 3 a); the request 6 x 572; REVISION 2 (MA-5): a grant of five buffers with a height below 572 falls back the same way; the
   grant's width, height and pitch always in the boot line (A6.D5).
4. THE MENU'S NUMBER: AM_FB_PANEL_TOP 120 -> 150 on the tall frame, 120 kept on the fall-back (A6.D9). A number he ratified: HIS TO RATIFY.
5. The register: R-PA-VERT closed for height if the sitting passes; R-PA-FW-CAP new; C-PA2 (the gap of R0579), C-PA3, C-PA4 new; R-PA-ROW-ORIGIN's text; the stale header proposed as its own chore (A6.6).
6. The config.txt line max_framebuffer_height=1500, every delivered folder; rollback folders unchanged (A6.D7).
7. REVISION 2 (MA-1, MA-2): the cost (149-163 us with the clean skipping the black rows and FH-2.3b's 1,504 black stores a field, REVISION 3; A6.D4's amendment of "height x pitch") and Q-1: a failure at t = 10 is about as likely as a pass (band -2.1 to -6.8 ms against -5.0); what follows a failure is his answer, options (a)-(d), (b) recommended; Q-2: keep the RP2040 recipe compiling (recommended) or retire it.
8. The sitting: ONE boot of F (Spooky Town to t >= 365, the menu opened, State of the Art's bars; REVISION 2, m-8: no Workbench step), no Pico boot, H only if the identity row finds the board hash could change (SPEC section 7; docs/gate1/sitting_plan.txt).
9. No P image in R0581 (his c): the Pico stays kernel8-r0580-p-shipped, the last one; the tall frame does not reach it.
10. REVISION 2 (MA-2): the per-field clean skips the four black rows on the tall frame (A6.D4: an amendment of ADR-0052 A1.x / ADR-0084 D4.7 "height x pitch"; behaviour-identical).
