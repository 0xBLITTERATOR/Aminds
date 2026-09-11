# Target session run sheet — the final Historical Boot images (prepared 2026-09-11)

One sitting, two boots. It reads **R0458** (the Copper halt), **R0454**
(the audio DMA with ADR-0056 A1 and A2) and **R0449** (the clean Kickstart
screen its freeze waits for) in the configuration that ships.

The images are in `~/aminds-target-images/`. They are never pushed, and
the Kickstart one embeds the ROM (L1-d). Every earlier R0454 image is
renamed `…-SUPERSEDED.img`: do not use those.

| boot | file | size | sha256 |
|---|---|---|---|
| A | `kernel8-r0454a2-ks.img` | 799,032 B | `23b4a301a81ad709…` |
| B | `kernel8-r0454a2-rpo.img` | 543,528 B | `226da9e524cd9af4…` |

**Built from:** `main` `bb8b8b74` + R0449 `e263ef84` + R0458 `3a1d9a7a` +
R0454 `cfc7e36e`, merged in that order. The scratch commit `378ef6e3` is
never pushed. Its integration diff is in
`../../docs/final_images_source_2026-09-11.patch`.

**For every boot:** copy the image to the SD card as `kernel8.img`,
capture the UART from power-on, and paste the whole log.

## Boot A — `kernel8-r0454a2-ks.img` (Kickstart 1.3)

- **At start-up, listen:**
  - R0438's ~3 s tone must come from the **LEFT** channel;
  - the scale must also play on the **LEFT** (AUD0).

  This is D8.7, the sides.
- **The scale:** clean, black screen.
- **Before the hand (R0458):** the Kickstart stage must go black → dark
  grey → lighter grey → white → **the hand, about 4 s after the stage
  starts**. There must be **no green screen and no bands**.
- **The hand:** clean. Take a photograph and send it **as an attachment**.
- **Audio before the hand:** no clicks.
- **Let it run past t = 65 s.** The `[R0454 KS] D8` block prints **once**,
  right after the t = 60 s status line.
- **Paste the log through the t = 65 s line.**

## Boot B — `kernel8-r0454a2-rpo.img` (R-PO)

Let the run finish, up to the R0422 keyboard banner, and paste the log.
It carries:
- R0454's R-PO reading (D8.6 capacity ≥ 115);
- the scale's and R-PO's D8 lines, with the new `rs_step_min5`/`max5`
  pair;
- R0375's real-time line, which R0458's acceptance 4 reads within
  3.40–3.46×.

## What the session will read (pre-declared)

- **R0458** (ADR-0027 A1): acceptance 4 (R0375 within 3.40–3.46×) and
  acceptance 5 (the pre-hand screens, the hand at about 4 s, a
  photograph).
- **R0454** (ADR-0056 D8 as amended by A2):
  - **every D8 item both images print, D8.6 included;**
  - on Kickstart, the window [prime, 60 s];
  - D8.5's band and clamp read on the from-5 s pair, on the scale and
    R-PO.

  There is no selective carry-over, and no further exception.
- **R0449:** acceptance 7 on the status lines, and the clean screen its
  freeze waits for.
