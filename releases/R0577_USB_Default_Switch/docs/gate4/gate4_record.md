# R0577, Gate 4: the sitting S3, read (2026-12-02)

## Boot 2 (H+U, the Oracle): PASS, by the reader
- `board_compare_exit.sh`: "PASS over 15962 fields (script 43081 events, host 15964 fields)", EXIT 0 (`r0577_s3_h.cmp.out.txt`).
- `read_s3.py` (`reading_s3_final.txt`): BOOT 2 PASS. ORACLE PASS with its coverage (every user-kind line compared; quiet phase 4,683 fields, >= 2,500); U-IDLE and MOUNT-RECORD hold (the three mount lines at field 0); the receiver's two interfaces `notjoy`; drained; TORN 0 of 63. His h1-h8 "SI".
- HP3 (HK10) CONFIRMED, HP4, HP5, HP7 CONFIRMED.

## Boot 1 (F): PASS under his rule "b: valgono i due log insieme"
Written by hand from the two readings; the table is `boot1_combined.md`. The reader prints INVALID (SKIPPED-STEP) on each log alone, as decided before the sitting; no FAIL line in either (`reading_s3_first_with_h.txt`, `reading_s3_final.txt`).
- HP1 CONFIRMED on both logs (RULE-L 11 and 14 windows, 0 violated).
- HP2 (the USB keyboard drives the F1/F2 tabs and a swap into DF1) is printed NOT-REACHED by the reader, because each boot 1 is skipped in part. Read by hand on the criterion of `read_s3.py:1033` from the first log: the menu opened 7 times; the four choices by their request lines (b Wb13_Shell_R0573.adf, d prova_r0572.adf into DF1, e Wb13_mio.adf, f Bubble Bobble.adf); a REWOUND line after each DF0 choice (4); DF1's swap eject, load and insert; his q3, q4, q5, q9 "SI". The second log adds b, e and f (XENON.ADF) with their resets, q3-q5 "SI". **HP2 CONFIRMED, by hand.**
- HP6 CONFIRMED on the second log (the Competition Pro enumerated twice, q15, q16 "SI").

## Not proven, as put to him
The DF1 swap followed by XENON, the pad unplug and the final wait, in sequence; q9 from the first boot only.

## S3 VERDICT
**PASS** (boot 1 PASS under his rule b, boot 2 PASS). The reader's own line reads "S3 VERDICT INVALID" on either pairing, because each boot 1 log carries a declared skip; the PASS is this record's, under his decision.
