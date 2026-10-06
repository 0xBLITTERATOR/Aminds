R0528 Gate 0 scratch (research only; the trees were scratch copies of HEAD f51af04c outside the repository)
p1_prototype.patch      the prototype against HEAD (src, include, tools): caller-owned presentation log, producer, drain, RESET flag, inline drain on a full log (-DAM_PRES_INLINE_FULL), instrumentation under RX_PRES_STATS
run_set.sh              the three-title exporter run (manifest, rows, raw audio, barrier file with groups); x1_identity.txt, x9_inline_full.txt: the cmp results
timeit.sh, x3_timing_host.log   X3, the host cost
pict.c, pict_full.sh    X4, the board's picture hosted: the real fb_on_line, MODE_H (HEAD) against MODE_N (the log); results in the Release Document / S3.4
mkrom.py                X5/X6, the RESET-loop test ROM (no Kickstart content): `python3 mkrom.py <nops> <out.rom>`
x5_machine_member_patch.py   X8, the machine-owned log that the tests' frame limit refused
r0528_*.log             the sweeps (S1), the first run with histogram, the ctest runs
