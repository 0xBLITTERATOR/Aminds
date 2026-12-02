# R0577, Gate 4: boot 1 read from two logs (his "b: valgono i due log insieme", 2026-12-02)

A rule for this sitting only, his decision (`risposte.md`). The reader `read_s3.py` reads one `--f` log per run and is not changed. This verdict is written by hand from its two readings.

| Step | Read in | Evidence |
|---|---|---|
| a (demo, rule L) | both | first: RULE-L 11 windows, 0 violated; second: 14 windows, 0 violated |
| b (menu, F2 DF1 tab, Shell + reset) | both | the choice b=Wb13_Shell_R0573.adf anchored, followed by a REWOUND line, in both readings; q3-q6 "SI" in both |
| c (five lines, Caps Lock) | both | LED acknowledged (5/5/0/0 first, 3/3/0/0 second); q7, q8 "SI" in both |
| d (DF1 swap, `dir df1:`) | first only | "DF1 swap of prova_r0572.adf: eject yes, load yes, insert yes"; q9 "SI" (first boot) |
| e (Workbench, mouse) | both | e=Wb13_mio.adf anchored, reset; q10-q12 "SI" in both |
| f (the game) | second only | f=XENON.ADF anchored, reset; q13, q14 "SI" |
| g (pad unplug, replug on the free socket) | second only | pd_mount 2, unmount 1; q15, q16 "SI" |
| h (two minutes idle, drain) | second only | DRAIN idle, KB-RING 0 bytes in flight, TORN 0 of 116 |

No FAIL line in either reading. **Boot 1: PASS under his rule b.**

Not proven in sequence, as put to him:
- the DF1 swap (prova_r0572.adf) followed by XENON, the pad unplug and the final wait. In the second log DF1 held ARKANOID.ADF throughout.
- q9 counts from the first boot only.

The first log also has a DF1 change the sheet does not have (Altered Beast, after the game did not start). It is read as information; the reader found no FAIL on it.
