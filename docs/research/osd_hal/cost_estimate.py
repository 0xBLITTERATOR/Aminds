#!/usr/bin/env python3
"""OSD-HAL research (2026-11-16): COMPUTED, NOT MEASURED. What compositing an
OSD panel into each presented buffer would cost core 0, scaled from the one
board measurement of the same kind of work: the display sink's draw R
(fb_on_line, 7 instructions a pixel, one LUT load and two stores a pixel at
LACE clear), R0537's board profile scaled to 672 columns by R0562's Gate 0
(docs/research/r0562_core0_hal/evidence/numbers_out.txt: R = 4,142-4,567
cycles a line, B = 96,450 cycles a line). Everything below is that rate
applied to a different pixel count; the blend factor is an ASSUMPTION."""
B = 96450.0                 # cycles a line at 1.5 GHz (r0562 gate0_findings.md:11)
LINES = 312.5               # lines a PAL field (same source)
R_LO, R_HI = 4142.0, 4567.0 # the draw, cycles a line, 666 pixels x 2 rows (LACE clear)
STORES = 666 * 2            # stores a line of the draw
per_store = (R_LO / STORES, R_HI / STORES)
print("draw rate: %.2f-%.2f cycles a stored pixel (LUT load + store)" % per_store)

def panel(name, w, h, factor=1.0):
    px = w * h
    lo = px * per_store[0] * factor / LINES
    hi = px * per_store[1] * factor / LINES
    print("%-58s %7d px/field  %5.0f-%5.0f cycles a line = %4.1f-%4.1f %% of B  (burst %4.0f-%4.0f us if done in one line)"
          % (name, px, lo, hi, 100 * lo / B, 100 * hi / B, px * per_store[0] * factor / 1500.0, px * per_store[1] * factor / 1500.0))

print("\nopaque copy of a pre-rendered panel (load + store, same rate as the draw):")
panel("text 40 x 16 cells of 8x8 at 2x2 = 640 x 256", 640, 256)
panel("text 40 x 16 cells of 8x8 at 1x1 = 320 x 128", 320, 128)
panel("drive strip only: 4 lines x 40 cells, 2x2 = 640 x 64", 640, 64)
print("\nsame, blended over the picture (ASSUMED 2.5x: two loads, arithmetic, store):")
panel("640 x 256 blended", 640, 256, 2.5)
panel("whole presented area 672 x 512 dimmed", 672, 512, 2.5)
print("\nif Denise's draw is clipped under an opaque panel (one span test a line,")
print("not a per-pixel predicate - am_fb_rpi4.c:915-920), the panel's stores replace the draw's:")
print("  net for 640 x 256 opaque ~ 0 cycles a line (the draw skips 640 x 256 stores it would have made)")
print("\ncore 0 headroom for comparison (SIMD_PATHS_MILESTONE_STATE.md:86, R0559 acceptance):")
print("  S1 peak 96.7 %% of B on Spooky Town -> about %.0f cycles a line of headroom at the worst window" % (B * 0.033))
print("  rule L: lead_min_us >= -5000 in every window; worst read -2,546 us at t = 315")
print("\nmemory: one pre-rendered 640 x 256 XRGB8888 panel = %d bytes; an 8x8 font of 95 glyphs = %d bytes; 8x16 = %d bytes"
      % (640 * 256 * 4, 95 * 8, 95 * 16))
print("four-drive HAL buffers: medium 901,120 + mirror 901,120 per drive (am_disk_io.h:88) -> 3 more drives = %d bytes of .bss"
      % (3 * 2 * 901120))
