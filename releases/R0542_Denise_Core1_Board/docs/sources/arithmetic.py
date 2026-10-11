# R0542 Gate 0 - the arithmetic of docs/gate0_research.md, from values READ in ratified texts and committed records (each constant names its source).
# Run as: python3 -I arithmetic.py  (writes nothing; arithmetic.out is its recorded output)
CNTFRQ = 54_000_000                 # smp_layout.h SMP_FREQ_DEFAULT; the board's CNTFRQ
CYC_PER_TICK = 150_714_000 / 5_400_000   # ADR-0080 D10.3: Delta = 5,400,000 ticks = 150,714,000 cycles
HZ = CYC_PER_TICK * CNTFRQ
print("1 tick = %.3f cycles; the core's clock in these units = %.0f Hz" % (CYC_PER_TICK, HZ))
# -- Delta, Delta_lock, the reading rule (ADR-0080 D10.3, Amends row 16)
delta_t, dlock_t = 5_400_000, 54_000
print("Delta = %d ticks = %.1f ms = %d cycles; Delta_lock = %d ticks = %.2f ms" % (delta_t, delta_t / CNTFRQ * 1e3, round(delta_t * CYC_PER_TICK), dlock_t, dlock_t / CNTFRQ * 1e3))
rule_t = delta_t // 100
print("worst-replay reading rule: Delta/100 = %d ticks = %.2f ms = %d cycles" % (rule_t, rule_t / CNTFRQ * 1e3, round(rule_t * CYC_PER_TICK)))
p99 = 101_376   # R0537: the Denise md p99 bin edge on Workbench 1.3 (ADR-0080 D10.3)
print("R0537's p99 bin edge %d cycles = %.1f us = %.0f ticks; the rule is %.1f x that; Delta is %.0f x that" % (p99, p99 / HZ * 1e6, p99 / CYC_PER_TICK, rule_t * CYC_PER_TICK / p99, delta_t * CYC_PER_TICK / p99))
# -- why a bracket round the whole worker call cannot read a worst REPLAY: a step closes up to 229 lines (ADR-0079 D2.4); the worker replays them in one run
print("a worker run of 229 queued records at R0537's Capricorn One p50/p99 (48,128/56,320 cycles): %.2f ms / %.2f ms (the reading rule is %.2f ms)" % (229 * 48_128 / HZ * 1e3, 229 * 56_320 / HZ * 1e3, rule_t / CNTFRQ * 1e3))
print("records of 48,128 cycles that fit in the 1 ms rule: %.1f" % (rule_t * CYC_PER_TICK / 48_128))
# -- the forced-wait delay (ADR-0080 D14: uniform in [0, 2^17) cycles, mean 65,536 cycles = 43 us)
top = 2 ** 17
print("forced-wait delay: 2^17 cycles = %d; in 54 MHz ticks %.2f; so a delay uniform over 0..4,696 ticks spans %.0f cycles (mean %.0f cycles = %.1f us); one tick = %.1f ns" % (top, top / CYC_PER_TICK, 4696 * CYC_PER_TICK, 4696 * CYC_PER_TICK / 2, 4696 * CYC_PER_TICK / 2 / HZ * 1e6, 1e9 / CNTFRQ))
print("mean delay against a measured replay (R0537 Capricorn One p50 48,128 cycles): %.2f x" % (top / 2 / 48_128))
# -- the tripwire window (ADR-0079 D5, R0541 G0 4.13): a status window is 250 fields, a print voids 32
fields, taint = 250, 32
print("counted fields per window: %d, per class %d; one extra print: %d per class; two: %d (minimum 80)" % (fields - taint, (fields - taint) // 2, (fields - taint - 32) // 2, (fields - taint - 64) // 2))
# -- the instrument's own cost on core 1 (inferred, not measured): one bracket = two (isb; mrs; isb) of PMCCNTR, two of CNTPCT and 2 x 6 event reads
isb_mrs = 40   # an assumed 40 cycles per synchronised read, an order of magnitude [inferred]
per_replay = 2 * isb_mrs + 2 * isb_mrs + 12 * 10
print("bracket cost per replay, assumed: %d cycles = %.2f %% of a 48,128-cycle replay" % (per_replay, per_replay / 48_128 * 100))
# -- [BF] volume: one line a step in which on_frame fired; a PAL field is 20 ms
bf = 50 * 48
print("[BF] volume: about %d B/s (50 fields a second, an assumed 48-byte line) against the link's 11,520 B/s at 115,200 baud 8N1 and the 4.5 KB/s of [BH] and status lines (ADR-0070 D4)" % bf)
# -- the bar and its margin, restated (ADR-0079 D5.8)
bar = 96_450
print("bar %d cycles = %.1f us a line; the prediction T_P 76-81 k plus 1-3 k leaves margin %d (%.1f %%) from 81,308" % (bar, bar / HZ * 1e6, bar - 81_308, (bar - 81_308) / 81_308 * 100))
# -- the memory the cores image adds (the compiler's figures: p_size.out, p_offsets.out)
print("bss: 6,257,344 - 2,682,560 = %d bytes; am_machine_t 5,060,736 - 1,486,032 = %d bytes" % (6_257_344 - 2_682_560, 5_060_736 - 1_486_032))
