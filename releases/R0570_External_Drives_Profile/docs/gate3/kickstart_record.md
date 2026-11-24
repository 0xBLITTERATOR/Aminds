R0570 GATE 3 - 12.7: KICKSTART 1.3 WITH THE FOUR PAL PROFILES, THE COUNTERS, THE HOST COST (ADR-0091 D1.3 (b); R-XD-NUMBERS)
==========================================================================================================================

Inputs, read IN PLACE (never written, never copied; nothing but counts, fields, free-byte totals and hashes recorded - no ROM byte, no
ADF byte, no pixel): Kickstart_v1.3_Rev_34.005_A500.rom (sha256 ee05862d...), Wb13_1.adf in DF0, "Eon (The Black Lotus) B.adf" (sha256
5eda75cb...) in DF1 where named. Evidence class [MODEL]: Kickstart 1.3's code on this project's model, not original-hardware evidence.
Command, under the lock (the evidence chain's step "kickstart"): bash releases/R0570_External_Drives_Profile/tests/host/kickstart_r0570.sh
<build> <work> K X C, the build the work tree at c856156b's content (CMake's default Debug; see (C)). The probe's PASS/FAIL rows are
D1.3 (b)'s pass conditions; every other figure is recorded, not asserted.

SUMMARY OF THE FACTS (6,000 fields of Workbench 1.3 each):
  profile / DF1 medium         ID burst field   unattached lines     attached units polled           DF1 with a diskette          free memory at 6,000 (chip + other)
  a500_pal, -                  104 on DF1-DF3   DF1-DF3: 34 falls,   -                               -                            448,624 + 438,600 = 887,224
                                                all in the burst
  a500_pal_df1, empty          104 on DF1-DF3   DF2, DF3 only in it  DF1: 150 falls after, 50 steps  -                            429,512 + 434,600 = 864,112  (-23,112)
  a500_pal_df1, Eon B          104 on DF1-DF3   DF2, DF3 only in it  DF1: 220 falls after            CHNG* cleared at field 486;   429,296 + 434,264 = 863,560  (-23,664)
                                                                                                     1 track read; motor on 3
  a500_pal_df1_df2, empty      104 on DF1-DF3   DF3 only in it       DF1, DF2: 150 falls each        -                            410,400 + 430,544 = 840,944  (-46,280)
  a500_pal_df1_df3, empty      104 on DF1-DF3   -                    DF1 150, DF2 150, DF3 147       -                            391,288 + 426,520 = 817,808  (-69,416)
  a500_pal_df1_df3, Eon B      104 on DF1-DF3   -                    DF1 218, DF2 150, DF3 147       CHNG* cleared at field 486;   391,072 + 426,240 = 817,312  (-69,912)
                                                                                                     1 track read
  The counters on every run: twosel 0, pbon_sel3 0 (the probe's and refexport_xd's footer alike): no boundary with two serving drives
  and no CIA-B CRA write with PBON set in any of these runs (R-XD-TWOSEL and R-XD-PBON do not fire).
  Against 2026-11-16 (47e73207, before R0563 and R0565; docs/research/osd_drives/experiment_results.txt 2): the burst is still at field
  104 with 34 falls a line; DF0's first select at field 165; free memory 887,224 (was 887,200), 864,112 with an empty DF1 (was
  864,056), 863,560 with Eon B (was 863,560), 817,808 with DF1-DF3 (was 817,832); about 23 KB a unit as then. R-XD-NUMBERS CLOSES.
  "Track reads" counts the read-DMA starts with that line alone selected: DF1's one with Eon B is Workbench reading the diskette (a
  non-Workbench disk); the Workbench volume icon of 2026-11-16 is not re-checked (no pixel enters the record, by rule).

(C) THE HOST COST, State of the Art, 3,000 fields, three runs each interleaved per round (the 2026-11-16 method, section 4), nice -n 19,
under the lock, the host otherwise idle (load ~1.0, the one exporter at 100 %):
  Debug (-O0, the evidence build):
    base         69040  68635  68698  mean  68791.0  spread 0.59 %  vs base +0.00 %
    xd_df0       69024  69213  68681  mean  68972.7  spread 0.77 %  vs base +0.26 %
    xd_df1_df3   69726  69734  70184  mean  69881.3  spread 0.66 %  vs base +1.58 %
  RelWithDebInfo (-O2, the 2026-11-16 method's optimisation):
    base         17339  17333  17340  mean  17337.3  spread 0.04 %  vs base +0.00 %
    xd_df0       17396  17464  17471  mean  17443.7  spread 0.43 %  vs base +0.61 %
    xd_df1_df3   17597  17712  17907  mean  17738.7  spread 1.76 %  vs base +2.31 %
  READING. The first series was taken on the evidence build, which is CMake's default Debug (-O0): the 2026-11-16 base was built -O2
  (docs/research/osd_drives/scratch/build_scratch.sh), so the series was repeated on a RelWithDebInfo build (-O2 -g) of the same sources
  (/home/francesco/aminds-build/r0570-g3/build-o2, configure and build logs under the evidence directory) - the -O2 series is the one the
  method compares with. At -O2: the XD build's DF0 profile costs +0.61 % (the base's own spread 0.04 %, so measurable, unlike 2026-11-16's
  +0.3 % inside a 0.28 % spread), and with DF1-DF3 attached +2.31 % (2026-11-16's v2: -0.1 %): Kickstart polls the three attached units
  (each PRB write's pins event now reaches four drives, the sense composition reads four, the recompute follows every event). Host
  figures; the board's cost is P3's (R-XD-HOTLOOP / 12.9 meanwhile open). Recorded, not asserted.

THE OUTPUT OF THE RUN, verbatim (K and X; the C series above):
  === R0570 kickstart_r0570.sh (build /home/francesco/aminds-build/r0570-g3/build; ROM sha256 ee05862d8102a084..., Eon B sha256 5eda75cb6e0e6218..., read in place) ===
    host load 3.22 3.20 2.45; refexport_xd refexport id=d305de85f19adf56ce4ab5c90ad7cd9421922813-dirty
  --- (K) Kickstart 1.3, Workbench 1.3 in DF0, 6,000 fields per run
      kickstart_r0570: profile a500_pal (ext_drives 0), 6000 fields, DF0 diskette in, DF1 diskette none
        [mem t] field 1000: free chip 453016, free other 478248, total 931264
        [mem t] field 2000: free chip 452056, free other 443096, total 895152
        [mem t] field 3000: free chip 448888, free other 419880, total 868768
        [mem t] field 4000: free chip 448624, free other 438600, total 887224
        [mem t] field 5000: free chip 448624, free other 438600, total 887224
        [mem t] field 6000: free chip 448624, free other 438600, total 887224
      DF0 (internal): select falls 3059 (fields 165..5997), identification bursts at fields:; falls outside a burst 3059; steps while selected 1964; track reads 132; motor on 5 off 5
      DF1 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF2 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF3 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
        [mem end] field 6000: free chip 448624, free other 438600, total 887224
      xd counters: twosel 0 pbon_sel3 0
        [PASS] DF1: exactly one identification burst, at field 104
        [PASS] DF1 (not attached) is selected only in its identification burst
        [PASS] DF2: exactly one identification burst, at field 104
        [PASS] DF2 (not attached) is selected only in its identification burst
        [PASS] DF3: exactly one identification burst, at field 104
        [PASS] DF3 (not attached) is selected only in its identification burst
      kickstart_r0570 a500_pal: PASS
    [PASS] (K) a500_pal, DF1 diskette -: every pass condition of D1.3 (b) holds
      kickstart_r0570: profile a500_pal_df1 (ext_drives 1), 6000 fields, DF0 diskette in, DF1 diskette none
        [mem t] field 1000: free chip 433904, free other 467656, total 901560
        [mem t] field 2000: free chip 432944, free other 446664, total 879608
        [mem t] field 3000: free chip 429776, free other 415856, total 845632
        [mem t] field 4000: free chip 429512, free other 434600, total 864112
        [mem t] field 5000: free chip 429512, free other 434600, total 864112
        [mem t] field 6000: free chip 429512, free other 434600, total 864112
      DF0 (internal): select falls 3058 (fields 165..5983), identification bursts at fields:; falls outside a burst 3058; steps while selected 1964; track reads 132; motor on 5 off 5
      DF1 (attached): select falls 184 (fields 104..5925), identification bursts at fields: 104; falls outside a burst 150; steps while selected 50; track reads 0; motor on 1 off 1
      DF2 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF3 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF1 detail: medium none, chng 1 at the end, cleared at field -1, trk_valid 0, cylinder 0
        [mem end] field 6000: free chip 429512, free other 434600, total 864112
      xd counters: twosel 0 pbon_sel3 0
        [PASS] DF1: exactly one identification burst, at field 104
        [PASS] DF1 (attached, answering) is polled after the identification: 150 select falls outside the burst
        [PASS] DF2: exactly one identification burst, at field 104
        [PASS] DF2 (not attached) is selected only in its identification burst
        [PASS] DF3: exactly one identification burst, at field 104
        [PASS] DF3 (not attached) is selected only in its identification burst
      kickstart_r0570 a500_pal_df1: PASS
    [PASS] (K) a500_pal_df1, DF1 diskette -: every pass condition of D1.3 (b) holds
      kickstart_r0570: profile a500_pal_df1 (ext_drives 1), 6000 fields, DF0 diskette in, DF1 diskette in
        [mem t] field 1000: free chip 433904, free other 472560, total 906464
        [mem t] field 2000: free chip 432944, free other 451480, total 884424
        [mem t] field 3000: free chip 432944, free other 431888, total 864832
        [mem t] field 4000: free chip 429296, free other 434264, total 863560
        [mem t] field 5000: free chip 429296, free other 434264, total 863560
        [mem t] field 6000: free chip 429296, free other 434264, total 863560
      DF0 (internal): select falls 3058 (fields 165..5975), identification bursts at fields:; falls outside a burst 3058; steps while selected 1964; track reads 132; motor on 5 off 5
      DF1 (attached): select falls 254 (fields 104..5980), identification bursts at fields: 104; falls outside a burst 220; steps while selected 2; track reads 1; motor on 3 off 3
      DF2 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF3 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF1 detail: medium in, chng 0 at the end, cleared at field 486, trk_valid 1, cylinder 0
        [mem end] field 6000: free chip 429296, free other 434264, total 863560
      xd counters: twosel 0 pbon_sel3 0
        [PASS] DF1: exactly one identification burst, at field 104
        [PASS] DF1 (attached, answering) is polled after the identification: 220 select falls outside the burst
        [PASS] DF2: exactly one identification burst, at field 104
        [PASS] DF2 (not attached) is selected only in its identification burst
        [PASS] DF3: exactly one identification burst, at field 104
        [PASS] DF3 (not attached) is selected only in its identification burst
        [PASS] DF1 with a diskette: its change latch is cleared (at field 486)
        [PASS] DF1 with a diskette: 1 track reads (read-DMA starts with DF1 alone selected) above zero
      kickstart_r0570 a500_pal_df1: PASS
    [PASS] (K) a500_pal_df1, DF1 diskette eonb: every pass condition of D1.3 (b) holds
      kickstart_r0570: profile a500_pal_df1_df2 (ext_drives 2), 6000 fields, DF0 diskette in, DF1 diskette none
        [mem t] field 1000: free chip 414792, free other 468648, total 883440
        [mem t] field 2000: free chip 413832, free other 449192, total 863024
        [mem t] field 3000: free chip 413832, free other 430208, total 844040
        [mem t] field 4000: free chip 410400, free other 430544, total 840944
        [mem t] field 5000: free chip 410400, free other 430544, total 840944
        [mem t] field 6000: free chip 410400, free other 430544, total 840944
      DF0 (internal): select falls 3098 (fields 165..5986), identification bursts at fields:; falls outside a burst 3098; steps while selected 2000; track reads 131; motor on 6 off 6
      DF1 (attached): select falls 184 (fields 104..5933), identification bursts at fields: 104; falls outside a burst 150; steps while selected 50; track reads 0; motor on 1 off 1
      DF2 (attached): select falls 184 (fields 104..5993), identification bursts at fields: 104; falls outside a burst 150; steps while selected 50; track reads 0; motor on 1 off 1
      DF3 (not attached): select falls 34 (fields 104..104), identification bursts at fields: 104; falls outside a burst 0; steps while selected 0; track reads 0
      DF1 detail: medium none, chng 1 at the end, cleared at field -1, trk_valid 0, cylinder 0
        [mem end] field 6000: free chip 410400, free other 430544, total 840944
      xd counters: twosel 0 pbon_sel3 0
        [PASS] DF1: exactly one identification burst, at field 104
        [PASS] DF1 (attached, answering) is polled after the identification: 150 select falls outside the burst
        [PASS] DF2: exactly one identification burst, at field 104
        [PASS] DF2 (attached, answering) is polled after the identification: 150 select falls outside the burst
        [PASS] DF3: exactly one identification burst, at field 104
        [PASS] DF3 (not attached) is selected only in its identification burst
      kickstart_r0570 a500_pal_df1_df2: PASS
    [PASS] (K) a500_pal_df1_df2, DF1 diskette -: every pass condition of D1.3 (b) holds
      kickstart_r0570: profile a500_pal_df1_df3 (ext_drives 3), 6000 fields, DF0 diskette in, DF1 diskette none
        [mem t] field 1000: free chip 395680, free other 470648, total 866328
        [mem t] field 2000: free chip 394720, free other 443096, total 837816
        [mem t] field 3000: free chip 394720, free other 420144, total 814864
        [mem t] field 4000: free chip 391288, free other 426520, total 817808
        [mem t] field 5000: free chip 391288, free other 426520, total 817808
        [mem t] field 6000: free chip 391288, free other 426520, total 817808
      DF0 (internal): select falls 3101 (fields 165..5976), identification bursts at fields:; falls outside a burst 3101; steps while selected 2000; track reads 131; motor on 7 off 7
      DF1 (attached): select falls 184 (fields 104..5943), identification bursts at fields: 104; falls outside a burst 150; steps while selected 50; track reads 0; motor on 1 off 1
      DF2 (attached): select falls 184 (fields 104..5974), identification bursts at fields: 104; falls outside a burst 150; steps while selected 50; track reads 0; motor on 1 off 1
      DF3 (attached): select falls 181 (fields 104..5918), identification bursts at fields: 104; falls outside a burst 147; steps while selected 49; track reads 0; motor on 1 off 1
      DF1 detail: medium none, chng 1 at the end, cleared at field -1, trk_valid 0, cylinder 0
        [mem end] field 6000: free chip 391288, free other 426520, total 817808
      xd counters: twosel 0 pbon_sel3 0
        [PASS] DF1: exactly one identification burst, at field 104
        [PASS] DF1 (attached, answering) is polled after the identification: 150 select falls outside the burst
        [PASS] DF2: exactly one identification burst, at field 104
        [PASS] DF2 (attached, answering) is polled after the identification: 150 select falls outside the burst
        [PASS] DF3: exactly one identification burst, at field 104
        [PASS] DF3 (attached, answering) is polled after the identification: 147 select falls outside the burst
      kickstart_r0570 a500_pal_df1_df3: PASS
    [PASS] (K) a500_pal_df1_df3, DF1 diskette -: every pass condition of D1.3 (b) holds
      kickstart_r0570: profile a500_pal_df1_df3 (ext_drives 3), 6000 fields, DF0 diskette in, DF1 diskette in
        [mem t] field 1000: free chip 395680, free other 471480, total 867160
        [mem t] field 2000: free chip 394720, free other 449672, total 844392
        [mem t] field 3000: free chip 394720, free other 424384, total 819104
        [mem t] field 4000: free chip 391072, free other 426240, total 817312
        [mem t] field 5000: free chip 391072, free other 426240, total 817312
        [mem t] field 6000: free chip 391072, free other 426240, total 817312
      DF0 (internal): select falls 3061 (fields 165..5994), identification bursts at fields:; falls outside a burst 3061; steps while selected 1964; track reads 132; motor on 6 off 6
      DF1 (attached): select falls 252 (fields 104..5975), identification bursts at fields: 104; falls outside a burst 218; steps while selected 2; track reads 1; motor on 3 off 3
      DF2 (attached): select falls 184 (fields 104..5998), identification bursts at fields: 104; falls outside a burst 150; steps while selected 50; track reads 0; motor on 1 off 1
      DF3 (attached): select falls 181 (fields 104..5962), identification bursts at fields: 104; falls outside a burst 147; steps while selected 49; track reads 0; motor on 1 off 1
      DF1 detail: medium in, chng 0 at the end, cleared at field 486, trk_valid 1, cylinder 0
        [mem end] field 6000: free chip 391072, free other 426240, total 817312
      xd counters: twosel 0 pbon_sel3 0
        [PASS] DF1: exactly one identification burst, at field 104
        [PASS] DF1 (attached, answering) is polled after the identification: 218 select falls outside the burst
        [PASS] DF2: exactly one identification burst, at field 104
        [PASS] DF2 (attached, answering) is polled after the identification: 150 select falls outside the burst
        [PASS] DF3: exactly one identification burst, at field 104
        [PASS] DF3 (attached, answering) is polled after the identification: 147 select falls outside the burst
        [PASS] DF1 with a diskette: its change latch is cleared (at field 486)
        [PASS] DF1 with a diskette: 1 track reads (read-DMA starts with DF1 alone selected) above zero
      kickstart_r0570 a500_pal_df1_df3: PASS
    [PASS] (K) a500_pal_df1_df3, DF1 diskette eonb: every pass condition of D1.3 (b) holds
  --- (X) refexport_xd's footer counters, Workbench 1.3, 6,000 fields
      a500_pal (script -): exit 0; xd: twosel=0 pbon_sel3=0; END fields 6000 total 9df3d9665b2b2e92; 
    [PASS] (X) a500_pal: refexport_xd ran and printed its footer line
      a500_pal_df1 (script df1_eonb): exit 0; xd: twosel=0 pbon_sel3=0; END fields 6000 total 1d8c3348b2cfc20d; E 0 0 20 applied <eon_b.adf> 
    [PASS] (X) a500_pal_df1: refexport_xd ran and printed its footer line
      a500_pal_df1_df2 (script -): exit 0; xd: twosel=0 pbon_sel3=0; END fields 6000 total a6f51319244fdbdb; 
    [PASS] (X) a500_pal_df1_df2: refexport_xd ran and printed its footer line
      a500_pal_df1_df3 (script df1_eonb): exit 0; xd: twosel=0 pbon_sel3=0; END fields 6000 total e02dff84734694c2; E 0 0 20 applied <eon_b.adf> 
    [PASS] (X) a500_pal_df1_df3: refexport_xd ran and printed its footer line
    [PASS] (X) a script naming df2 on a500_pal_df1 is a script error: exit 2, 'script: event 0 names df2, which the machine profile a500_pal_df1 does not have'
    [PASS] (X) an unknown --machine-profile is refused: exit 2, 'machine profile: unknown a500_pal_df9 (a500_pal | a500_pal_df1 | a500_pal_df1_df2 | a500_pal_df1_df3)'
  --- (C) the host cost: State of the Art, 3,000 fields, three runs each, interleaved (ms; host load at start 1.00 1.07 1.44)
      base rep1 ms=69040
      xd_df0 rep1 ms=69024
      xd_df1_df3 rep1 ms=69726
      base rep2 ms=68635
      xd_df0 rep2 ms=69213
      xd_df1_df3 rep2 ms=69734
      base rep3 ms=68698
      xd_df0 rep3 ms=68681
      xd_df1_df3 rep3 ms=70184
  R0570 KICKSTART: PASS

THE -O2 TIMED SERIES, verbatim (kickstart_r0570.sh <build-o2> <work> C):
  === R0570 kickstart_r0570.sh (build /home/francesco/aminds-build/r0570-g3/build-o2; ROM sha256 ee05862d8102a084..., Eon B sha256 5eda75cb6e0e6218..., read in place) ===
    host load 1.81 1.86 1.54; refexport_xd refexport id=81650c8d3f9bb6a27a086f43dc492c9a9d2f62bc-dirty
  --- (C) the host cost: State of the Art, 3,000 fields, three runs each, interleaved (ms; host load at start 1.81 1.86 1.54)
      base rep1 ms=17339
      xd_df0 rep1 ms=17396
      xd_df1_df3 rep1 ms=17597
      base rep2 ms=17333
      xd_df0 rep2 ms=17464
      xd_df1_df3 rep2 ms=17712
      base rep3 ms=17340
      xd_df0 rep3 ms=17471
      xd_df1_df3 rep3 ms=17907
  R0570 KICKSTART: PASS
