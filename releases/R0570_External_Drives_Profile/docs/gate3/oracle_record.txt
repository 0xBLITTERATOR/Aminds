R0570 GATE 3 - 12.2, 12.3, 12.4 (THE DF0 PROFILE IN THE XD BUILD) AND 12.8 (DETERMINISM)
======================================================================================

Runner: releases/R0570_External_Drives_Profile/tests/host/oracle_r0570.sh <build> <work> [G T D], under flock -x
/home/francesco/aminds-build/.timing.lock, TMPDIR=/home/francesco/aminds-build/tmp; the build: the work tree at c856156b's content (its
exporters report "id=d305de85...-dirty": the build tree was configured before the commit, and nothing under src, include, tools or
CMakeLists.txt changed between that build and c856156b). The ROM and the diskettes read in place; rows, audio and barrier files deleted
once compared (their sha256 kept); the 24-byte barrier form (the barrier hash, the chain of the eight groups) - runner 81650c8d.
History (recorded): the first chain's Oracle step was stopped by PID at its first title when the disk (2.4 GB free) could not hold the
88-byte barrier files; the runner was made frugal and the step rerun whole (the run below).

READING:
  (G) the XD build's DF0 profile (refexport_xd --machine-profile a500_pal): every F line and END equal golden/ on State of the Art
      (12,800), Capricorn One (12,000) and Workbench 1.3 (6,000);
  (O) oracle frames and oracle audio against the Frozen Reference: VERDICT PASS at epsilon 0 on the three (every field exact);
  (M) its manifest is refexport_new's byte for byte on the three (spec 10.3);
  (H) its barrier stream is refexport_new's, cmp-identical, at every barrier: 4,006,295 (SotA), 3,755,160 (Capricorn), 1,877,895 (WB);
  (T) the per-cycle bus trace (42,210,257 / 83,527,686 / 96,764,057 granted CPU cycles), the rows-and-samples stream and the end state:
      equal digests, default library against aminds_machine_xd_check, from power-on to Workbench's quiescence (5,000) and over 3,000
      fields of each demo; with AM_EXT_DRIVES_CHECK the merged word's invariant held at EVERY colour clock's entry (an abort otherwise)
      and the DF0-alone equality after every step (292,662,207 / 28,436,482 / 29,598,827 steps, 0 violations);
  (D) 12.8 - the FIRST run's cores rows FAILED (below, kept): its criterion demanded the cores run's barrier file and manifest equal to the
      serial one's WHOLE; they differ only at the end - the cores run has ONE more barrier and its footer line "barriers N writes M"
      differs, the F lines equal. cores_end_r0570.sh then showed the SAME on the DEFAULT libraries (refexport_new against refexport_cores,
      nothing of R0570 in them): the cores exporter ends its run one line advance later (the field end is delivered behind Denise,
      ADR-0085), and the serial barrier stream is a byte PREFIX of the cores one. A test-authoring error of the criterion (record T8),
      corrected to "the serial stream is a byte prefix of the cores one, and the manifests are identical but for the footer line"; (D)
      rerun whole on the three external-drive profiles: two serial runs cmp-identical at every barrier and in manifest (and equal to the
      first run's sha256s), the cores schedule equal to the serial one at every barrier the serial run has. PASS.

=== the Oracle step (G, T and the first D), verbatim ===
  === R0570 oracle_r0570.sh (build /home/francesco/aminds-build/r0570-g3/build; refexport id=d305de85f19adf56ce4ab5c90ad7cd9421922813-dirty; ROM sha256 ee05862d8102a084..., read in place) ===
    host load 0.95 2.32 1.72
    [PASS] (G) state_of_the_art: refexport_xd's DF0 profile, 12800 F lines equal golden/state_of_the_art/manifest.txt line by line
    [PASS] (G) state_of_the_art: END equal (END fields 12800 total 09a5e6c63064033b)
    [PASS] (O) state_of_the_art: oracle frames, the XD DF0 profile against the Frozen Reference: SUMMARY fields 12800 exact 12800 admitted 0 failed 0 rows differing 0 admitted 0 rejected 0 VERDICT PASS 
    [PASS] (O) state_of_the_art: oracle audio, the XD DF0 profile against the Frozen Reference: SUMMARY fields 12800 exact 12800 admitted 0 failed_exact 0 failed_spectral 0 samples 14209827 differing 0 admitted 0 rejected 0 worst_band 0.00 dB (field 0, 0 Hz) VERDICT PASS 
    [PASS] (M) state_of_the_art: refexport_xd --machine-profile a500_pal's manifest is refexport_new's byte for byte (12819 lines, sha256 f93e3365ba537b07...)
    [PASS] (H) state_of_the_art: the barrier files are cmp-identical (96151112 B, 4006295 barriers, sha256 f7c0e0322932afa78e58b2582f7b9613c0414583defab0bb15f5b8dc5a14accd)
    [PASS] (G) capricorn_one: refexport_xd's DF0 profile, 12000 F lines equal golden/capricorn_one/manifest.txt line by line
    [PASS] (G) capricorn_one: END equal (END fields 12000 total 77d72ec8c0a8a87f)
    [PASS] (O) capricorn_one: oracle frames, the XD DF0 profile against the Frozen Reference: SUMMARY fields 12000 exact 12000 admitted 0 failed 0 rows differing 0 admitted 0 rejected 0 VERDICT PASS 
    [PASS] (O) capricorn_one: oracle audio, the XD DF0 profile against the Frozen Reference: SUMMARY fields 12000 exact 12000 admitted 0 failed_exact 0 failed_spectral 0 samples 13319083 differing 0 admitted 0 rejected 0 worst_band 0.00 dB (field 0, 0 Hz) VERDICT PASS 
    [PASS] (M) capricorn_one: refexport_xd --machine-profile a500_pal's manifest is refexport_new's byte for byte (12018 lines, sha256 4f10774ccf793dd5...)
    [PASS] (H) capricorn_one: the barrier files are cmp-identical (90123872 B, 3755160 barriers, sha256 db8986609add3bf8811edf5996ffd85bdae9638d2388dce52391e4776da870df)
    [PASS] (G) workbench_13: refexport_xd's DF0 profile, 6000 F lines equal golden/workbench_13/manifest.txt line by line
    [PASS] (G) workbench_13: END equal (END fields 6000 total 9df3d9665b2b2e92)
    [PASS] (O) workbench_13: oracle frames, the XD DF0 profile against the Frozen Reference: SUMMARY fields 6000 exact 6000 admitted 0 failed 0 rows differing 0 admitted 0 rejected 0 VERDICT PASS 
    [PASS] (O) workbench_13: oracle audio, the XD DF0 profile against the Frozen Reference: SUMMARY fields 6000 exact 6000 admitted 0 failed_exact 0 failed_spectral 0 samples 6660658 differing 0 admitted 0 rejected 0 worst_band 0.00 dB (field 0, 0 Hz) VERDICT PASS 
    [PASS] (M) workbench_13: refexport_xd --machine-profile a500_pal's manifest is refexport_new's byte for byte (6013 lines, sha256 2b6c8bc971e4b286...)
    [PASS] (H) workbench_13: the barrier files are cmp-identical (45069512 B, 1877895 barriers, sha256 4104ee6bd39f6b07106fa1824758761a1657fb6bd7df8b38aee78761df98b2ed)
      workbench_13 (5000 fields): default: T 4d9ecfd47ba7ec78 D 9a4e6a2a858a2e41 E eea74f49edf39579 records 42210257 dropped 0 steps 292662207 df0_alone_violations 0
      workbench_13 (5000 fields): XD:      T 4d9ecfd47ba7ec78 D 9a4e6a2a858a2e41 E eea74f49edf39579 records 42210257 dropped 0 steps 292662207 df0_alone_violations 0
    [PASS] (T) workbench_13: the per-cycle bus trace, the stream and the end state of the XD DF0 profile equal the default library's over 5000 fields; the merged word equalled DF0's boundary after every step and the check build's invariant held at every colour clock
      state_of_the_art (3000 fields): default: T 7ea57eb3dda47118 D 2b0fe025ed2b0019 E 6d44ee3ac4612eac records 83527686 dropped 0 steps 28436482 df0_alone_violations 0
      state_of_the_art (3000 fields): XD:      T 7ea57eb3dda47118 D 2b0fe025ed2b0019 E 6d44ee3ac4612eac records 83527686 dropped 0 steps 28436482 df0_alone_violations 0
    [PASS] (T) state_of_the_art: the per-cycle bus trace, the stream and the end state of the XD DF0 profile equal the default library's over 3000 fields; the merged word equalled DF0's boundary after every step and the check build's invariant held at every colour clock
      capricorn_one (3000 fields): default: T e1e361a66ae49f63 D 44604d889036d1d0 E 76d2839f6bf4e12e records 96764057 dropped 0 steps 29598827 df0_alone_violations 0
      capricorn_one (3000 fields): XD:      T e1e361a66ae49f63 D 44604d889036d1d0 E 76d2839f6bf4e12e records 96764057 dropped 0 steps 29598827 df0_alone_violations 0
    [PASS] (T) capricorn_one: the per-cycle bus trace, the stream and the end state of the XD DF0 profile equal the default library's over 3000 fields; the merged word equalled DF0's boundary after every step and the check build's invariant held at every colour clock
    [PASS] (D) a500_pal_df1 (DF1 df1_eonb): two runs identical at every barrier (1877895 barriers, sha256 2d1ff3f30a3435d4265b9b9b10c85decba427373859e6ca7a7576da3bb9f266c) and in manifest; xd: twosel=0 pbon_sel3=0
  cmp: EOF on <work>/det1.a500_pal_df1.bar after byte 45069512, in line 239038
    [FAIL] (D) a500_pal_df1: the cores run differs from the serial one ()
    [PASS] (D) a500_pal_df1_df2 (DF1 -): two runs identical at every barrier (1877895 barriers, sha256 64dce4a3c942b7751d54a4ae519a2da62b6aa022689743a7a12c1aef398f3ae2) and in manifest; xd: twosel=0 pbon_sel3=0
  cmp: EOF on <work>/det1.a500_pal_df1_df2.bar after byte 45069512, in line 238851
    [FAIL] (D) a500_pal_df1_df2: the cores run differs from the serial one ()
    [PASS] (D) a500_pal_df1_df3 (DF1 df1_eonb): two runs identical at every barrier (1877895 barriers, sha256 fe8b1aaf2b2af85c30f59d41fccc2085b6fc5ef4f0242ad29100bbefe7ac5960) and in manifest; xd: twosel=0 pbon_sel3=0
  cmp: EOF on <work>/det1.a500_pal_df1_df3.bar after byte 45069512, in line 238563
    [FAIL] (D) a500_pal_df1_df3: the cores run differs from the serial one ()
  R0570 ORACLE: FAIL

=== cores_end_r0570.sh (the run-end measurement), verbatim ===
  === R0570 cores_end_r0570.sh (build /home/francesco/aminds-build/r0570-g3/build; host load 1.07 1.02 1.20) ===
      DEFAULT (refexport_new / refexport_cores, the DF0 machine, no AM_EXT_DRIVES): serial 1877895 barriers (sha256 4104ee6bd39f6b07106fa1824758761a1657fb6bd7df8b38aee78761df98b2ed), cores 1877896 barriers (sha256 637003fed1bde7cdff11d8f7463e32ca18d1b3e63ed36c84fd0f24ba5ffb11de)
      DEFAULT (refexport_new / refexport_cores, the DF0 machine, no AM_EXT_DRIVES): manifest diff: < barriers 1877895 writes 13668856 > barriers 1877896 writes 13668901 
    [PASS] DEFAULT (refexport_new / refexport_cores, the DF0 machine, no AM_EXT_DRIVES): the serial barrier stream is a byte prefix of the cores one (1877895 of 1877896 barriers equal; 1 more at the cores run's end)
    [PASS] DEFAULT (refexport_new / refexport_cores, the DF0 machine, no AM_EXT_DRIVES): the manifests are identical but for the footer line 'barriers N writes M' (6000 F lines equal)
      XD a500_pal_df1, Eon B in DF1 (refexport_xd / test_cores_xd_export): serial 1877895 barriers (sha256 2d1ff3f30a3435d4265b9b9b10c85decba427373859e6ca7a7576da3bb9f266c), cores 1877896 barriers (sha256 455339c058004a1fb553863b8a8d02f1fe9676e79136a8891fd2deb806fd415f)
      XD a500_pal_df1, Eon B in DF1 (refexport_xd / test_cores_xd_export): manifest diff: < barriers 1877895 writes 14001772 > barriers 1877896 writes 14001817 
    [PASS] XD a500_pal_df1, Eon B in DF1 (refexport_xd / test_cores_xd_export): the serial barrier stream is a byte prefix of the cores one (1877895 of 1877896 barriers equal; 1 more at the cores run's end)
    [PASS] XD a500_pal_df1, Eon B in DF1 (refexport_xd / test_cores_xd_export): the manifests are identical but for the footer line 'barriers N writes M' (6000 F lines equal)
  R0570 CORES END: PASS

=== (D) rerun with the corrected criterion (oracle_r0570.sh ... D), verbatim ===
  === R0570 oracle_r0570.sh (build /home/francesco/aminds-build/r0570-g3/build; refexport id=d305de85f19adf56ce4ab5c90ad7cd9421922813-dirty; ROM sha256 ee05862d8102a084..., read in place) ===
    host load 1.11 1.52 1.46
    [PASS] (D) a500_pal_df1 (DF1 df1_eonb): two runs identical at every barrier (1877895 barriers, sha256 2d1ff3f30a3435d4265b9b9b10c85decba427373859e6ca7a7576da3bb9f266c) and in manifest; xd: twosel=0 pbon_sel3=0
    [PASS] (D) a500_pal_df1: the cores schedule (aminds_machine_cores_xd) equals the serial one at every barrier the serial run has (1877895 of the cores run's 1877896; the cores run's end one line later, as the default libraries' is) and in manifest but for the footer line
    [PASS] (D) a500_pal_df1_df2 (DF1 -): two runs identical at every barrier (1877895 barriers, sha256 64dce4a3c942b7751d54a4ae519a2da62b6aa022689743a7a12c1aef398f3ae2) and in manifest; xd: twosel=0 pbon_sel3=0
    [PASS] (D) a500_pal_df1_df2: the cores schedule (aminds_machine_cores_xd) equals the serial one at every barrier the serial run has (1877895 of the cores run's 1877896; the cores run's end one line later, as the default libraries' is) and in manifest but for the footer line
    [PASS] (D) a500_pal_df1_df3 (DF1 df1_eonb): two runs identical at every barrier (1877895 barriers, sha256 fe8b1aaf2b2af85c30f59d41fccc2085b6fc5ef4f0242ad29100bbefe7ac5960) and in manifest; xd: twosel=0 pbon_sel3=0
    [PASS] (D) a500_pal_df1_df3: the cores schedule (aminds_machine_cores_xd) equals the serial one at every barrier the serial run has (1877895 of the cores run's 1877896; the cores run's end one line later, as the default libraries' is) and in manifest but for the footer line
  R0570 ORACLE: PASS
