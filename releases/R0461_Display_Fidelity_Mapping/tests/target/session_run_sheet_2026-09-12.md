# Target session run sheet — prepared 2026-09-12

**One sitting, three boots.** It closes **R0454** (the audio DMA
delivery, with ADR-0056 A1, A2 and A3) and reads **R0461** (the display
fidelity mapping, ADR-0058). Boots 1 and 2 are R0454's two remaining
boots; boot 3 is R0461's one extra boot, on **R0461's own image** — the
ADR forbids reading it on R0454's.

The images are in `~/aminds-target-images/`. They are never pushed, and
the Kickstart one embeds the ROM. **Every image whose name contains
`SUPERSEDED`, and every `…a2…` image, is stale: do not use them.**
From this sitting on, each image prints its own name as its first UART
line — check it matches the file you copied before reading anything else.

| boot | file | size | sha256 (first 16) |
|---|---|---|---|
| 1 | `kernel8-r0454a3-ks.img` | 811,824 B | `369d84451d3c2925…` |
| 2 | `kernel8-r0454a3-rpo.img` | 555,552 B | `00e3ad5d5d8e43c6…` |
| 3 | `kernel8-r0461-window.img` | 542,116 B | `ffb9994c6d10004c…` |

**Built from:** boots 1–2, `release/r0454-audio-dma-delivery` at
`119fcfbc` (main `bfdd1e2e` merged in, so they carry R0459, R0460 and
A3's instrument); boot 3, `release/r0461-display-fidelity` at `237b5fa7`.
Both trees pass `verify`: 29,012 PASS, 0 FAIL. Both pass
`tools/check_rpi4_boot_image.sh` with the cross toolchain on `PATH`.

**For every boot:** copy the image to the SD card as `kernel8.img`,
capture the UART from power-on, and paste the whole log.

## `config.txt`: nothing to change, and why

Leave the SD card's `config.txt` exactly as it is (`src/hal/rpi4/config.txt`,
unchanged since R0123 apart from `hdmi_force_hotplug` and `force_turbo`).

- **The geometry does not come from `config.txt`.** It is requested
  through the VideoCore mailbox at run time. The firmware has granted
  every geometry asked of it so far, to the pixel — the logs show
  `912x313@32bpp (granted geometry)` with `pitch=3648` = 912 × 4 — so
  640 × 512 is expected to be granted exactly. **The `[R0436] mailbox
  framebuffer init` line reports what was actually granted; that line is
  the datum, not an assumption.**
- **The firmware's scale preserves the aspect**, measured from your own
  R0436 photograph (a band ≈ 2.9 : 1 against 912/313 = 2.91). So
  640 × 512 should arrive pillarboxed at about 1350 × 1080 on a 1080p
  panel, or ×2 = 1280 × 1024 if the scaler is integer. ADR-0058 D6.6
  declares **both acceptable** — which is exactly why this geometry
  could ship without first answering the firmware question.
- **The one lever `config.txt` has is overscan**, and it is deliberately
  not touched now: this boot's job is to read the crop, and changing the
  card's configuration in the same boot would move two variables at once.
  If the picture comes back **cropped or shifted** — the window's edge
  cut, or the stripes not reaching the panel's edges — overscan is the
  first suspect and `disable_overscan=1` is a one-line follow-up, on a
  boot of its own.
- **Change it only on ADR-0058 D6.6's own trigger:** a display on which
  neither scale happens, or a picture that is **visibly softened**. Soft
  edges would mean the firmware's scaler filters, and the exactness the
  640 × 512 choice buys ends at the framebuffer instead of at the panel.
  That stage is outside the project's control; it is named, not claimed.

---

## Boot 1 — `kernel8-r0454a3-ks.img` (Kickstart 1.3)

- **At start-up, listen:** R0438's ~3 s tone must come from the **LEFT**
  channel, and the scale must also play on the **LEFT** (AUD0). That is
  D8.7, the sides.
- **The scale:** clean, black screen.
- **Before the hand (R0458):** black → dark grey → lighter grey → white
  → **the hand, about 4 s after the stage starts**. No green screen, no
  bands.
- **The hand:** clean. **Photograph it and send the photograph as an
  attachment.**
- **Audio before the hand:** no clicks.
- **Let it run past t = 65 s.** The `[R0454 KS] D8` block prints **once**,
  right after the t = 60 s status line.
- **Paste the log through the t = 65 s line.**

## Boot 2 — `kernel8-r0454a3-rpo.img` (R-PO)

Let the run finish, up to the R0422 keyboard banner, and paste the log.

## Boot 3 — `kernel8-r0461-window.img` (the display window)

This is the boot R0461 needs, and the only one it gets.

- **Look at the picture, and photograph it.** The bands stage now
  presents **the PAL display window only**, 640 × 512. Expect **SEVEN
  horizontal stripes, not eight**:
  - **no red anywhere** — the red band is above the window;
  - **green first and short** (70 of 512 rows);
  - blue, yellow, cyan, magenta, white — whole, 78 rows each;
  - **orange last, short (52 rows), touching the BOTTOM edge.**
  Any of these three means the crop is wrong: an eighth stripe, red
  anywhere, or orange stopping short of the bottom.
- **Look at the edges.** There must be **no border** — the picture is
  the window and stops there. If your set or monitor letterboxes it,
  say so; that is the display's own behaviour, not the image's.
- **Expect black side bands, and expect 5 : 4 between them — not 4 : 3.**
  This is written down because it is the easiest thing to misread as a
  defect. On a 3840 × 2160 panel, an aspect-preserving fit of 640 × 512
  gives a picture **2700 px wide with 570 px of black each side**. A 4 : 3
  picture would be 2880 wide with 480 each side — so what you see is
  about **6.7 % narrower** than a 4 : 3 frame. If the scaler is integer
  instead, expect ×4 = 2560 × 2048, 640 px of black each side and a thin
  56 px letterbox top and bottom. **All of these are correct outcomes.**
  - **Why it is not 4 : 3.** The real machine's 4 : 3 is the whole PAL
    frame, **border included**. The display window was never 4 : 3: it
    sat inside a 4 : 3 frame with a border around it — the AHRM's own
    *"leaving a border of eight low resolution pixels around the display
    window"*. ADR-0058 D1 presents the window **without** the border,
    because no primary source gives the border's size reliably (the
    schematic sentence says 8 lores pixels; the AHRM's own tables imply
    24 a side; its right edge would cross the line wrap). What is missing
    to reach 4 : 3 is exactly the border D1 declined to invent.
  - **Under the physical pixel aspect (≈ 1.040) the window would be
    ≈ 1.30 — nearly 4 : 3.** D2 recorded that derivation and did **not**
    adopt it, choosing the value Commodore published (44/44, square). The
    4 % between them is smaller than the difference between two sets: the
    1084S had a rear Vertical Height pot and no width control at all.
  - **If, seeing it, you want 4 : 3 after all**, two triggers are already
    registered and each is its own release: **D6.2** (present a border —
    the rectangle grows, the pixel aspect does not) and **D2's ≈ 1.040
    alternative**. Say which, and nothing needs re-deriving.
- **The UART's first line must read** `=== Aminds IMAGE:
  kernel8-r0461-window.img [layout=default kickstart=no music=on] ===`.
  Also paste the `[R0436] D4:` line — it carries the geometry the
  firmware actually granted, which is the D4 datum.
- **Let the run finish and paste the whole log**, including the R-PO
  stage's timing lines.

---

## What the session will read (pre-declared, before any boot)

### R0454 — ADR-0056 D8 as amended by A2 and A3

- **Every D8 item both images print, D8.6 included** (capacity ≥ 115).
- **A3's binding clause:** `rs_step_end`, the step the controller set at
  its last field, **inside 65,508–65,561 inclusive**, read from the
  run-end snapshot together with D8.2. The from-5 s window
  (`rs_step_min5`/`max5`) is **reported, not binding** — Francesco's
  decision of 2026-09-12 — and is read beside `q_dl`.
- **`q_dl_dmax5`** decides what happens next for the deferred window
  bound: a value at or under the correct-run bound (39 pairs, 46 on
  Kickstart) supplies the measured reference a future bound is derived
  from; anything above it opens an investigation before any bound is set.
- On Kickstart, the window is [prime, 60 s].

### R0458 and R0449

- **R0458** (ADR-0027 A1): acceptance 4 — R0375 within 3.40–3.46× — and
  acceptance 5, the pre-hand screens and the hand at about 4 s, with the
  photograph.
- **R0449:** acceptance 7 on the status lines, and the clean screen its
  freeze waits for.

### R0461 — ADR-0058 D4 and D7

- **D7, the picture** (boot 3 only): that the presented rectangle is the
  window and not an off-by-one neighbourhood of it; that there is no
  border; and the seven-stripe expectation above. The host already
  checks the rectangle against the model's own gate; the photograph is
  what the host cannot do.
- **D4, the cost:** a **bar check**, not an attribution. The existing
  R-PO stage must still clear its bar with the 1.16× drawing cost the
  window's doubling adds. It is read as a bar check because one point of
  it sits inside R0460's unremoved **6.3 % image-level variance**, which
  is larger than the effect being watched — so a miss branches to
  ADR-0058 D4's stated branch, and is not read as an attribution to this
  release's change.

**One honest caution about the three boots together.** Boots 1 and 2 run
code that boot 3 does not have (R0461's crop) and boot 3 runs code they
do not (the same). They are three separate images by design, and no
figure from one is carried to another.
