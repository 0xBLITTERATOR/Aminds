# R0441 (16-bpp framebuffer, RGB565) — Gate 0 research record

**Status:** COMPLETE 2026-09-07. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. This release decides **no Amiga
hardware behaviour**: §21.3's pipeline is fixed, the Display
Representation (12-bit OCS colour, 4:4:4) is ratified and unchanged, and
this release changes only the Pi 4 framebuffer's own PIXEL FORMAT — from
32-bit XRGB8888 to 16-bit RGB565 — to halve the store bandwidth the R-PO
measurement showed the display cost is bound by. Ground truth is the
platform's (the firmware mailbox property interface) plus arithmetic;
the model is untouched by construction. **Model in force:** project
`.claude/settings.json` — `permissions` only; the session on Fable 5.1
(Gates 0/1); Gate 2 blind on Opus (an amendment to a ratified display
ADR with a bring-up VERIFY — rule-13 escalation, as R0436/R0440).

## Scope researched

Why 16-bpp is the lever, what it costs and cannot cost in fidelity, the
exact 4→5 / 4→6 colour expansion, the mailbox request that grants a
16-bit linear framebuffer, and what about the granted format must be
re-verified on the board.

## Sources

- **Normative (Manifest):** §21.4 (the audio/video Platform Output
  pipelines), §14.4 (framebuffer submission is the HAL's), §1.5 (the
  reference platform's ground truth; "preservation of the original
  interaction experience"), §34.5 (bare-metal validation — Francesco's),
  §6.3 (HAL boundaries change by ADR), §4.5.1 (real-time execution is
  Historical Fidelity, the decision Francesco's).
- **Platform ground truth:** the firmware mailbox property interface,
  stored at `releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md`
  (re-read this Gate): **"Set depth" tag 0x00048005** (u32 bits per
  pixel; "response may not be the same as the request … must be checked.
  May be the previous depth or 0 for unsupported"), **"Set pixel order"
  tag 0x00048006** (u32 state: **0x0 = BGR, 0x1 = RGB**; "the response
  may not be the same as the request so it must be checked"), **"Get
  pitch" 0x00040008** and the allocate/geometry tags R0436 already uses.
- **The model / HAL as they stand:** `src/hal/rpi4/am_fb_rpi4.c`
  (`expand_12_to_xrgb8888`: `c|c<<4` per 4-bit channel, then `r8 |
  g8<<8 | b8<<16` — R in the LOW byte, VERIFIED on the board at R0436
  despite requesting pixel order RGB), `am_fb_rpi4.h`
  (`AM_FB_RPI4_REQ_DEPTH 32u`, the documented format contract),
  `include/aminds/am_display_sink.h` (the board-agnostic boundary — a
  12-bit Display-Representation line in; **unchanged by this release**),
  `tests/machine/test_display_sink.c` (the host mock — it byte-checks
  the 12-bit LINES reaching the sink against `am_chipset_display_line`;
  it does NOT test the board's pixel format, which is HAL-internal — so
  this release does not touch it).
- **Measurement:** `research/Platform_Output_Cost/findings.md` (the
  display cost is memory-bandwidth-bound: the efficient batchable fill
  cost the same as the naive per-pixel one) and `lever_comparison.md`
  (the projection and the decision to take Lever A first).

## Findings

### F-16-1 — The cost is store bandwidth; halving the bytes attacks it directly

The R-PO measurement is decisive: `+fb` efficient (wide, batchable
stores) = `+fb` naive (per-pixel volatile) = 117/118 — the store
*bandwidth* to the framebuffer, not the instruction count, is the cost.
At 32-bpp the framebuffer is **912 × 313 × 4 = 1,141,824 bytes/frame**;
at 16-bpp it is **912 × 313 × 2 = 570,912** — exactly halved. R0440
proved that routing those bytes through a DRAM-backed DMA staging buffer
makes it *worse* (the bytes cross DRAM twice); writing half as many
bytes, on the direct draw, is the opposite and the honest lever.

### F-16-2 — RGB565 is lossless for OCS 4:4:4 (zero fidelity exposure)

The Display Representation is 12-bit, 4 bits per channel (4096 colours).
RGB565 has R:5, G:6, B:5. The 4→5 and 4→6 expansions below are
**injective** — 16 distinct 4-bit inputs map to 16 distinct outputs per
channel — so all 4096 OCS colours map to 4096 distinct RGB565 values:
**no colour is lost or merged.** (The panel could never display more than
OCS regardless.) This is why Lever A carries no §7.3 fidelity cost.

### F-16-3 — The mapping: 4→5 / 4→6 by bit replication (stated, not magic)

The even-spread expansion R0436 used for 4→8 (`c | c<<4`) generalises to
5 and 6 bits by replicating the high bits into the vacated low bits:

```
r5 = (r4 << 1) | (r4 >> 3);      /* 4 bits -> 5: top 4 = r4, low 1 = r4's MSB   */
g6 = (g4 << 2) | (g4 >> 2);      /* 4 bits -> 6: top 4 = g4, low 2 = g4's top 2 */
b5 = (b4 << 1) | (b4 >> 3);      /* 4 bits -> 5, as r5                          */
pixel16 = (uint16_t)((r5 << 11) | (g6 << 5) | b5);   /* RGB565 packing          */
```

0x0 → 0 and 0xF → the all-ones maximum in every channel (an even spread,
the exact property `c|c<<4` had). The arithmetic is host-testable and
will be asserted host-side, as R0440 asserted its XRGB8888 mapping.

### F-16-4 — The mailbox request, and what must be re-verified on the board (D4)

Request depth 16 (Set depth 0x48005) and pixel order (Set pixel order
0x48006). Three things the firmware DECIDES, not the request, and which
are therefore a bring-up VERIFY exactly as R0436's depth/byte-order was:

1. **The granted depth.** Set-depth "may be the previous depth or 0 for
   unsupported" — the code reads back the granted depth and, if it is
   not 16, falls back (keeps 32-bpp XRGB8888, records it, the
   measurement is void).
2. **The pitch.** At 912×16bpp the natural pitch is **1,824 bytes**
   (912×2). The firmware returns the granted pitch; it may round up for
   its own alignment. The draw path uses the granted pitch (never
   `width×2`), and the whole-framebuffer flush is over `height × pitch`
   — so a pitch that is 16-aligned but not 64-aligned is harmless for
   the direct draw (no per-row cache-line dependency; the DMA path that
   would have cared is not shipped). Recorded and re-verified.
3. **The in-memory byte/bit order.** R0436 found that at 32-bpp the
   firmware laid R in the LOW byte despite a request for pixel order
   RGB. At 16-bpp the analogous question — is the granted 16-bit word
   RGB565 or BGR565, and is R in bits 15:11 or 4:0 — is settled ONLY on
   the board (the eight-band capture: a red band showing blue is the R/B
   swap, exactly R0436's tell). The code ships the RGB565 packing above
   and the capture confirms or corrects it; a `#define` selects the
   swap if the board demands it, as R0436's byte order was a one-line
   fact.

### F-16-5 — What 16-bpp does NOT change

The model (untouched by construction — `git diff` will not name
`src/machine/` or `include/aminds/`); the Display Representation and its
12-bit contract; the display sink boundary `am_display_sink.h` (12-bit
lines in); the host mock `test_display_sink.c` (it tests the boundary,
not the format); the geometry mapping (units→columns, vpos→rows,
progressive); single-buffering and the deferrals (governor, double-
buffering — the pacing release's). Only the Pi 4 framebuffer's own pixel
format and the one expansion function change.

## What Gate 1 decides (ADR-0049)

The RGB565 mapping (F-16-3), the depth-16 request and its D4 VERIFY list
(F-16-4), the updated format contract and the host test (F-16-5's
boundary stays; the format contract in `am_fb_rpi4.h` and a mapping test
change), the pre-declared target acceptance and its failure branch
(Francesco's), the final rule reading, the recorded §4.5.1 fallbacks,
and Lever B's pre-code prerequisite (the representative busy guest)
authored in parallel.
