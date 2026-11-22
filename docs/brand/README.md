# The Aminds logo

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="aminds-logo-orizzontale-su-scuro.svg">
    <img alt="Aminds" src="aminds-logo-orizzontale-su-chiaro.svg" width="420">
  </picture>
</p>

Francesco adopted this logo on 2026-11-22. His words, as received: "Mi piace tanto, vorrei che il repositorìy Github e l'md lo adottassero", and then "metti anche i logo nel repository". Every file here is generated from numbers by [`docs/brand/gen_logo.py`](gen_logo.py) (`python3 -I docs/brand/gen_logo.py`). Nothing is drawn by hand, so any change is exact and repeatable.

## What it says

- **The symbol is five bitplanes and the pixel they make.** The Amiga does not store a pixel's colour: it builds the colour from stacked planes of bits, one bit per plane. With five planes in low resolution, each pixel picks one of 32 colours. The symbol is that stack, seen three-quarter on. On the top plane sits the result: one cyan pixel, which is what Denise derives from the five planes, line by line.
- **Every colour is an OCS colour.** Each colour is a 12-bit `$RGB` value, the form a `COLORxx` register takes, so all of them are among the 4,096 colours the chipset can produce. The planes run from violet to amber, in the "Alba" Copper list.
- **The wordmark is geometric and lowercase.** It is built from circles and stems of one stroke width. The dot of the i is a square pixel, the same cyan as the symbol.
- **Architecture, not trademarks.** The symbol refers to how the Amiga works: bitplanes, Denise, the Copper, the OCS palette. It uses no Commodore or Amiga mark: no checkered ball, no rainbow check, and no Commodore logo or typeface.

## Colours

| Role | OCS | Hex |
|---|---|---|
| Plane 1 (top) | `$74F` | `#7744FF` |
| Plane 2 | `$B4D` | `#BB44DD` |
| Plane 3 | `$E46` | `#EE4466` |
| Plane 4 | `$F84` | `#FF8844` |
| Plane 5 (bottom) | `$FB5` | `#FFBB55` |
| Pixel | `$2DE` | `#22DDEE` |
| Ink on light backgrounds | `$113` | `#111133` |
| Ink on dark backgrounds | `$EEF` | `#EEEEFF` |
| Screen (background, social preview) | `$002` | `#000022` |

## Files

Every SVG has a transparent background.

| File | Use |
|---|---|
| `aminds-symbol.svg` | the symbol, in colour |
| `aminds-symbol-mono.svg` | the symbol in one colour (`$113`), for print |
| `aminds-logo-orizzontale-su-chiaro.svg` / `-su-scuro.svg` | the symbol and wordmark side by side, on light / dark backgrounds |
| `aminds-logo-verticale-su-chiaro.svg` / `-su-scuro.svg` | the symbol above the wordmark |
| `aminds-wordmark-su-chiaro.svg` / `-su-scuro.svg` | the wordmark alone |
| `aminds-social-preview.png` | 1280 × 640, GitHub's social preview (`python3 -I docs/brand/gen_logo.py --social <file>`) |

## Rules of use

- Scale the logo only uniformly, and never redraw it: change the numbers in `docs/brand/gen_logo.py` instead.
- Keep the colours to the table above. A colour that cannot be written as `$RGB` is not part of the logo.
- Add no effects: no shadows, glows, outlines or gradients beyond the five flat planes.
