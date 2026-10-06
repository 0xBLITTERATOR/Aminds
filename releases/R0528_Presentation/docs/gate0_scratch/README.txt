R0528 Gate 0 scratch (research only; the trees were scratch copies of HEAD f51af04c outside the repository)
p1_prototype.patch      the prototype against HEAD (src, include, tools): caller-owned presentation log, producer, drain, RESET flag, inline drain on a full log (-DAM_PRES_INLINE_FULL), instrumentation under RX_PRES_STATS
run_set.sh              the three-title exporter run (manifest, rows, raw audio, barrier file with groups); x1_identity.txt, x9_inline_full.txt: the cmp results
timeit.sh, x3_timing_host.log   X3, the host cost
pict.c, pict_full.sh    X4, the board's picture hosted: the real fb_on_line, MODE_H (HEAD) against MODE_N (the log); results in the Release Document / S3.4
mkrom.py                X5/X6, the RESET-loop test ROM (no Kickstart content): `python3 mkrom.py <nops> <out.rom>`
x5_machine_member_patch.py   X8, the machine-owned log that the tests' frame limit refused
r0528_*.log             the sweeps (S1), the first run with histogram, the ctest runs

Revision 2 (2026-10-06, after blind Gate 2 attempt 1, B1; logs logs/r0528_rev2_*):
x10_wrapspan.c, x10_wrapspan_head.txt   X10, the wrap-spanning census on HEAD's in-clock machine (the Gate 2 reviewer's program, run again unchanged): steps that deliver window rows after a wrap, two-wrap steps, parity at the wrap against the step's end
x11_pict_forms.c, x11_compare.py, x11_classify.py, x11_run.sh, x11_run2.sh, x11_pict_forms.txt   X11/X12: the board's picture under three wirings (H HEAD; D8 = Form C; A and AF = Form H), per-flip row hashes compared row by row; the kinds of difference; the clock carried in the log (-DCLOCKCHECK)
x12_clock_in_log.patch   X12, the one-word clock prototype (against the Gate 0 prototype's am_present.h and am_bus.c)
x13_input_integration_sim.txt   X13, tests/check_input_integration.sh run unamended against scratch copies of main.c with each form's edit: clause (3) passes, clause (2) fails (spec section 4)
