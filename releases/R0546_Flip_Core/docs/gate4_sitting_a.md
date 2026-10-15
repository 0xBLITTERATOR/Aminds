# R0546, Gate 4: reading of sitting (a), boot 1 (calibration), 2026-10-15

Read by the session (Sonnet, as ADR-0084 Q10 sets for Gate 4), from Francesco's capture and photographs of 2026-10-15. Rules: ADR-0084 D9-D12.2, SPEC 9.3 and 10, applied as written. rho = 16 rows, a ruler tick read to the quarter, "agree" = range of at most 32 rows, all fixed before any photograph was read. **Nothing here is applied to code (that is Part B); annotation A-1 below is a proposal for run sheet (b), where Francesco may veto.** Boot 2 (measurement boot M) has not been done; the measurement reading is not part of this document.

## Inputs (names and hashes only; photographs are not copied into the repository)

- Capture `logs/r0546_a1_cal.log`, sha256 `f0b195c475dcd76dc27e70e28f8114edf630d20875e15e01c90139149799e43a` (94 lines; banner `r0546-bench-c`, `flip-core=on flip-cal=on`).
- 64 photographs `logs/r0546_a_foto/_1072899.JPG` to `_1072962.JPG`; the step of each is the `STEP nn` label on screen; sha256 of every file in `docs/gate4_sitting_a_evidence/photo_sha256.txt`. No photograph of step 0 was taken (the 64 are all sweep steps, 3 or 4 per step, 20 steps).
- The reading CSV `docs/gate4_sitting_a_evidence/photos.csv` (`photo,step,kind,rows`), written by the session after viewing every one of the 64 photographs against the ruler.
- Scripts `tests/host/flip_cal_reading.py` and `flip_cal_reading_2.sh` at branch head 1d148fba (sha256 in `readers_agreement.txt`). Run as `cal <capture> photos.csv --step0-seen 5`; `--firmware-same` is NOT given (his word is not yet received, see Open items).

## What the photographs show (the reading)

Every photograph is a whole frame of one buffer (the stripes' phase and the letter agree; the stripe starting at column 48 is white for "B", black for "A"); none shows a `band` (no seam in any photograph).

| steps (phi_1, us) | photographs | read |
|---|---|---|
| 1-7 (-10,000 .. -4,000) | 899-922 (3 or 4 per step) | B, B, B |
| 8 (-3,000) | 923, 924, 925 | 924 A, 925 A; **923 `unreadable`**: a blended frame (the letter shows both an A and a B, the stripes are grey gradients: the exposure straddled alternating A and B frames; the step is one where the latch lies near a post, SPEC 9.1's "not periodic" step). The CSV has no `mixed` photograph kind; I recorded it as `unreadable`. It changes nothing: two photographs read A, so the step class is A. |
| 9 (-2,000) | 926, 927, 928 | A, A, A |
| 10-20 (-1,000 .. +9,000) | 929-962 (3 per step, 4 at step 20) | B (all) |

Step classes: 1-7 B, **8 A, 9 A**, 10-20 B; 20 of 20 steps readable. I read each photograph once; the outcome does not depend on any row (no edge), so the ruler reading (rho) was not exercised.

## Validity (D10)

- **VA1 capture complete: yes** (the 20 step lines, the table with its 20 lines and `table end`, one repeated step 1 after the table; picocom's trailer present; no FATAL or WARNING line; every step line has `fmis=0 hfail=0`). **The firmware clause is pending his word** ("il firmware è lo stesso?", run sheet (a)); the script prints it as PENDING.
- **VA2 `throttled=0x00000000`** on all 41 step lines (steps and table). Temperature 47.2 to 53.5 C.
- **VA3 readable steps 20 of 20** (at least 16).

The sitting is valid, conditional on his firmware word.

## The grant and step 0

`grant virt_h=2560 buffers=5 height=512 pitch=2560` (6 x 512 = 3,072 rows were requested, per D9.1). Step 0, both rounds: `y=0:0 y=512:512 y=1024:1024 y=1536:1536 y=2048:2048 y=2560:2048`. The firmware honours offsets up to 2,048 (five buffers) and **clamps y = 2,560 to 2,048** (the 5th "5" screen at offset 2,560 is not reachable). Five buffers are therefore granted and honoured: **N_max = 5**, and the grant of exactly five **is not a stop** (D4.1, F-3 a).

**Francesco's observation explained.** Buffers 0 and 1 show the letters A and B, buffers 2, 3, 4 the digits "2", "3", "4", buffer 5 would show "5" (SPEC 9.1). Offsets 0, 512, 1,024, 1,536, 2,048 show A, B, 2, 3, 4; the sixth offset, 2,560, is clamped by the firmware to 2,048 and so shows **"4" a second time** instead of "5". His sequence "A, B, 2, 3, 4, A, B, 2, 3, 4" (two rounds, the 4 lasting two slots) is exactly this; the missing "5" is a measurement (the firmware does not give a sixth buffer), not a failure: his "KO" came from a run-sheet wording error since corrected. `--step0-seen 5` is therefore his word as reported (five distinct screens: A, B, 2, 3, 4), and N_max = min(5, 5) = 5. Two small points of his report I cannot tie to a rule and only record: "Step 0:A (dura pochissimo)" in the first round, and "STEP1:A" at the start of his list: all three photographs of step 1 read B, so I took "STEP1:A" as the beginning of his enumeration of the step labels, not as a reading of the picture (if he meant that step 1 showed an A, it contradicts the three photographs; he may say).

## Outcome (D11): O2

Readers, run on the same inputs, **byte-identical output** (`reader1_py.out` = `reader2_perl.out`, both exit 0; `readers_agreement.txt`):

- O1 search: no edge was read (no `band` step), so there is no line to fit: not O1 (edges read 0).
- **O2:** X = the readable steps reading A, band or mixed = {8, 9}, a circular span of 2 steps. **L_max = ceil((s_max + J) / 1,000 us) = ceil((2,000 + 1,907) / 1,000) = 4**; 2 <= 4: **O2**. First step of X in circular order: step 8, phi_1,first = -10,000 + 1,000 x 7 = **-3,000 us**.
- J = (fskew max - fskew min) + frt max = (0 - 0) + 1,907 = **1,907 us**; s_max = 2,000 us (every `fsp` is 2000/2000).
- O2 is not vacuous (that needs J above about 7.9 ms).

**Stops (D10): none.** S1 not fired (five buffers granted and honoured). S2 not fired (`anchored period_us=19999`, inside [19.5, 20.5] ms; `hrt` measured, maximum 17 us, 2 x 17 = 34 us, far below 12 ms). S3 does not apply (O1 only). S4 not fired (classified; valid sitting). The one extra sitting is not needed.

## The D11 numbers the rules derive (annotation A-1, a proposal for run sheet (b); not applied to code)

| number | rule (D11) | computation | value |
|---|---|---|---|
| N | min(N_max, granted rows / 512), D4.1 | min(5, 2,560 / 512) | **5** |
| phi (O2) | phi_1 of the first step of X, minus J, reduced into [-10,000, +9,999] | -3,000 - 1,907 | **-4,907 us** |
| b | O1 only | not defined in O2 | n/a |
| n_1 (O2) | fixed 100 (D5.3) | | **100**; cost 1 / (12 x 100) = 1/1,200 (0.083 %) |
| H_guard | the smallest whole millisecond not below 2 x `hrt` max; above 12 ms is S2 | 2 x 17 us = 34 us | **1 ms** |
| L_late (F2) | O2: P / 2 | 20,000 / 2 | **10,000 us** |
| F3 `fanc` maximum | O2: printed, not bounded | | not bounded (the largest `fanc` printed is 41 us, step 1, the first re-anchor after 24 s) |
| hold margin m | fixed in D4.5, not derived (SPEC 10) | the hold is `t_reply + 2P + m` | m = **1 ms** (hold 41 ms from the reply) |
| health period, `fstall`, teardown wait, stack bound, `hage_ms` bound, VA3 | fixed in D11, not derived here | | 1 s; 50 fields; 100 ms; 2,048 bytes; 2 s after t = 30 s; 16 of 20 |

In O2 phi sets latency only (a latched display is whole at any phi); the hold is the same.

The numbers are provisional until the firmware word completes VA1. They are not "set" in any source; Part B applies them after Francesco's veto window (SPEC 10, "set by the session by the rules of D11, Q7 (a)").

## Unusual or worth his eye (nothing judged)

- **`fskew` 0/0/0/0 on every step: expected (Gate 3 deviation D-3).** `fskew` is the issue instant of the A post minus its target, in whole microseconds, computed by integer division of the counter difference (`smp_flip_worker_main.c`, `fw_post`: `sk = (ti - target) / mf`). The worker spins on the counter and issues at the first reading at or after the target, a few counter ticks (18.5 ns each) late, so the quotient is 0 (and a negative sub-microsecond value also truncates to 0, so `early` cannot count it). It is a true sub-microsecond reading, not a missing measurement; but it means the fskew term of J contributes nothing, and J = `frt` max alone. Of note: the histogram's p50 and p99 are printed as 0 too.
- **Round trips.** `frt` min/p50 = 84-85 us on every step; p99 592-1,196 us; max 1,300-1,907 us (J = 1,907 us, step 1). The mailbox call is normally about 85 us and has a heavy tail up to about 1.9 ms (R0510's 1,846 us, now seen at the offset call). `hrt` (the health query) 14-17 us. Under O2 the tail costs only the width of L_max (4 steps) and phi's -J; the picture showed no seam anywhere.
- **`fL`** (the shortest call-to-return time of the step's vsync-tag calls, D-3, open item O-1): it is not a stable latency. From step 2 it falls by about 1,000 us a step (7,904, 6,908, 5,907, ... 1,907 at step 8), wraps at step 9 to 20,906 and goes on down to 9,908 at step 20; `phi + fL` is constant within 8 us modulo 20,000 (about 18,906 or -1,094) for steps 2-20. Step 1 (19,943, with `fanc` 41) does not follow it. So fL tracks where each step's re-anchor call lands in the period, not a property of the tag. I draw no conclusion from it; nothing reads it (O-1 stands).
- **Photograph 923** (step 8): blended, recorded `unreadable`, see above. No other photograph was unreadable or ambiguous; no photograph shows a band.
- **Step 0 duration.** "A (dura pochissimo)" in the first round is outside what any rule reads.
- **A latch estimate is not made here.** X = {8, 9} means a latch inside the 2 ms after phi_1 = -3,000 and -2,000 (A posted before it and B after it); nothing in D11 sets a latch in O2 and I set none.

## Open items

1. **Firmware word** (VA1's clause): not yet received; the readers print PENDING. If his word says the firmware changed, the sitting is invalid (D10) and is the one extra sitting.
2. Boot 2 (the measurement boot) is not done; run sheet (b) cannot carry the measured figures until it is.
3. His "STEP1:A" phrase (above), if it was meant as a reading of step 1.
4. Part B applies annotation A-1 (SPEC 10: ADR-0084 `docs/adr_0084.md` annotation, B1 commit, run sheet (b) box "Valori fissati dalla seduta (a)") only after he has had the veto and the firmware word is in.

**Open item 3 closed (2026-10-15):** Francesco, verbatim: "STEP1:A\" è stato un errore". The phrase "STEP1:A" in his first report was a slip, so the photographs stand: step 1 reads B. Nothing in the reading changes.

## Open items 1, 2 and 4 closed (2026-10-15, recorded at Gate 3 part B, Opus)

1. **Firmware word (VA1), received:** Francesco, verbatim, *"si non ho mai cambiato il firmware"*. VA1 holds; the sitting is valid without condition.
2. **Boot 2 (the measurement boot M), done by Francesco on 2026-10-15.** Capture `logs/r0546_a2_m_sota.log`, sha256 `b98f197fa70bea89f3d8036f233047294f0d5571425d59eb2fa0b9772200cda7` (appended to `capture_sha256.txt`). It ran to t = 260 s, 52 status lines, `ratio=100` on every one, `throttled=0x00000000` on every one, no `FATAL` and no `WARNING`, the three `[R0546]` boot lines in order (grant ok `virt_h=2560`, started `nbuf=5 cut=0 phi=0 m=1000`, anchored `period_us=19999`); facts in `m_capture_facts.txt`. **Both readers (`flip_cal_reading.py measure`, `flip_cal_reading_2.sh measure`) exit 0 with byte-identical output** (`m_reader1_py.out`, `m_reader2_perl.out`, `m_readers_agreement.txt`): `cdrop + fdrop + frep` = **1,070 of 13,020 cuts (8.22 %) over the whole run** and **161 of 1,753 (9.18 %) over the finale t = 220-255 s**, measured at *phi* = 0 with the cut off. Nothing is judged (D9.7). Two things worth his eye, recorded only: the largest window `frt` maximum over the run is 3,887 us (above the sweep's 1,907 us; under O2 a late reply costs latency, never a tear, D12.3 F2), and the middle number of ` wk=` (core 2's count) is 0 on every status line (Gate 3 part A open item O-9: core 2 runs the flip worker, not R0535's `wfe` idle loop).
4. **Annotation A-1 is applied** in `docs/adr/0084-flip-core.md` (section "Annotation A-1") and in the constants (commit B1 of Gate 3 part B); the numbers are this document's proposal, unchanged. They go into run sheet (b)'s box, where he may veto them before he boots.
