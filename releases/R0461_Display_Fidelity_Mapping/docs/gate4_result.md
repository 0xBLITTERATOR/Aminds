# R0461 — Gate 4 result (2026-09-12)

**VERDICT: PASS.** Every item ADR-0058 pre-declared was read, and every
one is met. Evidence: `../tests/target/01-R0461_boot3_window_target.log`
(boot 3 of the 2026-09-12 sitting, `kernel8-r0461-window.img`,
sha256 `ffb9994c6d10004c…`) and Francesco's photograph of the bands
stage.

## D7 — the picture

| what was pre-declared | what the board did |
|---|---|
| the granted geometry is the requested one | `640x512@32bpp pitch=2560` — **exactly**, `pitch` = 640 × 4 with no padding |
| **seven** stripes, not eight | seven |
| **no red anywhere** (band 0 is above the window) | no red |
| green first and **short** | green first, short |
| blue, yellow, cyan, magenta, white whole | five whole bands, in that order |
| orange last, short, **touching the bottom edge** | orange last, short, at the bottom edge |
| **no border** | the picture is the window and stops there |

**The proportions, measured off the photograph.** Expected, as fractions
of the 512 rows: green 13.7 %, five bands 15.2 % each, orange 10.2 %.
Measured (photograph, ± 1–2 points for perspective and hand-held
framing): 13.9, 14.8, 14.8, 16.4, 15.3, 14.7, 10.3. **The two short
bands at the ends — the two the crop actually determines — land on
13.9 against 13.7 and 10.3 against 10.2.** That is the placement check:
a crop off by even a few lines would move those two first and most.

**The aspect.** Black bands left and right, with the picture ≈ 1.28 : 1
measured (1.25 expected; the excess is the camera's perspective, the
photograph being taken slightly off-axis). The firmware therefore
preserves the framebuffer's aspect, as D6.6's first reading predicted;
the picture is 5 : 4, not 4 : 3, exactly as the run sheet said it would
be. **No softening is visible**, so D6.6's filtering trigger has not
fired.

## D4 — the cost, read as a bar check

| bar | value | verdict |
|---|---|---|
| governor capacity ≥ 115 (ADR-0052 A1.3, binding) | **122** | PASS |
| RTF-3 `+lut+audio` | **125** | PASS under the ≥ 125 text the image prints **and** under the ≥ 115 criterion |
| validity: `none` flat within ± 1 | 135, 135, 135, 135 | PASS |
| validity: `throttled` = 0x0 throughout | 0x0 at every health print, 40.4 → 42.3 °C | PASS |

**Read as a bar check and not as an attribution, exactly as D4 said.**
Boot 3 ran at **3.22×** on R0375 while boots 1 and 2 — the same machine
model, a different image — ran at 3.40× and 3.39×. Its branch
mispredict rate is **0.72 %** against their 0.23 % and 0.24 %. That is
R0460's image-level variance and its branch-predictor signature,
reproduced a third time and for free. **The bars are cleared on the
unlucky side of that variance**, which is the strongest form this
reading could have taken.

**No cost is attributed to the window change.** Boot 2 (912 × 313, DMA
audio) reads `none` 137 / `+lut+audio` 129 / capacity 126; boot 3
(640 × 512, polled audio) reads 135 / 125 / 122. Two variables differ
besides the geometry — the image layout above, and the audio delivery
path — so the difference between the two columns is **not** the
drawing cost, and is not reported as one. D4 anticipated precisely this
and asked for a bar, not a delta.

## What this release still owes

Nothing on the target. Gate 5 remains: the ADR's review history moves to
`docs/adr_history.md`, and the release document is closed.
