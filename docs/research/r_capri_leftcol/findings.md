# R-CAPRI-LEFTCOL — findings: the orange "packing class & kicking ass" screen in *Capricorn One* is cut at the left

This is a research record (Roadmap §6): no Gates, no `src/` change, no ADR, and `reference/` was not touched. It was measured on 2026-11-01 by a delegated agent of the session (Opus 5.5), and the session checked the key citations.

- **Inputs.** The ADF (sha256 `47d891f1…`) and Kickstart 1.3 (sha256 `ee05862d…`) were read in place. No ROM bytes, ADF bytes or rendered pixels are in this file.
- **Machine.** Commit `e02efdef` (R0549's comparison build, `refexport_new`), re-checked on `main` `827c2318`: only three comment lines differ, and field 11,500 is byte-equal.
- **Scratch.** `/home/francesco/aminds-build/research-capri-leftcol/`, outside git: `run.sh` with every command, `scripts/`, and the frames.
- **Hook.** `instrumentation.patch` (here) is R-CAPRI-LINE's read-only trace hook, extended to log COLOR00–1F and `$102` and to dump Denise over hpos 40..80.

## Result

- **The demo opens a shifted (overscan) window.** DIWSTRT is `$1B61`, so the window starts at lores 97 (the standard window starts at 129). DDFSTRT `$28` fetches 22 words, which is the manual's own fetch start for that window.
- **The machine draws the whole window**, lores 97..448: all 352 pixels.
- **The board shows only lores 129..448.5** (beam periods 258..897), by ADR-0058 D1. **So 32 lores pixels at the left (97..128) are discarded: two fetch words, not one.**
- **What those 32 pixels hold:** the panel's first 32 pixels, the logo's first 24 (the logo starts at 105), and the first 6 pixels of the "p" (the text starts at 123). Nothing is lost at the right.
- **This is not a machine defect and not a Reference defect.** It is ADR-0058 D6.2's residual, "no border, and overscan is clipped". Its trigger has fired: "a program in scope that opens a window wider, taller **or shifted** relative to the standard one; or Francesco seeing content cut off".

## 1. Measured

**Where the scene is.**
- `refexport_new` was run on every 50th field up to 13,000.
- Fields 11,250..11,700 give 10 byte-identical frames. The setup is written at field 11,198, line 201, and BPLCON0 `$4000` is in force from 11,199. The scene ends between fields 11,700 and 11,750.
- At about 50 fields/s, t ≈ 230 s is about field 11,500.

**Frame 11,500** (912×312, uncropped; lores p = x/2):

| feature | rows | lores p (first) | px left of the board's edge (p129) |
|---|---|---|---|
| top border lines | 88-89 | 97 | 32 |
| panel | 92-244 | 97 | 32 |
| bottom border lines | 248-249 | 97 | 32 |
| logo | 92-222 | 105 | 24 |
| text | 223-234 | 123 | 6 |
| right end, every panel row | 88-249 | ends at 448(.5) | 0 lost |

**The panel is bitplane data, not COLOR00.**
- Denise dump at field 11,250, line 226: from p97 the window is open and the colour code is `$0D`, output `$832`. COLOR00 is `$000` outside the window.
- The first fetched pixel lands on the window's first pixel.

**Reproduction.** Cropping the host frame to periods 258..897 reproduces the board photo.

**Photo mappings** (text span used as the ruler, ±1 lores px; hypothesis-grade):
- Amiberry shows lores 97.0..448.3, the whole window.
- The YouTube video `X9lltOGiVLw` (Francesco: "non credo sia un amiga vero") shows about 107.6..448.3, so it cuts about 10 px too.
- The board photo was taken at an angle and was compared by eye only.

## 2. Registers (traced)

- **CPU, field 11,198, line 201:**

  | register | value | meaning |
  |---|---|---|
  | BPLCON1, BPLCON2 | `$0000` | no scroll |
  | BPL1MOD, BPL2MOD | 0 | |
  | DDFSTRT, DDFSTOP | `$0028`, `$00D0` | |
  | DIWSTRT | `$1B61` | VSTART 27, HSTART 97 |
  | DIWSTOP | `$3DC1` | VSTOP 317, HSTOP 449 |

- **Copper, every field at line 0:** BPL1PT–BPL4PT (constant values) and BPLCON0 `$4000`.
- **Nothing else:** no per-line pointer rewrites and no mid-line display-register change.
- **The manual's relation holds:** 97/2 − 8.5 = 40 = `$28`, and 449 − 97 = 352 = 22 words.

## 3. Path in the code (`827c2318`)

- **Agnus fetch:** `am_chipset.c:3979/3983` (`bpl_ddf_window`, start = DDFSTRT & `$F8`). Plane 1 lands at unit+7 (ADR-0026 D3).
- **Denise:** the fetch-to-display tap of 6 hires periods is at `am_denise.c:1171-1180` (ADR-0037 D3, C-DN10), which puts the first pixel at lores 97. The window is set at `am_denise.c:1423-1429` (`den_window`: HSTART 97, HSTOP 449). BPLCON1 is 0, so the scroll path is not involved.
- **The crop:** `src/hal/rpi4/am_fb_rpi4.c:737-775` ("lines 44..299 and periods 258..897"); constants at `am_chipset.h:1391-1406`.
- **ADR-0058:**
  - D1: "The rectangle is FIXED in beam coordinates. It is not the program's current DIWSTRT/DIWSTOP".
  - D6.2: the residual quoted above.
  - D6.5: the blanking position is unsourced (AHRM 368 pixels, RKRM 362).
  - Alternative D: a 368×283 raster, rejected.

## 4. The Hardware Reference Manual (local corpus `/home/francesco/ahrm_adcd21/txt`), quoted

- **node0072:** "It is recommended that data-fetch start values be restricted to a programming resolution of 16 pixels (8 clocks in low resolution mode, 4 clocks in high resolution mode). The hardware requires some time after the first data fetch before it can actually display the data. As a result, there is a difference between the value of window start and data-fetch start of 4.5 color clocks." Its lores formula reads "$81/2 - 8.5 = $38".
- **node006F:** "The hardware allows you to specify a starting position before ($81,$2C), but part of the display may not be visible." Also: "the scanning beam sweeps over a larger area than the front face of the screen can display. A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low resolution pixels around the display window."
- **node0083:** "Thus, you can start the display window at any pixel position within this range."
- **node0085:** "Strictly speaking, the hardware sets a rightmost limit to DDFSTOP of ($D8) and a leftmost limit to DDFSTRT of ($18). ... However, horizontal blanking actually limits the displayable video to 368 low resolution pixels (23 words)."

**What the corpus carries:** a window at 97, a fetch start of `$28`, and 352 pixels, under the 368 the manual gives as displayable.

**What it does not carry:** whether lores 97..128 are visible on a real tube (node006F: "may not be visible"), or where blanking falls in beam coordinates.

## 5. Reference and comparisons

- **Reference.** `refexport` (the Reference with all three corrections, R0549's included) renders field 11,500 byte-equal to the shipped machine. Presentation is outside the Reference.
- **Amiberry** shows the same pixels as the host (logo margin 8, text margin 26). No WinUAE or vAmiga reading was needed, because there is no machine difference to explain.

## 6. Hook neutrality

The traced run of 13,000 fields gives a manifest byte-equal to the baseline's, and all 260 frames are equal.

## Cause, and what is left

- **Cause.** ADR-0058 D1's fixed crop discards lores 97..128 of the overscan window the demo programs.
- **The machine and the Reference agree** with the manual (node0072) and with Amiberry.
- **Any change belongs to Platform Output and is Francesco's decision** (§6.3), for example a wider presented window. ADR-0058 itself records that the blanking position is unsourced (D6.5) and that the 368×283 raster was rejected (Alternative D). No fix is proposed here.

## Limits

- One frame was measured in detail (Denise dump at field 11,250). Frames were sampled every 50 fields, so the scene's end is not pinned.
- Photo mappings are ±1 lores px. The board photo was compared by eye only.
- No admitted source establishes whether lores 97..128 are visible on an original A500 with a period monitor.
