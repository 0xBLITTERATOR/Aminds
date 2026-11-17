#!/usr/bin/env python3
"""R0564 Gate 0, item 3 - COMPUTED, NOT MEASURED. Core 0's cost of the opaque
panel drawn INSIDE fb_on_line in place of Denise's span (proposal P-B of
gate0_findings.txt section 3), against the draw it replaces. The only measured
input is the draw's rate: R = 4,142-4,567 cycles a line for 666 columns x 2
rows at LACE clear (docs/research/osd_hal/cost_estimate.py, from R0562 Gate 0's
numbers_out.txt), i.e. 3.11-3.43 cycles a stored pixel (two loads, two stores
per column pair of rows). The render's factor is an ASSUMPTION, stated."""
B = 96450.0                     # cycles a line (r0562 gate0)
LINES = 312.5                   # lines a PAL field
HZ = 1.5e9                      # A72 clock in the shipped config
R_LO, R_HI = 4142.0, 4567.0     # the draw, cycles a line (666 columns, 2 rows)
COLS_DATA, PW, PH = 666, 640, 256   # data columns a line; panel width/height in framebuffer pixels
per_store = (R_LO / (COLS_DATA * 2), R_HI / (COLS_DATA * 2))
lines_under = PH // 2           # machine lines under the panel at LACE clear (two rows each)
stores_replaced = PW * 2 * lines_under
print("draw rate %.2f-%.2f cycles a stored pixel (measured input)" % per_store)
print("machine lines under a %dx%d panel: %d of 256 window lines; stores Denise no longer makes: %d a field"
      % (PW, PH, lines_under, stores_replaced))
print("\nmenu CLOSED: one compare and branch per drawn line (the latch is false): ~%d branches a field, < 1 cycle a line averaged"
      % 256)
print("  obligation, not a number: the two store loops' generated code must be unchanged (the F1 lesson, R0559)")
print("\nmenu OPEN, per covered line, the panel copy in place of Denise's span:")
for name, loads_per_col in (("32-bit pre-rendered row (1 load / column)", 1.0), ("8-bit index + 16-entry LUT (Denise's own shape, 2 loads)", 2.0)):
    # bound: the copy's per-column work is at most Denise's (2 loads + 2 stores) -> scale the rate by (loads+2)/(2+2)
    f = (loads_per_col + 2.0) / 4.0
    lo, hi = PW * 2 * per_store[0] * f, PW * 2 * per_store[1] * f
    dlo, dhi = PW * 2 * per_store[0], PW * 2 * per_store[1]
    print("  %-58s copy %5.0f-%5.0f vs Denise's span %5.0f-%5.0f cycles -> net %+5.0f..%+5.0f a covered line"
          % (name, lo, hi, dlo, dhi, lo - dlo, hi - dhi))
print("  (the scaling by loads is an ASSUMPTION; the bound used is 'no more than the span it replaces')")
print("\nthe render (only when the content changes), into the back panel, at ks_field on core 0:")
for name, px in (("whole panel 640 x 128 words (hires cells, 80 x 16 text)", 640 * 128),
                 ("one text row 640 x 8 words (a cursor move redraws two rows)", 640 * 8)):
    for fac in (1.0, 2.0):
        c_lo, c_hi = px * per_store[0] * fac, px * per_store[1] * fac
        print("  %-62s x%.0f: %7.0f-%7.0f cycles = %5.0f-%5.0f us" % (name, fac, c_lo, c_hi, c_lo / HZ * 1e6, c_hi / HZ * 1e6))
print("  factor x1 = the draw's rate a store, x2 = ASSUMED for the bit test and select a pixel")
print("\nreference, the shipped F1 image (docs/research/t10_spooky_b/sitting_2026-11-15/reading.md):")
print("  rule L worst window -2,546 us (t = 315) -> 2,454 us to the -5,000 us floor")
print("  S1 peak 96.7 %% of B (93,234 cycles a line, t = 40, R0559 sitting) -> %.0f cycles a line of headroom" % (B - 93234))
print("\nmemory: panel words 640 x 128 x 4 B = %d B, double-buffered %d B; catalogue 256 x 64 B = %d B; font 96 x 8 B = %d B"
      % (640 * 128 * 4, 2 * 640 * 128 * 4, 256 * 64, 96 * 8))
