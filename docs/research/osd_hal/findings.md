# Research: the floppy OSD on the Raspberry Pi 4 (HAL side)

Exploratory research (Roadmap §6): no Gate, no `src/` change. Written 2026-11-16 by the main session from the research agent's report.
- **Evidence:** in this folder, in `findings.txt` (the full findings with citations), `citations_out.txt`, `unmapped_hid_keys_out.txt` and `cost_estimate_out.txt`; commit `ee328b94`.
- **Status of the figures:** every cost figure is computed, not measured.

## Where to draw

- **Only the picture's own framebuffer.** An overlay plane would need undocumented firmware tags or display registers, which R0546 found unsourced and his R0546 Q3 a excluded (`docs/adr/0084-flip-core.md:86`). The documented hardware cursor is pointer-sized only.
- **Not core 2.** ADR-0084 D4.3: "core 2 never writes a pixel" (`:154`).
- **Core 0.** It composites the panel just before the closing buffer's clean (`am_fb_rpi4.c:1417-1449`). There is no new cache rule and no new cross-core protocol.
- **Estimated cost on core 0,** against B = 96,450 cycles a line:

  | panel | cycles a line |
  |---|---|
  | opaque 640×256 | 1.6–1.8 k |
  | opaque 640×256, with Denise's draw skipped under the panel (one span test per line; ADR-0058 A2 forbids a test per pixel) | about 0 net |
  | blended | 4.1–4.5 k |
  | whole picture dimmed | 8.6–9.4 k |

  Only the opaque, clipped panel clearly fits. The R0559 visit left about 3.2 k at its worst window.
- **The board Oracle and the board hash are unaffected.** The frame hash is the first statement of `fb_on_line`, before the framebuffer (`am_fb_rpi4.c:904-910`).

## Font

The repo already has a partial 8×8 glyph set drawn for the project (`src/hal/rpi4/flip_cal.c:39-50`). The OSD needs about 95 ASCII glyphs (760 bytes). FatFs names are code page 437.

The options:
- **(a)** an original font with a recorded drawing;
- **(b)** a public-domain font;
- **(c)** an OFL- or BSD-licensed font.

(b) and (c) need a decision under ADR-0060 S3.6. Topaz from the ROM is excluded.

## Input

- **The RP2040 forwards no non-Amiga key today.** F11, F12, Pause and the others are dropped ("silently not ours", `firmware/rp2040/src/am_hid_report.c:62-64`).
- **A dedicated key** needs a new packet type (ADR-0034 D4, `:282`; Amendment A1 is the precedent) and a firmware change shipped together with the Pi image.
- **Without a firmware change,** an Amiga chord like today's, which the guest sees.
- **Keeping navigation keys from the guest** inverts R0479's "THE GUEST GETS THE EVENT FIRST AND ALWAYS" (`kbd_input.c:57-60`) and ADR-0068 D3 step 2 (`:205-210`). It needs rules for keys that are held when the OSD opens.

## Amiga time while the OSD is open

- **Running.**
  - The guest gets no keyboard while the OSD is open.
  - Audio, deadlines and rule L are unchanged.
  - The swap is today's path (ADR-0071) with a chosen name.
- **Pause.**
  - It needs a new publication path outside the field cut (ADR-0084 D4.3).
  - The audio drains and holds its last sample.
  - Pacing must re-anchor on resume (`gov_prime`).
  - Readings must declare the stop.
  - The input queue must be drained by the OSD.
  - ADR-0071's 100 fields do not pass while paused.

## Catalogue and media

- **Catalogue.** At most 16 disks, names up to 63 characters (`am_disk_select.h:45-52`), all in one directory, `/aminds/disks`, read once at boot. A rescan is a new FatFs call site (ADR-0060 S3.4).
- **Loading.** A load stops the machine for 0.71–0.82 s.
- **Writes.** Write-back before an eject already exists (`main.c:2819-2840`).
- **Write protect.** It does not exist (`am_drive.h:451`; ADR-0061 `:323`). Adding it is a machine change.

## Clauses an OSD would amend (§6.3, Francesco's)

- **Input:** ADR-0034 D4; ADR-0068 D3 step 2 and A1. *(2026-11-16, R0564 Gate 0: this said "D2 step 2"; the observer rule is D3 step 2, `docs/adr/0068-hal-models-at-the-barrier.md:205-210`. Fixed, not worked around.)*
- **Swap:** ADR-0070 D1; ADR-0071 D1/D2, D6, D11 and R0479's selection unit.
- **Presentation:** ADR-0084 D1.1, D4.3, D4.7, D14.2, D15.1 (depending on the core chosen); ADR-0058 A2/A3/A4; ADR-0081 D8.3/D8.4.
- **Storage:** ADR-0059 D3/D6; ADR-0060 S3.4/S3.6/S3.7.
- **Pause only:** ADR-0046 D4, ADR-0056 D8.

## Scope

No milestone of Roadmap v2.1 names an OSD; Platform Input explicitly excluded external drives (`:650-656`). SIMD Paths does not cover it. The Manifest's experience texts bear on it: "does not attempt to improve the Amiga" (`:323`), "closer to turning on a computer than launching an emulator application" (`:504`). Where it goes is Francesco's decision.
