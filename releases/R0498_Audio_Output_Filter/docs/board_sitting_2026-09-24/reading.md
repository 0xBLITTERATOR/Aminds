# `r0498-bench`, 2026-09-24 — Francesco's reading, and what the capture adds

**Francesco, verbatim:** *"OK r0498-bench, gli scoppiettii sono dovuti alla
demo non ci sono più i buchi ma persiste la ratio<100"*.

## 1. The three readings he gives

- **The crackle: attributed to the demo's own material, not to Aminds.**
  R0498's question is answered. The unfiltered zero-order-hold staircase
  the host measured (11,272 steps > 4,000 → 0 on the shipped code) is
  gone from his ear; what remains he judges to be in the source. **A1's
  five-pole filter did what it was implemented to do.**
- **The gaps stay gone.** R0496's control holds on a second image —
  the ADR-0036 A2 fix is not workload- or image-specific.
- **`ratio` < 100 persists**, which is benchmark 1 and is the
  optimisation programme's whole objective. No surprise, but now with a
  board capture behind it.

## 2. The reading in the capture he did not name, and it is the one that matters

`lead_min_us` **accumulates monotonically across the heavy phase**:

| t | `bplcon0` | `ratio` | `late` | `lead_min_us` | `fill_min` | `rs_step` |
|---|---|---|---|---|---|---|
| 175 | `$4000` | **100** | 0 | **+2,010** | 2,126 | 65,422..65,589 |
| 180 | `$2000` | 99 | 43 | −31,223 | 686 | 64,500..65,601 |
| 185 | `$2000` | **94** | **250** | −358,381 | 372 | 64,299..64,479 |
| 190 | `$2000` | **94** | **250** | −682,041 | 405 | 64,320..64,377 |
| 195 | `$2000` | **94** | **251** | −1,016,625 | 382 | 64,305..64,376 |
| 200 | `$6400` | **94** | 250 | **−1,343,160** | 300 | 64,253..64,670 |
| 205 | `$6400` | **118** | 251 | −1,333,140 | 1,131 | 64,785..66,847 |
| 210 | `$6400` | 113 | 192 | −583,528 | 4,613 | 66,847 |
| 215 | `$6400` | **100** | **0** | **+599** | 2,394 | 65,593..66,847 |

**The two instruments agree, and that is a genuine cross-check.** At
`ratio` 94 a field takes 100/94 = 1.064 × its budget, i.e. **+1,277 µs**.
The capture's own lead moves −327,158 µs over 250 fields between t=185
and t=190 — **−1,309 µs per field**. `ratio` and `lead_min_us` are
independent instruments and they land within 2.5 % of each other. The
accumulated deficit reaches **−1.34 seconds**.

**The causal chain, end to end, and every link is in this one capture:**
`ratio` 94 → each field runs ≈ 1.3 ms long → the lead accumulates to
−1.34 s over 20 s → the audio ring drains from 2,126 to **300** and the
resampler compresses `rs_step` to **64,3xx**, well under the nominal
65,536 → at the phase's end the governor repays the debt at **118 / 113**
→ lead returns to **+599** and `late` to **0**.

**Two things follow.**

**(a) The audio survived a 1.34-second accumulated deficit without a
single underrun.** `fill_min` bottomed at 300 and never reached 0; no
gap was heard. R0496 plus R0489's window plus A1's filter hold under a
load far worse than the one that originally broke them. That is a
stronger result for R0496 than the quiet case was.

**(b) The 118 / 113 is R-PERF2, unchanged and now fully traced.**
Francesco's own words on it — *"a real Amiga never does this"* — and
**ADR-0052 Amendment A2 is still PROPOSED and unratified**. This capture
is the clearest evidence yet of what A2 would bound: the repayment is not
a glitch, it is the governor discharging a debt the capture measures
exactly.

## 3. One point worse than `r0496-bench`, and I am not attributing it

`r0496-bench` (2026-09-24) read **99 / 95 / 95 / 95** and **98** at
t=200. `r0498-bench` reads **99 / 94 / 94 / 94** and **94** at t=200.

**One point, and three candidate causes that this capture cannot
separate:** R0497 (the bring-up stages built out — should not touch
steady state), **R0498's filter** (unconditional per-tap work on the
machine path; the host measures it at 0.30 % over 5,533,125 calls), and
board run-to-run variation, which has never been quantified for `ratio`.

**The instrument that would separate them already exists and is already
owed: the `r0498-stage` boot (ADR-0045 A1.5).** It reads the R-PO ladder
with and without the audio path, against busy+output ≥ 1.15× (ADR-0052).
**Until it is read, the one point stays unattributed and R0498 does not
freeze.** No claim is made here that the filter caused it.
