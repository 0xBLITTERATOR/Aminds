#!/usr/bin/env python3
# run as: python3 -I arithmetic.py
# R0541 Gate 0 - the arithmetic the record rests on, from [read] inputs (named in the comments). Nothing here is a measurement.
POOL = 256                      # ADR-0079 D2.4 (ratified): the record queue is 256 deep
SLOT = 6680; ROW = 3680         # sizeof am_den_record_t / am_den_row_t (layout_offsets.out)
PEAK = 229                      # lines closed by one step, State of the Art, host (ADR-0072 Context 6; ADR-0066 A1 R-0068-FIFO)
FROZEN_STEP = 585               # R0522's frozen test closes 585 lines in one step (ADR-0079 D2.4)
FLOOR_BLIT = 1155               # ADR-0066 D2: "at least 577-1,155 line ends in one step": a floor, not a ceiling (ADR-0079 BL-1)
print("closed records a %d-slot pool holds with one open: %d" % (POOL, POOL - 1))
print("pending at a step's start (<= 1, ADR-0066 D4) + a %d-line step: %d  (slack to %d: %d)" % (PEAK, 1 + PEAK, POOL - 1, POOL - 1 - (1 + PEAK)))
for n in (FROZEN_STEP, FLOOR_BLIT):
    print("a %d-line step with Denise replaying nothing during it: at least %d line-start waits of the full-queue kind" % (n, n - (POOL - 1)))
print("rows: D undelivered rows against a ring of D+1 = %d rows; next power of two (ADR-0066 A1.D2 (a) asserts one): %d" % (POOL + 1, 512))
print("memory: records %d B; ring %d rows = %d B; ring 512 rows = %d B" % (POOL * SLOT, POOL + 1, (POOL + 1) * ROW, 512 * ROW))
# time base: CNTFRQ 54 MHz (SMP_FREQ_DEFAULT, smp_layout.h), cycles per tick 27.91 (R0537/R0538 captures; 1.507 GHz)
F = 54_000_000; CPT = 27.91
md_p99 = 101_376                # R0537 Workbench 1.3 md p99 bin edge, cycles (releases/R0537_Line_Profile/docs, table of Denise p50/p99)
md_p50_lo, md_p50_hi = 48_128, 56_320
print("one replay at its measured p99 bin edge: %d cycles = %.1f us = %.0f ticks" % (md_p99, md_p99 / (F * CPT) * 1e6, md_p99 / CPT))
for name, delta_ticks in (("Delta = 100 ms", F // 10), ("Delta_lock = 1 ms", F // 1000)):
    print("%s = %d ticks = %d cycles" % (name, delta_ticks, int(delta_ticks * CPT)))
print("Delta / p99 replay = %.0f x; allowing a clock throttled to 600 MHz (x%.2f) and a cold restart (x4): %.0f x" % ((F // 10) / (md_p99 / CPT), 1507.0 / 600.0, (F // 10) / (md_p99 / CPT) / (1507.0 / 600.0) / 4))
# the field-end wait: one replay latency once a field of 312 lines
LINES = 312
print("wrap wait (O1): one replay at p50 %d-%d cycles once a field = %.0f-%.0f cycles a line averaged over %d lines" %
      (md_p50_lo, md_p50_hi, md_p50_lo / LINES, md_p50_hi / LINES, LINES))
# the tripwire window: 5 s of machine time = 250 fields; a print voids 32 fields (BAR_TAINT, smp_bar.c:60); table SSPSSPSSPSSPPPPP is 8 S + 8 P
FIELDS = 250; TAINT = 32
base = FIELDS - TAINT
print("window: %d fields, one status print voids %d: %d counted, %d of each class (8/16)" % (FIELDS, TAINT, base, base // 2))
for extra in (0, 1, 2):
    c = FIELDS - TAINT * (1 + extra)
    print("  with %d extra print(s): %d counted, %d of each class" % (extra, c, c // 2))
print("proposed minimum counted fields: 80 of each class: tolerates one extra print (%d) and not two (%d)" % ((FIELDS - 2 * TAINT) // 2, (FIELDS - 3 * TAINT) // 2))
# the cross-check's granularity: ticks of a counted window of 80 fields of >= 20 ms
w_ticks = 80 * int(0.020 * F)
print("cross-check: a window of 80 fields is >= %d ticks; a +-1 tick read at each of %d field ends is <= %.2e of the window" % (w_ticks, 2 * 80, 2 * 80 / w_ticks))
print("a 5%% uncounted wait would move the PMCCNTR/CNTPCT ratio by 5e-2: %.0f x the granularity bound" % (5e-2 / (2 * 80 / w_ticks)))
