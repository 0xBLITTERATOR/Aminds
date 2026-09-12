# R0460 — Gate 4: the sitting's reading (2026-09-12)

**Performed by Francesco** on the physical Raspberry Pi 4, eight boots in
the pre-declared order. The captures are in `../tests/target/`. The rule
applied below was written before the sitting
(`../specs/image_layout_policy.md` §§3–4) and nothing in it was decided
afterwards.

## 1. Validity, checked first

| pre-declared condition | reading | verdict |
|---|---|---|
| boots 1 and 8 (the same image) within ±0.02× | 11.851 s and 11.842 s — **3.207× and 3.209×**, a spread of 0.08 % | **VALID** |
| step and CCK counts identical in every boot | 26,916,013 steps and 134,782,603 CCK, all eight | **VALID** |
| `INST_RETIRED` within ±2 % of its configuration's boot-1 value | the eight readings span **0.0003 %** (34,215,934,435 to 34,216,050,099) | **VALID** — and this is the release's own premise confirmed: the images differ **only** in layout |
| a plausible IPC | 1.909 – 2.036 | **VALID** |
| `probe=ok`, every counter with its wrap count | `probe=ok` on all eight; `inst_retired` w=7, `l1i` w=2–3, `br_pred` w=1, `cycles` w31=0 | **VALID** |
| `throttled` = 0x0 | 0x0 on all eight; 30.6 °C rising to 34.0 °C | **VALID** |

**The wrap counting was not a formality.** `INST_RETIRED` wrapped **seven
times**. Read without its wraps it would have printed 4.6 × 10⁸ against
1.8 × 10¹⁰ cycles — an IPC of 0.026 — which is exactly the shape of the
reading this project threw away on 2026-09-04.

## 2. What was read

| # | image | wall clock | R0375 | IPC | `br_mis` | mispredict rate | `l1i_refill` | `l1d_refill` |
|---|---|---|---|---|---|---|---|---|
| 1 | C0 R-PO | 11.851 s | 3.21× | 1.915 | 62.03 M | **0.744 %** | 306 | 4,459 |
| 2 | C0 Kickstart | **11.144 s** | **3.41×** | **2.036** | **19.45 M** | **0.234 %** | 321 | 298 |
| 3 | C4 R-PO | 11.885 s | 3.20× | 1.910 | 62.68 M | 0.751 % | 290 | 4,353 |
| 4 | C4 Kickstart | 11.840 s | 3.21× | 1.917 | 61.16 M | 0.733 % | 327 | 274 |
| 5 | C5 R-PO | 11.890 s | 3.20× | 1.909 | 62.44 M | 0.747 % | 309 | 4,584 |
| 6 | C2 R-PO | 11.888 s | 3.20× | 1.910 | 61.84 M | 0.740 % | 300 | 4,656 |
| 7 | C5 Kickstart | 11.872 s | 3.20× | 1.912 | 62.40 M | 0.748 % | 316 | 635 |
| 8 | C0 R-PO | 11.842 s | 3.21× | 1.917 | 62.00 M | 0.744 % | 303 | 4,459 |

**Seven of the eight images are in one state and one is in another.** The
seven read 11.84–11.89 s; boot 2 reads 11.144 s, 6.3 % faster.

## 3. The attribution, by the pre-declared rule

Boot 1 against boot 2 — the same source, the same tree, the same
configuration options except the Kickstart ROM:

- **Δ wall clock: +0.707 s, +6.34 %.** Δ cycles: **1,061,418,503**.
- **The clock is not the cause.** Cycles per wall second: 1.507 GHz
  against 1.508 GHz. The board ran at the same speed and did 6 % more work.
- **The instruction side did not move.** `L1I_CACHE_REFILL` is 306 against
  321 — *fifteen fewer* in the slow boot, over an eleven-second run. It
  cannot pay for anything.
- **The data side did not move enough to matter.** L1D refills 4,459
  against 298: 4,161 more, worth 62 k cycles at the pre-declared 15 and
  832 k even at a DRAM-latency 200. Against a deficit of 1.06 × 10⁹ that
  is under a thousandth.
- **The branch predictor moved by a factor of 3.19.** 62.03 M
  mispredictions against 19.45 M: **42,578,363** more, at a rate of 0.744 %
  against 0.234 %.

**The bill, at both ends of the pre-declared range** (10–20 cycles per
mispredict):
- at 10 cycles: **426 M** — under half of Δcycles (531 M);
- at 20 cycles: **852 M** — over half.

**So, by the rule as written, the attribution is UNDETERMINED**, and it is
recorded as undetermined rather than resolved in the direction the session
would prefer. What can be said without stretching:
- the branch predictor is the **only** counter that moves at the order of
  magnitude the deficit requires — the other two move by fifteen events and
  by four thousand;
- at the middle of the range, 15 cycles, it pays 639 M, which is above
  half;
- the pre-declared consequence stands: the mechanism is a supported
  hypothesis, not a proven one, and the cost per mispredict is the thing
  the record does not have from a source (Gate 2 attempt 3, C-5).

This is nevertheless the first time the project can answer "why is this
image slower?" with a measurement instead of a guess.

## 4. The policy, by the pre-declared rule

Selectable candidates: **C0 and C4 only**.

| clause | C0 | C4 |
|---|---|---|
| 1 — not slower than C0 in R-PO | — (it is C0) | **REJECTED**: 11.885 s against 11.851 s, +0.29 %, about 3.6× the board's 0.08 % repeatability |
| 2 — its two same-source images within 1 % | **REJECTED**: 11.851 s against 11.144 s, **6.34 %** | **PASSES**: 11.885 s against 11.840 s, **0.38 %** |
| 3 — C5 within 1 % of C4, and the build assertion holds | — | **PASSES**: +0.04 % (R-PO) and +0.27 % (Kickstart); the assertion passed at build time |
| 4 — the fastest survivor | no survivors | no survivors |

**Rule 5 therefore applies: the policy is C0** — the toolchain's defaults,
16/8/4 — **declared rather than inherited**, with the residual recorded.
No candidate is adopted.

**Rule 6 could not be read.** The R-PO capacity line was to be taken on
boots 1 and 3; the captures end at `*** R0375 PASS ***`. Since no candidate
is adopted, nothing in the decision depends on it, and this is recorded as
not read rather than assumed.

**What C4 did and did not do, stated fairly.** It is the only candidate
that delivered the property this release exists for: its two images agree
to 0.38 % where the control's disagree by 6.34 %, and it holds that under
the perturbation that cost 6 % when R0459's music stage landed. It is
rejected because it pins the images to the **slow** state, and the rule —
written before the sitting, and applied to the letter — does not accept a
candidate that is slower than the control.

## 5. What the sitting establishes, beyond the policy

1. **The mechanism has a name and a number.** An image is fast or slow
   according to how often its hot loop mispredicts: 0.23 % against 0.74 %.
   Nothing else in the six counters moves.
2. **The state is a property of the whole image, not of a flag.** C2
   (`-falign-functions=64`), C4 (pinned) and C5 (perturbed) all land in the
   slow state, within 0.05 % of one another. The one fast image differs
   from its own sibling only by carrying the Kickstart ROM.
3. **Adding the instrument re-rolled the dice, and that is the honest
   reading of D6.1.** Before it, the R-PO image read 11.144 s and the
   Kickstart image 11.830 s; after it, the R-PO image reads 11.851 s and
   the Kickstart image 11.144 s. The instrument did not "cost" 6 %: it moved
   which of the two states each image sits in — which is exactly the
   phenomenon under study, now demonstrated on demand.
4. **Two candidates were never measured.** `-falign-functions=32` and
   `-falign-loops=32` were dropped at Gate 2 because Gate 0's static test
   found no support for an alignment mechanism. With the branch predictor
   now implicated, **loop and jump alignment is the family worth trying
   next** — a branch-target property, not a function-entry one. That is a
   next release, and it is registered.
