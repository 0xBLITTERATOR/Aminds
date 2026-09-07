# R0441 — Implementation specification: the 16-bpp framebuffer (RGB565)

**Authority (§11.1):** ADR-0049 (RATIFIED 2026-09-07) > this spec > the
tests > the code. Nothing here touches `src/machine/`, `include/aminds/`,
the display-sink boundary, or the host mock `test_display_sink.c` — the
model side is untouched by construction.

## 1. `src/hal/rpi4/am_fb_rpi4.c/.h` — the sink

### 1.1 The mapping (ADR-0049 D1)

Add, beside `expand_12_to_xrgb8888` (which STAYS — the fallback needs
it, C-1):

```c
/* R0441 (ADR-0049 D1): 12-bit OCS 4:4:4 -> RGB565, by bit replication.
 * Lossless for OCS: each channel expansion is injective and the fields
 * are disjoint (R 15:11, G 10:5, B 4:0), so 4096 OCS colours -> 4096
 * distinct RGB565 values. 0x0->0, 0xF->max per channel. The in-memory
 * byte/bit order the firmware grants is a bring-up VERIFY (D2 item 3);
 * AM_FB_RPI4_RGB565_SWAP selects BGR565 if the board demands it, as
 * R0436's 32-bpp R-in-low-byte was a one-line fact. */
static uint16_t expand_12_to_rgb565(uint16_t c)
{
    uint32_t r4 = (uint32_t)((c >> 8) & 0xFu);
    uint32_t g4 = (uint32_t)((c >> 4) & 0xFu);
    uint32_t b4 = (uint32_t)(c & 0xFu);
    uint32_t r5 = (r4 << 1) | (r4 >> 3);
    uint32_t g6 = (g4 << 2) | (g4 >> 2);
    uint32_t b5 = (b4 << 1) | (b4 >> 3);
#ifndef AM_FB_RPI4_RGB565_SWAP
    return (uint16_t)((r5 << 11) | (g6 << 5) | b5);      /* RGB565 */
#else
    return (uint16_t)((b5 << 11) | (g6 << 5) | r5);      /* BGR565 */
#endif
}
```

### 1.2 The draw path selects by GRANTED depth (C-1)

`fb_on_line` (and the R0436 bands stage's per-line write) branch on
`fb->depth`: at 16, convert with `expand_12_to_rgb565` and store a
`uint16_t` at `row + x*2`; otherwise the existing `expand_12_to_xrgb8888`
and the `uint32_t` at `row + x*4`. Both expansions and both store widths
remain; neither is hard-coded. `n = min(units, width)` unchanged; the
`row` base is `fb->base + vpos * fb->pitch` (the GRANTED pitch, never
`width * bpp`).

### 1.3 The depth request and the granted-depth read-back (C-2, D2)

`am_fb_rpi4_init` requests **depth 16** (Set depth 0x48005) and pixel
order (Set pixel order 0x48006), and **reads the granted depth word back
from the mailbox response into `fb->depth`** — replacing today's
`fb->depth = AM_FB_RPI4_REQ_DEPTH;` (`am_fb_rpi4.c:307`), which echoes
the request. `AM_FB_RPI4_REQ_DEPTH` becomes **16** (the header format
contract, D3). If the granted depth is neither 16 nor 32, or the
allocate is implausible, keep the existing refusal; if it grants 32 not
16, `fb->depth == 32` and 1.2 automatically selects the XRGB8888 path
(the fallback is the depth branch, not a separate flag). The granted
depth/pitch/pixel-order are exposed for `main.c` to print.

### 1.4 `am_fb_rpi4.h` — the format contract (D3)

`#define AM_FB_RPI4_REQ_DEPTH 16u  /* RGB565 (R:5 G:6 B:5); the granted
depth is read back into am_fb_rpi4_t.depth — fall back to 32-bit
XRGB8888 if the firmware refuses 16 */`. The header states the RGB565
layout and that consumers read `fb->depth`/`fb->pitch`, never a
hardcode. `am_fb_rpi4_flush` unchanged (whole-buffer, `height*pitch`).

## 2. `src/hal/rpi4/main.c` — the stages (D8, m-5)

- The R0436 bands stage prints `[R0441] fb: granted depth=<16|32>
  pitch=<...> order=<RGB|BGR> path=<rgb565|xrgb8888 fallback>` after the
  field. The eight bands are the D2-item-3 byte/bit-order VERIFY (a red
  band showing blue = R/B swap → set `AM_FB_RPI4_RGB565_SWAP`).
- The R-PO stage prints, without conflating them: **D4's ship gate**
  (`+fb16+audio ≥ 120` at identical workload, else not shipped) AND
  **D5's RTF-3 rule** (≥ 1.25× closes; 1.24-1.25× Francesco's margin;
  below the 1.24× band opens Q-DN-COST). The validity criterion (none
  flat within ±1, none below 124) stays.

## 3. Host test (D3)

A new `releases/R0441_Display_16bpp/tests/host/test_rgb565.c`, run inside
`verify` via `tools/check_rpi4_driver_syntax.sh` (R0440's precedent),
compiling the sink freestanding and asserting: `expand_12_to_rgb565`
gives the four sample colours (0x000→0x0000, 0xF00→0xF800, 0x0F0→0x07E0,
0x00F→0x001F, 0xFFF→0xFFFF), each channel's expansion is **injective**
over its 16 inputs, and the composite is injective over a sample of OCS
colours; and that at `fb->depth==32` the XRGB8888 path is unchanged
(guards the fallback). The boundary host mock `test_display_sink.c` is
NOT touched (it tests the 12-bit line, not the format).

## 4. Verification (Gate 3/4)

`cmake --build build --target verify` green with no golden/model-suite
change (`git diff --stat` touches only `src/hal/rpi4/`, `tools/`, the
release folder); both cross builds green; `sizeof(am_machine_t)`
unchanged; the shipped kernel is NOT byte-identical (the sink changed) —
record its new size/sha256.

## 5. The representative busy guest (ADR-0049 D6) — parallel, its own record

Authored alongside Gate 3, NOT gating it, with its own research record
(not this release's `docs/`): a busy guest with a NON-uniform playfield —
`tests/execution/busy.c`'s sibling with **BPL1MOD −40** (or a per-frame
BPL1PT reload) so the bitplane fetches real data every line instead of
running into zeroed RAM (F-2) — and its own committed golden under
`am68k_timed_check`. Lever B (Q-DN-COST) stays closed to code until
`den_tick`'s in-window cost is re-measured on this guest.

## 6. Out of bounds

The model; the sink boundary and its host mock; double-buffering / swap /
governor (ADR-0044 D3 deferrals); interlace; the audio path; the R0440
DMA path; Lever B's code; the §4.5.1 fallbacks.
