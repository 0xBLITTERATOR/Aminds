# R0461 — Gate 0: what the original showed, what we show, and what the board does with it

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

**A PAL television is 4:3.** 320 × 256 filling a 4:3 frame means the
original's pixels were **not square**: their aspect is
(4/3) ÷ (320/256) = **1.0667**, wider than tall. This is the fact every
option below turns on, and it is the one this record does **not** have
from a primary source: it is arithmetic on the 4:3 tube, and it must be
re-sourced before ratification.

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
2. **The aspect is wrong even for the part that is right.** With square
   pixels the 320 × 256 window appears at 1.25:1 where the original was
   4:3 — everything is about **6.7 % too narrow**, or equivalently too
   tall.
3. **The picture is small.** The window occupies roughly a third of the
   band's width and four fifths of its height, inside a letterbox that is
   itself under half the screen.

None of this was decided. It is what the default produced.

## 5. The option space, with what each costs and what it preserves

| # | option | what appears | cost | what it preserves |
|---|---|---|---|---|
| **A** | **Present the display window only** — ask for 320 × 256 and copy the window's units into it | the Amiga's own screen, filling the letterbox, square pixels (1.25:1) | small: the requested geometry and the copy's origin; no per-pixel work | the content, and nothing of the tube's proportions |
| **B** | **A, plus pixel-aspect correction** — present at 4:3 by scaling horizontally by 1.0667 | the original's proportions | a horizontal resample per line, on the DMA line-copy path; it is not an integer factor, so pixels are no longer identical squares | the proportions; loses the exactness of the pixel grid |
| **C** | **A, plus integer scaling** — e.g. ×3 or ×4 into a larger buffer | a sharp, exactly-scaled picture, still 1.25:1 | a per-pixel expansion on the copy path, and more framebuffer | the pixel grid; keeps the 6.7 % error |
| **D** | **Keep today's raw field** | as now | none | nothing — it is the default, not a choice |

**A is the floor.** Options B and C are the preservation trade the Roadmap
named: **B keeps the tube's proportions and gives up the exact pixel grid;
C keeps the exact pixel grid and gives up 6.7 % of the proportions.** They
are mutually exclusive at integer factors — 4:3 from 320 × 256 requires a
ratio of 1.0667 between the axes' factors, and no small integer pair gives
it.

## 6. What Gate 1 needs from Francesco

The question is his, and it is exactly the one the Roadmap reserved:

> **Do we preserve the pixels, or the proportions?**

with a third answer available — **present the window as it is (A) and
decide the rest later** — which costs nothing now and leaves both doors
open.

Gate 1 writes the ADR around his answer, and re-sources the two values
this record flagged: the standard window from the AHRM itself, and the
4:3 assumption behind the 1.0667 pixel aspect.
