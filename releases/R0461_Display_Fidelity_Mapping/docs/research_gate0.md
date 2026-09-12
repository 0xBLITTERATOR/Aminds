# R0461 — Gate 0: what the original showed, what we show, and what the board does with it

> **REVISION 3, 2026-09-12, after Gate 2 attempts 1 and 2 (both FAIL).**
> §1's aspect paragraph, §4's defect 2, §5's option table and §6's question
> are revision 3's; the units correction below is revision 2's, kept as
> history.
>
> **Revision 2.** Revision 1
> measured the picture in the wrong units: it wrote the standard window as
> **320 columns** of the Display Representation. The Representation is in
> **hires pixel periods, four per colour clock**
> (`include/aminds/am_chipset.h`), so the window is **640 periods**, and
> the model's own gate confirms it — periods **258..897** are open under
> `$2C81`/`$2CC1` (`src/machine/am_chipset.c`, the window compare at
> `p = 2*hpos + (q >= 2)`), which the session re-ran to check.
> **Francesco's photograph corroborates the 640 reading and refutes the
> 320 one:** the hand graphic sits at about 63 % of the band's width,
> where a 320-period window could not put it. §4's defect 3 and §5's
> option table are corrected below.

**Model, as configured (§7.2; rule 14).** Opus 5, the orchestrating
session. No milestone override applies.

**The corpus, and one honest limitation.** This release's machine-side
question — what the Amiga presented — belongs to the Authorized Technical
Ground Truth (§4.3.1, the Amiga group). Its platform-side question belongs
to the host group (ARM ARM, BCM2711) and, for firmware behaviour, to
additional sources whose reliability must be evaluated.

- **The public AHRM mirror could not be fetched: its certificate has
  expired** (`amigadev.elowar.com`, 2026-09-12). The session did **not**
  disable certificate validation to get at it.
- **So the machine-side values below come from the project's own model and
  ADRs**, which carry the AHRM citations that were vetted when those
  releases passed their own Gates. That is a weaker link than reading the
  manual again, and it is named as such: **any value below that a decision
  turns on must be re-sourced from the AHRM before the ADR is ratified.**
  *(**Discharged in revision 3**: the standard window from the AHRM
  excerpt, the pixel aspect from Commodore's own publication — §1 and
  §6.)*

## 1. The machine side — what the original presented

**The standard PAL display window is 320 × 256**, and the project already
derives it, in the model, with its AHRM citation:

- `src/machine/am_chipset.c` (the vertical gate): *"the historical PAL
  pair $2C81/$2CC1 mean lines 44..299 (V half $2C, bit 7 clear, V8 forced
  to 1 -> 256 + 44 = 300)"*, under node0071's complement rule — **256
  lines**.
- The horizontal gate reads HSTART = DIWSTRT's low byte and HSTOP =
  DIWSTOP's low byte + 256: `$81` → 129 and `$C1` → 449 — **320 low-
  resolution pixels**.
- ADR-0040 records the same pair as "the standard window ($2C81/$2CC1)".
- **In the units the HAL actually receives**, that window is
  **640 periods × 256 lines** — periods 258..897 of the 908 a PAL line
  emits. Every number below is in those units.

**The pixel aspect — RESOLVED IN REVISION 3, and not as this record first
had it.** Revision 1 wrote: *"A PAL television is 4:3. 320 × 256 filling a
4:3 frame means the original's pixels were not square: their aspect is
(4/3) ÷ (320/256) = 1.0667"*, and flagged it as needing a primary source
before ratification. **That pre-condition is now DISCHARGED, and the
answer is the opposite one:**

- **1.0667 is refuted, not merely unsourced.** Its premise is that the
  window fills the 4:3 face. The AHRM says it does not: *"To overcome the
  distortion that can occur at the extreme edges of the screen, the
  scanning beam sweeps over a larger area than the front face of the
  screen can display. A starting position of ($81,$2C) centers a normal
  size display, **leaving a border of eight low resolution pixels around
  the display window**."*
- **Commodore published the figure for this mode: PAL lores 44/44 —
  square.** *"On PAL displays, the pixels of Lores screens … are square
  … To draw a square 100 pixels wide in one of these PAL modes, you could
  simply draw a square that is 100 pixels x 100 pixels"* (AmigaMail Vol. 2,
  V-11; the same number the OS reports in `DisplayInfo.Resolution`). The
  excerpt and its reliability evaluation are in
  `docs/sources/commodore_pixel_aspect.txt`.
- **The physical alternative is ≈ 1.040**, from the Amiga's pixel period
  and PAL's active area — 4 % wider, and smaller than the variation the
  1084S's own rear height control produced between sets.
- The full weighing, including the correction of a misattribution of the
  ratio 59 : 54 to ITU-R BT.601, is in
  `docs/investigation_pixel_aspect.md`.

## 2. What Aminds emits today

- The framebuffer is requested at **912 × 313** — `AM_FB_RPI4_REQ_WIDTH`
  and `AM_FB_RPI4_REQ_HEIGHT`, one entry per colour-clock period of the
  longest line and one row per line of a field (ADR-0044 D5: "geometry
  maps units → columns and the line's own vpos → row").
- So **the whole field is presented, blanking included** — not only the
  256 × 320 the original displayed, and not only the border.
- The virtual height is doubled for the flip (ADR-0052 D2).
- `config.txt` sets no mode, no overscan and no framebuffer geometry: it
  only forces hotplug (R0436, ADR-0044 D4). **The firmware chooses.**

## 3. What the board actually does — measured from the photograph

`releases/R0454_Audio_DMA_Delivery/tests/target/05-R0454a2_bootA_hand_photo.jpg`
(Francesco, 2026-09-11, the Kickstart insert-disk screen):

- the picture is a **wide band across the full screen width, letterboxed**
  with dark bands above and below;
- the band's measured aspect is about **2.9 : 1**, and 912/313 = **2.91**.

**So the VideoCore scales the physical framebuffer to the display
preserving its aspect ratio, and letterboxes the remainder.** It does not
stretch to fill. That is an observation of this board with this firmware,
not a documented guarantee, and it is the single platform fact the
options below depend on: it means **the shape of what we ask for is the
shape that appears.**

## 4. The three defects that follow, stated plainly

1. **Blanking is presented as picture.** The user sees a 2.9:1 band, of
   which the Amiga's own display window is a small rectangle; a real
   Amiga showed the border, never the blanking.
2. **The aspect is uncontrolled.** Today's rectangle is the whole field,
   so the window's own proportion on screen is whatever 912 × 313 makes it.
   *(Revision 1 said square pixels would be "6.7 % too narrow". That was
   the 1.0667 premise talking, and it is refuted above: for PAL lores,
   square is what Commodore declared the original's proportions to be.)*
3. **The picture is small.** The window occupies about **70 %** of the
   band's width (640 of 908 periods) and four fifths of its height, inside
   a letterbox that is itself under half the screen. *(Revision 1 said "a
   third", from the 320-period error; the photograph shows 70 %.)*

None of this was decided. It is what the default produced.

## 5. The option space, with what each costs and what it preserves

**Corrected in revision 2, and costed per FIELD** — today's path draws all
313 lines × 908 periods = 284,204 stores; a cropped path draws 256 lines
only. The source is 640 periods wide.

| geometry | aspect | horizontal map from 640 | vertical map from 256 | stores/field | vs today |
|---|---|---|---|---|---|
| 912 × 313 (today) | 2.914 | — | — | 284,204 | 1.00× |
| **640 × 480** | **1.3333** | **1:1, no map at all** | 1.875 = 15/8 (seven lines doubled in eight) | 307,200 | **1.08×** |
| 1024 × 768 | 1.3333 | 1.6 = 8/5 (two periods in five differ) | ×3 exact | 786,432 | 2.77× |
| 1280 × 960 | 1.3333 | ×2 exact | 3.75 = 15/4 | 1,228,800 | 4.32× |
| 768 × 576 | 1.3333 | 1.2 = 6/5 | 2.25 = 9/4 | 442,368 | 1.56× |
| 341 × 256 | 1.3320 | 0.533 — a **downsample** discarding 47 % of the periods | ×1 | 87,296 | 0.31× |

**What the correction changes.** In revision 1's wrong units, 1024 × 768
looked uniform (16/5 on 320) and 341 × 256 looked irregular. In the right
units the ordering inverts: **640 × 480 touches nothing horizontally —
every emitted period appears exactly once, hires included — and costs
8 %**, where 1024 × 768 is 40 % irregular horizontally and costs 177 %.

**Revision 3: the trade the option table was built on does not exist.**
The table above is the 4:3 family, and 4:3 is refuted. Under the square
convention the candidates are the shapes of ratio 1.25, and one of them is
exact on both axes:

| geometry | horizontal from 640 periods | vertical from 256 lines | stores/field | vs today |
|---|---|---|---|---|
| **640 × 512** | **1:1, no map** | **×2 exact** | 327,680 | **1.16×** |
| 1280 × 1024 | ×2 exact | ×4 exact | 1,310,720 | 4.63× |
| 960 × 768 | ×1.5 — resamples hires | ×3 exact | 737,280 | 2.60× |

**640 × 512 is the only geometry in either family in which the platform
layer neither invents a pixel nor discards one inside the window.** It is
what ADR-0058 revision 2 decides, on Francesco's choice of 2026-09-12.
*(Today's figure is 312 × 908 = 283,296: a PAL field delivers 312 lines;
the framebuffer's 313th row is the wrap line.)*

## 6. What Gate 1 needs from Francesco

**Revision 3 restates the question as it actually resolved.** Revision 1
put it as *"Do we preserve the pixels, or the proportions?"*, and Francesco
answered "the proportions". The investigation then showed the two are not
opposites: **for PAL lores, the original's declared proportions are
square.** Told that, he chose square pixels and 640 × 512 (2026-09-12).

What remained genuinely open, and what he decided:
- **the convention** — Commodore's declared 1 : 1, against the physical
  ≈ 1.040. He took the declared one;
- **the geometry** — 640 × 512, where nothing is resampled.

**Both values this record flagged are now sourced:** the standard window
from the AHRM excerpt, and the pixel aspect from Commodore's own
publication. Gate 1's ADR-0058 revision 3 carries them.
