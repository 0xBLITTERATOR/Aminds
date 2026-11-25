R0571 Gate 3 - T-RX (300 fields; ROM and ADFs read in place). Second run, after the recorded restatement of X2 (the first run: X2 FAIL, all three first barriers distinct)
=== R0571 T-RX: refexport_xd --adf-df1 (spec 13.9), 300 fields ===
  [PASS] X1 --adf-df1 and the field-0 script give the same 300 F lines and END (END fields 300 total 389e23c8b9c36bf0)
  [PASS] X2 the first barrier: --adf-df1's (f4acfb5e981162fe) differs from DF1 empty (1d8e248e75c68a3c) and from the field-0 script's (6485785e3a6155fc), whose event is applied after the first step (E 0 0 20 applied; F-RX)
  [PASS] X3 the manifest's 'adf df1 sha256 ... medium_id=c173d5ed938f151c', equal to oracle fnv and sha256 of the ADF
  [PASS] X4 --adf-df1 with a500_pal: exit 2, 'adf df1: not in the machine profile'
  [PASS] X5 refexport_xd (a500_pal) and refexport_new: manifests byte-identical over 300 fields (bc098cc053825fe6...)
T-RX: PASS
exit=0
