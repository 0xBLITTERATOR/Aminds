R0571 Gate 3 - T-HASH (R0522 T3 on the XD machine; DF0 Workbench 1.3, DF1 Eon B, the other ADF State of the Art; read in place). Second run, after the recorded fix of the capture rewrite (the first run: 4 PASS, the rewrite FAIL)
=== R0571 T-HASH: R0522's T3 method on the XD machine, DF1 connected with a power-on diskette (spec 13.8) ===
  [PASS] the harness ran the board's loop on a500_pal_df1 (rc 0) over 40894 boundaries, 1899473 steps
  [PASS] board_compare.sh with the DF1 ADF: 'PASS over 131 fields (script 13259 events, host 133 fields) - NOT ADMISSIBLE (dirty build)' (exit 0)
  [PASS] the DF1 ADF replaced by another: 'REFUSED: ADF df1: the capture's [BM] df1 medium_id 'c173d5ed938f151c', the ADF's 3e93d8e3c0661e2f' (exit 2)
  [PASS] the DF1 ADF omitted: 'REFUSED: the capture has 1 [BM] df line(s) and 0 extra ADF(s) were given' (exit 2)
  [PASS] the [XD] line naming a500_pal_df1_df2: not PASS, 'FAIL at field 0: board (frame 0, serial 2, 312 barriers, fold 4c70565883fd2a2f) host (frame 0, serial 2, 312 barriers, fold 74fe6e3201136a19)' (exit 1; F-HASH-PROF)
  [PASS] an inconsistent [XD] line: 'REFUSED: the [XD] line names external=2 with profile a500_pal_df1' (exit 2)
T-HASH: PASS
exit=0
