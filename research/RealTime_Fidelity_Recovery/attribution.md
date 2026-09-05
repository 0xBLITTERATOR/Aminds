# Attribution — where the per-CCK cost went, and how the target session confirms it

**Research, Roadmap §6. Authorises nothing.** Branch `research/rt-fidelity`
holds the instruments; `data/` holds every raw capture named below.

## 0. Francesco's four pre-flight conditions, applied

1. **The ~47.5 s / ~0.80× figure carries nothing.** No capture exists in
   the repository; it is **hypothesis H-P1** (state file §3d, re-labelled
   at 8118cc4) with the discharge trigger "the first capture of the M1
   session, BASE image". The remediation case rests on the recorded
   R0425 figure, **1.82×** (captured, diff identical) — eroded margin —
   plus the host-proxy prediction below; whether the machine is *already*
   below 1.0× (an open §4.5.1/§17.7 violation) is what M1's first capture
   decides. The two diagnoses are kept apart throughout.
2. **Identical workload or per-CCK normalisation.** Every run in
   `data/*.csv` records the guest's instruction and CCK totals. All runs
   report 26,916,013 instructions; the CCK total is 134,782,605 up to
   R0420 and 134,782,603 from R0425 (X-C1, two colour clocks) — a 1.5 ×
   10⁻⁸ difference, and every figure below is stated per CCK anyway.
   Every engine-exclusion variant reproduced the R0375 golden and passed
   R0365's bit-identity check (`golden_identity` column): the exclusions
   change no observable of this guest, which is the condition under which
   they measure an engine's idle cost and nothing else.
3. **The M2/M3 order is an output of M1** (`milestone_proposal.md`, the
   ordering rule), and the R0374 §8 reserve is spendable once.
4. **The numeric criterion** is proposed in `dossier.md` §10.

## 1. Method, and what it costs in target sessions

**Step A — host-proxy attribution, zero sessions (done).** This
development host (Apple M1 Pro under Linux, `CPU implementer 0x61`,
four cores visible; CMake Release = `-O3`) is a validated proxy: the
R0425 target report measured the R0396→R0425 slowdown at 3.97× on this
host against 4.08× on the target, and the two absolute pairs on record
give a host→target factor of 6.47× (R0396 0.788 s vs R0377's 5.095 s)
and 6.61× (R0425 3.147 s vs 20.788 s). Two datasets were taken, each
point the median of three runs of the frozen R0362 guest through the
`timed68k` target (bit-identity asserted on every run):

- **A1, release-by-release**: a Release build at each of nineteen
  freeze commits from R0396 to R0431, in `git worktree`s
  (`data/host_bisection.csv`).
- **A2, engine-by-engine at HEAD**: the research branch's
  `AM_RESEARCH_SKIP_<ENGINE>` guards remove one engine's tick from
  `am_chipset_tick` at compile time; nine variants plus the all-skipped
  floor (`data/host_variants.csv`, one full log per variant in
  `data/host_variant_<NAME>.log`).

Precision: run-to-run spread ≤ 1.5% (three runs, median); per-item
resolution about ±0.3 ns/CCK. Observer effect: none on the machine (the
guards remove code; nothing is added to the measured path).

**Step B — target confirmation, ONE session (prepared, not run).** Twelve
images built from the same branch, each printing its own variant name,
its instruction and CCK totals and the standard configuration line
(`data/images/`, `MANIFEST.md` with sha256 and build-check counts). The
run sheet is §5. Cost: one physical session of about forty minutes.
Precision: the R0375 method's own (the generic timer at 54 MHz over a
~50 s run — better than 0.1%); thermal drift bounded by running BASE
first and last. Observer effect: none for the exclusion and build
images; the PMU images add two system-register reads before and after
the run, outside the measured window, and print `PMCEID0_EL0` so the
capture proves which events the core implements.

**Alternatives considered and not proposed.** Temporary cycle counters
read over UART inside the tick: observer effect on the very path under
measurement (a counter read per engine per colour clock is the same
order of cost as the cheaper engines), and it would need code in
`src/machine/`; the compile-time exclusions measure the same quantity by
subtraction with zero intrusion. Further intermediate *release* builds
on the target: the host series already ranks the releases, and one
session with the exclusion images answers the engine question directly,
whereas release images would cost one capture each for the same
information.

## 2. Step A1 — release by release (host proxy)

Median wall clock for 38.000 s of Amiga time; ns per colour clock; the
release's own increment.

| release | commit | content landed | median s | ns/CCK | Δ ns/CCK |
|---|---|---|---|---|---|
| R0396 | c29928e | baseline: CPU, memory, bus, trace hook (off) | 0.788 | 5.85 | — |
| R0406 | f3bf5ba | CIA pair (8520 model, E-clock, TOD) | 1.061 | 7.87 | +2.03 |
| R0407 | 642c970 | interrupt backbone (INTENA/INTREQ, derived IPL) | 1.262 | 9.36 | +1.49 |
| R0408 | b97f40e | E-synchronised access (ESYNC class) | 1.239 | 9.19 | −0.17 |
| R0409 | 06fba77 | Agnus skeleton (beam registers, DMACON, VERTB) | 1.243 | 9.22 | +0.03 |
| R0410 | 9fd921a | bitplane DMA (fetch engine, theft) | 1.374 | 10.19 | +0.97 |
| R0411 | 2826097 | Copper | 1.347 | 9.99 | −0.20 |
| R0412 | e84b4c4 | sprite DMA | 1.390 | 10.31 | +0.32 |
| R0413 | b3c39d3 | **audio DMA** (four channel state machines, every CCK) | 2.281 | 16.92 | **+6.61** |
| R0416 | aacb7f7 | disk DMA | 2.355 | 17.47 | +0.55 |
| R0417 | 4ead32c | serial UART (TX/RX every CCK) | 2.618 | 19.42 | +1.95 |
| R0418 | 2e85c47 | ports / potentiometers | 2.586 | 19.19 | −0.24 |
| R0420 | c92708d | keyboard receive model | 2.592 | 19.23 | +0.04 |
| R0425 | d644b0b | **CPU prefetch queue** (per instruction: +20 ns/instr, 5 CCK/instr in this guest) | 3.147 | 23.35 | **+4.12** |
| R0426 | 4d62c29 | Blitter | 2.774 | 20.58 | **−2.77** |
| R0427 | bf4f394 | **Denise playfield** (four hires periods per CCK; colour lookup; line publication) | 5.038 | 37.38 | **+16.80** |
| R0428 | 510652e | **Denise sprites** (eight comparators and merge per period) | 7.473 | 55.44 | **+18.07** |
| R0429 | 5181bfa | **Denise collisions** (per period) | 8.459 | 62.76 | +7.32 |
| R0431 | 413eda2 | interlace timing (step (0), the flops) | 8.495 | 63.03 | +0.27 |

Growth R0396 → R0431: **+57.2 ns/CCK (10.8×)**. Shares of the growth:
Denise (R0427–R0429) **73.7%**; audio 11.6%; CPU prefetch 7.2%; CIA +
interrupt backbone 6.2%; serial 3.4%; everything else within ±1%. The
Blitter release **reduced** the cost by 2.77 ns/CCK (R0426 moved the
derive-IPL call out of the tick body and reshaped the arbiter
predicates; the measurement is reported, the cause is a reading).
R0431's step (0) — the item ADR-0040's C-R1 asked to have measured — is
+0.27 ns/CCK on the host, within the run-to-run spread.

**The prompt's 11% / 33% / 56% split, re-labelled.** The middle band
was "Agnus + CIA" and is in fact everything from the CIAs to the
prefetch queue (R0406–R0425: +17.5 ns/CCK host, 31% of the growth); the
last band was "after R0426" and is in fact Denise minus the Blitter's
saving (+39.7 ns/CCK host, 69%). The ranking the prompt inferred (the
last band exceeds the middle one) is confirmed; its attribution to
"Blitter, Denise, input" is corrected to **Denise alone**.

## 3. What the proxy predicts for the target, and H-P1

Host→target factor: 6.47× and 6.61× at the two recorded points, mean
**6.54×**. Predictions (stated as predictions; the M1 session replaces
them):

| build | host median | predicted target wall clock | predicted ns/CCK | predicted speed |
|---|---|---|---|---|
| R0425 (measured 20.788 s — the calibration point) | 3.147 s | 20.6 s | 153 | 1.85× |
| R0426 (Blitter; "without Denise") | 2.774 s | **18.1 s** | 135 | **2.09×** |
| R0427 (Denise playfield) | 5.038 s | 33.0 s | 245 | 1.15× |
| R0428 (Denise sprites) | 7.473 s | **48.9 s** | 363 | **0.78×** |
| R0431 (HEAD) | 8.495 s | **55.6 s** | 412 | **0.68×** |

**H-P1 as labelled does not fit.** A build without Denise predicts ≈ 18
s, not ≈ 47.5 s; ≈ 47.5 s fits an **R0428-era build** (Denise playfield
and sprites in, collisions not yet) to within 3%. The likeliest reading
is that the 2026-09-03 run was made on the R0428 checkout (frozen that
day) and the "without Denise" label was wrong — in which case the
number was right and the machine has been below 1.0× since R0428. The
first M1 capture settles it either way; until then H-P1 stays a
hypothesis and the state file's row says so. **Recorded before the run
(Francesco, Prompt 3 §3.3):** the number was probably right and the
label probably wrong — the remembered session label is the weaker
artifact, and Manifest §35.8 (the project must never depend on
undocumented conversational memory) is the reason a captured number
outranks the memory of its configuration. The resolution is recorded
either way in §7. **If the prediction holds,
the current machine is at ≈ 0.68×, an open §4.5.1/§17.7 violation, and
the remediation must recover ≥ 0.57× to reach the proposed criterion of
1.25× — a 46% cut in ns/CCK.**

## 4. Step A2 — engine by engine at HEAD (host proxy)

Each variant removes one engine's tick; the saving is BASE minus the
variant. Every variant: golden identical, R0365 bit-identity passed.

| variant | median s | ns/CCK | **saved ns/CCK** | share of BASE | per-CCK shape (from the code) |
|---|---|---|---|---|---|
| BASE | 8.460 | 62.77 | — | 100% | — |
| NO_DENISE | 2.774 | 20.58 | **42.19** | **67.2%** | `den_tick`: no gate; four periods per CCK; each period `den_colour`, `den_sprites` (eight channels), `den_collide`; line published every line |
| NO_AUDIO | 7.517 | 55.77 | **7.00** | 11.2% | `aud_tick`: no gate; four channels × (`aud_arc` + slot compare) per CCK; idle arc reloads `percnt` |
| NO_SPRITE | 8.094 | 60.05 | 2.72 | 4.3% | `spr_tick`: DMACON-gated after a field-restart compare; the guest leaves SPREN off, so this is the prologue plus the gate |
| NO_SERIAL | 8.292 | 61.52 | 1.25 | 2.0% | `ser_tick`: no gate; `ser_tx` two compares, `ser_rx` interval + bit-count computed before its gate |
| NO_COPPER | 8.384 | 62.20 | 0.56 | 0.9% | `cop_tick`: `cop_claimed = 0`, restart compare, DMACON gate |
| NO_BLITTER | 8.400 | 62.32 | 0.45 | 0.7% | `blt_tick`: two stores, `blt_busy` gate |
| NO_DISK | 8.427 | 62.52 | 0.24 | 0.4% | `dsk_tick`: full gate (`dsk_active`, DMACON) |
| NO_BITPLANE | 8.499 | 63.06 | −0.29 | — | `bpl_tick`: `bpl_claimed = 0`, gate on DMACON/BPU/vertical window — within noise |
| **NO_ENGINES** (all eight skipped) | 1.521 | **11.28** | 51.49 | — | **the floor**: CPU + memory + bus + timing + CIA E/TOD ticks + POT + derive, nothing else |

Sum of the individual savings: 54.1 ns/CCK; BASE − NO_ENGINES: 51.5 —
the 2.6 ns/CCK difference is interaction (cache and branch-predictor
state shared between engines), i.e. the engines cost slightly less
together than apart. **Denise alone is two thirds of the machine's
per-CCK cost, idle.** Audio is the second and last item above 5%. The
floor (11.3 ns/CCK) is R0396's 5.85 plus the prefetch queue's 4.1 plus
about 1.3 for the CIA/POT/derive work that runs every clock regardless.

**The consequence for the levers.** On an idle machine, a Denise gate
(A1) alone would recover up to 67% of the per-CCK cost and an audio
gate (A2) another 11%; together they would bring the host figure to
about 13.5 ns/CCK (predicted target ≈ 88 ns/CCK, ≈ 3.2×). On a machine
with the display open and sound playing they recover nothing, and the
figure to beat is BASE's. That is why the ordering question (structure
vs build reserve) cannot be answered from the idle figures alone and
goes to M1's PMU data.

## 5. The M1 session — run sheet (one session, Francesco's alone; AUTHORISED 2026-09-04, Prompt 3)

**Order, and why it is this order (Francesco's Prompt 3 §2 — a decision,
not a shuffle):** the three captures on which the whole plan is
dimensioned run FIRST — capture 1 (BASE) fixes the true baseline and
settles H-P1; captures 2 and 3 (the two PMU images) settle the cost
class against the decision rule written in advance (`dossier.md` §5).
The other ten are attribution refinement: each is an independent
variant measured against the same golden and is repeatable in a later
session with nothing lost. If the sitting is cut short after three
captures, RTF-1 still has what it needs to decide the RTF-2/RTF-3
order; cut short after ten in the previous order, it might not. BASE
runs again last to bound thermal drift.

**Precondition for EVERY capture (Francesco's condition 2, restated
here rather than only in §1):** the capture's `steps` and `colour
clocks` totals must read **26916013** and **134782603**; a capture with
different totals is not comparable and is normalised per CCK only if
its own diff is identical — otherwise it is a defect, not a data point.

**Prepared images** (`data/images/`, each self-identifying; sha256 and
build-check counts in `MANIFEST.md`; every image built from
`research/rt-fidelity` at abe75b2):

| order | image | measures | expected proof of life |
|---|---|---|---|
| 1 | **BASE** | the R0431 machine; **discharges or corrects H-P1**; the host→target factor at a third point (÷ 8.495 s) | R0374's block, then the twenty lines; `RESEARCH VARIANT: BASE` |
| 2 | **PMU_SET1** | cycles, INST_RETIRED, BR_MIS_PRED, BR_PRED, L1D/L1I/L2 refills | the `PMU:` header with `PMCR_EL0.N` and the `PMCEID0_EL0` bitmap BEFORE the guest starts; if the PMU traps, the image faults before the first guest line — record and continue |
| 3 | **PMU_SET2** | MEM_ACCESS, L1D/L1I/L2 accesses, L1D/L1I TLB refills | ditto |
| 4 | NO_ENGINES | the floor | the standard lines, `NO_ENGINES` |
| 5 | NO_DENISE | Denise's idle cost | ditto |
| 6 | NO_AUDIO | audio's idle cost | ditto |
| 7 | NO_BLITTER | Blitter prologue | ditto |
| 8 | NO_SERIAL | serial's idle cost | ditto |
| 9 | O3 | the reserve, `-O3` alone — measured, not spent | the standard lines; the configuration line still says "built -O2" (the literal in `guest.c`); the `RESEARCH VARIANT: O3` line is the truth |
| 10 | O2_MCPU | the reserve, `-mcpu=cortex-a72` alone | ditto |
| 11 | O3_MCPU | both | ditto |
| 12 | O2_LTO | link-time optimisation (not in the reserve) | ditto; **build checks 11/14** — the three failures are symbol-presence checks for `memset`/`memcpy`/`snprintf`, vacuous under LTO (verified with `nm` on the ELF: the whole per-CCK path, `am_timing_tick` and `am_chipset_tick` included, has no symbol of its own — the lever's mechanism); if the image does not reach the first guest line, that is the finding |
| 13 | BASE again | thermal drift bound (capture 13 against capture 1) | as 1 |

For every capture: `picocom --baud 115200 --logfile rtf-<NN>-<IMAGE>.log
/dev/ttyUSB0`; wait for `*** R0375 PASS ***` or a failure line; then

```sh
sed -n '/^  line  1 /,/of Amiga time$/p' rtf-<NN>-<IMAGE>.log | sed 's/\r$//' > rtf-<NN>-<IMAGE>.observed
diff tests/execution/frozen/rulez68k.golden rtf-<NN>-<IMAGE>.observed && echo IDENTICAL
```

Record per capture: the diff result (a non-empty diff removes the image
from the dataset and opens a defect — the golden is an admissibility
filter, not a regression check); the `host wall clock` line; the
`RESEARCH VARIANT` line; the instruction and CCK totals (the
precondition above); the clock time of the capture and the idle time
since the previous one (thermal context). Thirteen captures of about
60–90 s each plus SD swaps — **one session, about forty minutes.** All
logs go to `data/target/`.

**What the session decides, in order:** (i) H-P1 — capture 1 against
the prediction 55.6 s; (ii) the host→target factor at HEAD — capture 1
÷ 8.495 s; (iii) the cost class — captures 2–3 against `dossier.md` §5's
decision rule; (iv) **the RTF-2/RTF-3 order**, by the rule in
`milestone_proposal.md` (decidable after capture 3); (v) the engine
attribution on the target — captures 4–8 against §4; (vi) the reserve's
four figures — captures 9–12 against capture 1; (vii) drift — capture 13
against 1.

**After the session, this file gains §7 with** (Francesco's Prompt 3 §6):
capture 1's figure and H-P1's resolution; the cost-class verdict or an
honest "undetermined, because"; the RTF-2/RTF-3 order with the rule's
application shown (and, if it points at RTF-2, the argument Prompt 3
§3.2 requires); the per-engine attribution or which captures were not
run and when they will be; whether the 6.5× factor holds at the third
point.

## 6. Answers to the acceptance questions, as far as the host allows

- **Where did the cost go, engine by engine?** Denise 67% of the
  per-CCK cost at HEAD (42 ns/CCK host), audio 11%, the CPU prefetch
  queue 7% (per instruction), CIA/interrupts 6%, sprite DMA prologue
  4%, serial 2%, the rest below 1% each. Target figures: M1.
- **Memory-, branch- or instruction-bound?** Undetermined on the host
  (no PMU in the VM); the M1 PMU images and the decision rule in
  `dossier.md` §5 answer it.
- **Which single lever first, and its session cost?** None is spent
  before M1 (one session). Of the measured levers, a Denise idle gate
  has the largest idle return and zero busy-machine return; the audio
  gate is the safest. See `ranking.md`.
- **Is 1.0× recoverable on the Pi 4 with this model?** Predicted: the
  machine is at ≈ 0.68× now and would be at ≈ 3.2× idle with the two
  gates — so **idle** real time is recoverable without spending the
  reserve; **busy** real time (display on, sound on) is the open
  question, and it is the one that decides whether the three-way
  decision (recover, give up real time, change platform) becomes
  Francesco's. M1 with a busy-screen image is the next research step
  if the criterion is missed after RTF-3.
- **What is left unspent, and until when?** `ranking.md` §C.

## 7. The M1 session — results (Francesco, 2026-09-04; captures in `data/images/target/`)

Thirteen captures were attempted in the reordered run sheet; nine
booted and completed; four produced no output at all (the four
build-reserve images: O3, O2_MCPU, O3_MCPU, O2_LTO — §7.6). Every
booted capture printed `26916013 steps, 134782603 colour clocks`
(identical workload — condition 2 met) and passed R0375's own twenty
checks; the twenty timed lines of each are byte-identical to
`rulez68k.golden`, the totals line differing only by the two colour
clocks R0425's X-C1 removed and recorded (605 → 603), exactly as
R0425's own target report found — so every booted image is an
admissible measurement. Captures 1 and 13 (BASE, first and last) differ
by 0.4%: no thermal drift within the session.

### 7.1 Capture 1 — the baseline, and H-P1

| | wall clock | ns/CCK | speed | host proxy | host→target factor |
|---|---|---|---|---|---|
| **BASE (R0431's engine)** | **140.444 s** | **1042.0** | **0.27×** | 8.495 s | **16.5×** |
| BASE, capture 13 | 139.834 s | 1037.5 | 0.27× | | |

**The machine is at 0.27× real Amiga speed on the reference target** —
an open §4.5.1/§17.7 violation, not eroded margin — and **the host
proxy's prediction (55.6 s, 0.68×) was wrong by a factor of 2.5**: the
6.5× host→target factor measured at R0396 and R0425 does not hold for
the machine as it is now (§7.3). This capture also discharges R0431's
obligation 11 (the R0375 method on the R0431 engine; the image was
built from the research branch, whose only engine difference is the
inert, undefined `AM_RESEARCH_SKIP_*` guards — `src/` otherwise
byte-identical to main at 413eda2).

**H-P1 is refuted, as labelled and as numbered.** No build measured
today gives ~47.5 s: with Denise the machine takes 140 s; without
Denise 20 s. The remembered figure fits nothing in the series and is
discharged as evidence — it was never a capture (§35.8: the number
without a capture was the weaker artifact, and so, it turns out, was
the number).

### 7.2 Engine attribution on the target (captures 4–8)

| image | wall clock | ns/CCK | speed | saving vs BASE | share of BASE | host saving | factor |
|---|---|---|---|---|---|---|---|
| NO_ENGINES (the floor: CPU, memory, bus, timing, CIAs, POT) | 12.137 s | 90.0 | 3.13× | 128.31 s | 91.4% | 6.974 s | 18.4× |
| NO_DENISE | 20.162 s | 149.6 | 1.88× | **120.28 s** | **85.6%** | 5.721 s | **21.0×** |
| NO_AUDIO | 120.832 s | 896.5 | 0.31× | 19.61 s | 14.0% | 0.943 s | 20.8× |
| NO_SERIAL | 128.628 s | 954.3 | 0.30× | 11.82 s | 8.4% | 0.168 s | 70× |
| NO_BLITTER | 142.674 s | 1058.5 | 0.27× | −2.23 s | −1.6% | 0.060 s | — |

The four single savings sum to 149.5 s against BASE − floor = 128.3 s:
the engines cost less together than apart on the target too, by 21 s
(shared cache and predictor state), so the single-engine figures are
upper bounds. **Denise, idle, is 86% of the machine's per-clock cost on
the target** (host proxy: 67%); audio 14% (host 11%); serial 8% (host
2%); the Blitter within noise (host 0.7%). The ranking the host gave is
confirmed; the magnitudes are not (§7.3).

### 7.3 The host→target factor is not one number

| what | host s | target s | factor |
|---|---|---|---|
| the floor (CPU interpreter + memory + bus + clock + CIAs) | 1.521 | 12.137 | 8.0× |
| the machine without Denise | 2.774 | 20.162 | 7.3× |
| Denise alone (BASE − NO_DENISE) | 5.721 | 120.28 | 21.0× |
| audio alone | 0.943 | 19.61 | 20.8× |
| serial alone | 0.168 | 11.82 | 70× |
| the whole machine | 8.495 | 140.444 | 16.5× |

The CPU-side path costs 7–8× more on the A72 than on the M1 (the
R0396/R0425 calibration, still valid for what it measured); the
per-colour-clock engines cost 20–70× more. The proxy remains valid for
RANKING engines and for host-side equivalence work; it is **not** valid
for predicting target magnitudes of per-CCK engine code, and every
target prediction in the dossier that scaled a host figure by 6.5× is
withdrawn (§7.7).

### 7.4 The cost class — undetermined by the counters, but one fact fell out (captures 2–3)

Both PMU images booted, read `PMCR_EL0.N = 6` and `PMCEID0_EL0 =
7FFF0F3F` (every event used is implemented — bits 0–5, 8–11 and 16–30
set), ran to completion, and reported:

| set 1 | count over the run | set 2 | count over the run |
|---|---|---|---|
| CPU_CYCLES | 140,064,921,873 (**1,039 per CCK**) | CPU_CYCLES | 138,702,930,312 (1,029 per CCK) |
| INST_RETIRED | 1,817,505,584 | MEM_ACCESS | 2,871,431,970 |
| BR_MIS_PRED | 468,075,930 | L1D_CACHE | 2,870,304,529 |
| BR_PRED | 3,359,001,726 | L1I_CACHE | 3,736,887,164 |
| L1D_CACHE_REFILL | 3,718 | L2D_CACHE | 7,651 |
| L1I_CACHE_REFILL | 203 | L1D_TLB_REFILL | 0 |
| L2D_CACHE_REFILL | 173 | L1I_TLB_REFILL | 0 |

**The six event counters are unusable: they wrapped.** ARMv8.0 event
counters are 32 bits (the cycle counter alone was set 64-bit with
`PMCR_EL0.LC`); over 140 s at ~1,000 cycles per colour clock every
event above a few per clock exceeded 2³² many times, and the printed
values are residues modulo 2³² — INST_RETIRED at 1.8 × 10⁹ against 1.4
× 10¹¹ cycles is the give-away (13 instructions per 1,039 cycles is
not a real IPC). The image did not read `PMOVSCLR_EL0`, so the number
of wraps is unknown. **Cost class: undetermined by this session, for a
stated instrument defect, repaired for the next session (§7.8): the
overflow flags are polled in the step loop and each wrap adds 2³² to a
software high word.** Nothing in the run sheet depended on these
counters beyond the cost-class question, so the other captures are
unaffected.

**The fact that fell out: 1,039 core cycles per colour clock against
1,042 ns per colour clock of wall time — the core ran at ≈ 1.0 GHz,
not 1.5.** The Raspberry Pi 4's Cortex-A72 is rated at 1.5 GHz; 1.0
GHz is exactly the SoC's thermal/undervoltage soft-throttle step, and
it is also a plausible un-boosted firmware default for a bare-metal
image that never asks the VideoCore for the maximum ARM clock. Which
of the two it is, this session cannot say (**VERIFY**: the next PMU
image queries the mailbox for the ARM clock's current and maximum rate
and the throttled flags, at the start and at the end of the run). Both
readings matter: a throttled board makes every figure above a
worst-case one, and an un-boosted default is a platform-layer lever
worth up to 1.5× for the price of one mailbox call — a Platform Output
matter, not this Research's to spend, recorded here as the single
largest unexamined factor in the deficit.

### 7.5 The ordering rule, applied

The rule (milestone_proposal.md, RTF-1): per-visit deficit → RTF-3
first; instruction-bound → RTF-2 first; undetermined → RTF-3 first.
The PMU could not classify (§7.4); the engine attribution is decisive
on its own — 91% of the per-clock cost is the idle engines' visits,
86% one engine's — and the rule's undetermined branch says the same.
**RTF-3 first.** It was, by Francesco's decision of 2026-09-04, already
under way when the session ran: R0432 (audio) and R0433 (Denise) are
frozen, and their target figures are owed (§7.8). RTF-2 is in any case
BLOCKED until §7.6 is understood.

### 7.6 The four images that did not boot (captures 9–12)

O3, O2_MCPU, O3_MCPU and O2_LTO produced no output whatever — not the
R0374 banner, which is printed by `uart0_init` plus one `uart0_puts` at
the top of `kernel_main`, before the MMU is enabled. So the failure is
in the boot assembly, in `uart0_init`, or in the entry to C. What is
established host-side: the four images' `.text.boot` is byte-identical
in layout to BASE's (`_start` at 0x80000, the same first three symbols);
their build-time checks passed (14/14; O2_LTO 11/14 for the LTO-vacuous
symbol checks); `uart0_init` compiles to the same instructions in a
different order under `-mcpu=cortex-a72`; the per-file
`-fno-tree-loop-distribute-patterns` guard on `freestanding.c` is
applied in every variant. What is NOT established: the cause. Two
independent flag changes (`-O3` alone; `-mcpu=cortex-a72` alone at
`-O2`) both break the boot, which points at code that is correct at
`-O2`-generic by accident rather than by construction — undefined
behaviour, an alignment assumption on Device memory before the MMU is
on, or an ordering the -O2 schedule happens to respect. **VERIFY, next
session, with three diagnostic images** (§7.8): a boot-marker image
(the ACT LED driven from `boot.S` before C, and again after
`uart0_init` returns — assembly, immune to the C flags) under
`-mcpu=cortex-a72`; the same with `-mstrict-align`; and `-O3` with
`-mstrict-align`. Until then **the build reserve is not spendable — it
does not boot** — which is the opposite of what R0374 §8 assumed when
it registered it, and RTF-2 cannot open.

### 7.7 Corrections to earlier statements in this dossier

- `attribution.md` §3's predictions (R0431 ≈ 55.6 s / 0.68×; R0426 ≈
  18.1 s / 2.09×; R0428 ≈ 48.9 s) are **withdrawn**: measured, R0431 is
  140.4 s / 0.27× and the R0426-like build (NO_DENISE) 20.2 s / 1.88×.
  The R0426-like prediction was within 11%; the with-Denise prediction
  was off by 2.5×, because Denise's per-CCK code carries a 21× factor,
  not 6.5×.
- `dossier.md` §10's arithmetic ("the two gates alone take the idle
  machine from ≈ 0.68× to ≈ 3.2×") rested on the withdrawn factor. The
  honest statement now: the NO_DENISE + NO_AUDIO images bound what a
  perfect gate of those two engines could give on the target — about
  **7 s / 5.4×** if their costs added linearly (they do not, §7.2; the
  floor is 12.1 s / 3.13×) — and the actual R0432/R0433 gates recover
  77% of Denise and 91% of audio on the host; **their target figure is
  owed and is the next session's first capture.**
- H-P1 is closed as refuted (§7.1). The state file's §3d row is
  corrected in the same commit.

### 7.8 What the next session needs (prepared on `research/rt-fidelity`, `data/images/session2/`)

1. **BASE_GATED** — main after R0432 and R0433, the R0375 method: the
   figure the two frozen releases owe, and the first capture.
2. **PMU_GATED_SET1 / SET2** — the same engine, the overflow-safe PMU
   (wraps counted through `PMOVSCLR_EL0`), plus the mailbox queries for
   the ARM clock (current, maximum) and the throttled flags at start and
   end.
3. **BOOTMARK_MCPU**, **BOOTMARK_MCPU_STRICT**, **BOOTMARK_O3_STRICT** —
   the §7.6 diagnostics; each either lights the ACT LED at `_start` (the
   image loads and runs) and again after `uart0_init` (C entry and the
   UART work), or does not, and prints if it can.
4. BASE_GATED again, last.

Six to seven captures, about fifteen minutes.

## 8. Session 2 — results (Francesco, 2026-09-04; `data/images/target/rtf-s2-*`)

Seven images, all booted, all twenty timed lines byte-identical to the
golden, all with the identical workload line. **Two of the seven were
not the intended images:** captures 2 and 3 print `RESEARCH VARIANT:
PMU_SET1` / `PMU_SET2` and run in 139.5 s — they are session 1's PMU
images (the ungated engine, the 32-bit counters, no `CLOCK` lines), not
`PMU_GATED_SET1/2`. Their data repeats session 1's (1,028–1,029 cycles
per CCK; wrapped event residues) and adds nothing; the overflow-safe
PMU images and the mailbox clock query are still unrun (§8.5).

### 8.1 The two gates on the target (captures 1 and 4)

| image | wall clock | ns/CCK | speed | against session 1's BASE (140.444 s) |
|---|---|---|---|---|
| **BASE_GATED** (main at cef4388: R0432 + R0433) | **23.531 s** | **174.6** | **1.61×** | **−116.9 s, −83.2%** |
| BOOTMARK_BASE (the same engine plus the LED marker) | 23.525 s | 174.5 | 1.61× | (stable to 0.03%) |

R0432 and R0433's owed target figures are these. The two gates take the
idle machine from 0.27× to 1.61× on the reference target — **above the
1.0× floor of §4.5.1 and above the proposed 1.25× criterion, with the
reserve unspent, for the idle guest.** Against the session-1 bounds: the
floor (no engines) is 12.1 s and NO_DENISE 20.2 s, so 23.5 s leaves
**84.6 ns/CCK of idle engine cost on the target** (23.5 − 12.1 = 11.4
s). Of that, the ungated serial engine measured **11.8 s / 88 ns/CCK**
in session 1 — it is now, by itself, essentially the whole remaining
gap between the gated machine and the floor. The Denise in-loop residual
(four periods' window tests, helper entries, stores) and the audio mask
are the rest and are small by subtraction.

### 8.2 The build reserve boots (captures 5–7), and session 1's no-boot is not reproduced

| image | wall clock | ns/CCK | speed | vs BASE_GATED |
|---|---|---|---|---|
| BOOTMARK_MCPU (`-O2 -mcpu=cortex-a72`) | 22.636 s | 167.9 | 1.67× | −3.8% |
| BOOTMARK_MCPU_STRICT (`+ -mstrict-align`) | 23.460 s | 174.1 | 1.61× | −0.3% |
| **BOOTMARK_O3_STRICT** (`-O3 -mstrict-align`) | **19.932 s** | **147.9** | **1.90×** | **−15.3%** |

All three booted and ran to completion (Francesco: "boot e esecuzione
con successo di tutte le sette immagini"). So `-mcpu=cortex-a72` and
`-O3` do NOT by themselves prevent the boot on this board, and
**session 1's four silent images are unexplained**: the only
differences between session 1's O2_MCPU and session 2's BOOTMARK_MCPU
are the gated engine (irrelevant before the banner), the rebased
branch, and the boot-marker code itself — a few GPIO stores in `boot.S`
before C, and one in `kernel_main` after `uart0_init`. That a handful of
early stores should turn a hang into a boot is possible (a timing or
ordering accident) but not established; a handling error in session 1
(the wrong files copied, or the images not written — four consecutive
silent captures is consistent with that too) is at least as likely and
cannot be excluded after the fact (§35.8 again: nothing but the empty
logs was captured). What stands: **the reserve is not known to be
unbootable; RTF-2 is no longer blocked on that ground**, and the plain
`-O3`, `-O3 -mcpu` and `-flto` images — this time built from the gated
engine, without the marker — are session 3's job (§8.5). The first
reserve figure: `-O3 -mstrict-align` alone is worth 15% on the gated
machine (`-mcpu` 4%; strict alignment costs nothing measurable, which
also says the code has no hot unaligned accesses).

### 8.3 The clock, still

Captures 2–3 (session 1's PMU images, ungated) repeat 1,028–1,029 core
cycles per colour clock against 1,035 ns: **≈ 1.0 GHz again, on a
different day's boot.** Two identical readings make the un-boosted
default more likely than a thermal throttle that happened to be
identical twice, but the mailbox query (`PMU_GATED_*`, unrun) is still
the only evidence that can settle it. If it is a default, raising the
ARM clock to its maximum is worth up to 1.5× on every figure above —
the largest single lever in this dossier, and a platform-layer one.

### 8.4 Where the numeric criterion stands

Proposed criterion (dossier §10): ≥ 1.25× sustained, thermally
stabilised, with the reserve's state named. **Idle guest, reserve
unspent, after a 20-minute session with no measurable drift: 1.61×.**
Met, for the only workload the frozen method has. What the criterion
was written to guard — Platform Output's still-unmeasured output path,
and the busy machine (display open, Copper running, sound playing) —
remains unmeasured, and the two gates return nothing on it by design.
The honest statement: **the idle machine is back above real time; the
busy machine has never been measured on the target and needs its own
frozen guest** (a second R0362-class program that opens a display —
Research, not this session's).

### 8.5 Session 3 — what remains (five to seven captures, about ten minutes; `data/images/session3/`)

1. **PMU_GATED_SET1**, **PMU_GATED_SET2** (the session-2 images, unrun):
   the cost class with wraps counted; the ARM clock and throttle flags at
   start and end — look for the two `CLOCK …` lines and `(wraps N)` after
   each counter.
2. **GATED_O3**, **GATED_O3_MCPU**, **GATED_O2_LTO**, **GATED_O3_MCPU_LTO**
   — the reserve, plain (no marker, no strict-align), on the gated
   engine; the two LTO images carry the known-vacuous 11/14 build
   checks. Any that does not boot reopens §8.2 with a clean pair
   (marker vs no marker, same flags).
3. BASE_GATED last (drift).

## 9. Session 3 — the cost class settled, the clock explained (Francesco, 2026-09-05; `data/images/target/rtf-s3-*`)

Nine captures, all booted, all golden-identical on the twenty timed
lines, all the identical workload line. The two questions sessions 1–2
left open are answered, and one of them overturns a standing dossier
prior.

### 9.1 The gated machine, all three gates, and what the serial gate really cost on the target

| image | wall clock | ns/CCK | speed | cyc/CCK | core GHz (cyc/ns) |
|---|---|---|---|---|---|
| session 2 BASE_GATED (R0432+R0433) | 23.531 s | 174.6 | 1.61× | — | — |
| **BASE_GATED_R0434** (+ the serial gate) | **22.411 s** | **166.3** | **1.70×** | — | — |
| PMU_R0434_SET1 (same engine, PMU on) | 22.574 s | 167.5 | 1.68× | 252 | 1.50 |
| PMU_GATED_SET1 (R0432+R0433, PMU on) | 23.569 s | 174.9 | 1.61× | 263 | 1.50 |

**The serial gate's measured target contribution is 8.3 ns/CCK (1.12 s,
−4.7%), not the 88 ns/CCK session 1 projected.** The projection was
right about the ungated engine and wrong to carry it forward: session
1's NO_SERIAL removed the engine from the 140-s machine running at ≈
1.0 GHz, where the serial work is 88 ns/CCK; on the gated machine, which
runs at 1.5 GHz (§9.2), the same work is a small fraction. The gate is
correct and cost nothing to add, and it closes the ungated-engine
pattern; its real benefit on the reference target is modest, and that
is the honest figure. **All three RTF-3 gates together: 140.4 s → 22.4
s, 0.27× → 1.70×.**

### 9.2 The clock: the core boosts to 1.5 GHz, and is not throttled — the "1.0 GHz lever" is refuted

The mailbox answered on every PMU image, at start and at end,
identically: **ARM rate 600 MHz, max 1,500 MHz, throttled `00000000`**
(no bit set, now or ever — under-voltage, frequency-cap and
throttled-now all clear, and the "has occurred" bits 16–18 clear too).
But the 64-bit cycle counter against the wall clock says the core ran
the guest at **1.502 GHz** (35.39 × 10⁹ cycles / 23.57 s; 252–263
cycles per colour clock at 167–175 ns). So:

- **The 600 MHz the mailbox reports is the idle set-point**, read at the
  instants before and after the timed loop when the core has relaxed;
  the firmware's on-demand governor boosts to the full 1.5 GHz under
  load, and the cycle/time ratio is the truth during the run.
- **The board is not throttled** — the flag is clean across every
  capture — so the earlier "≈ 1.0 GHz, a soft-throttle step or an
  un-boosted default, a lever worth up to 1.5×" (sessions 1–2, dossier
  §7.4) is **refuted**: the core reaches its rated speed on the real
  (gated) workload with no intervention. The ≈ 1.0 GHz that sessions 1–2
  computed was the 140-s ungated run's own average, a governor
  behaviour on that long heavy run, not a ceiling and not this build's.
  There is no free clock lever.

### 9.3 The cost class: instruction-bound — the memory-bound prior is refuted

The event counters are now valid (32-bit wraps counted through
`PMOVSCLR_EL0`; the wrap counts are printed — INST_RETIRED 17 wraps,
etc.). Over the guest run, on the gated engine (PMU_R0434):

| quantity | value | reading |
|---|---|---|
| IPC (INST_RETIRED / CPU_CYCLES) | **2.16** | high — the A72 issues up to 3/cycle, so ~72% of width |
| branch misprediction (BR_MIS_PRED / BR_PRED) | **0.83%** | negligible |
| L1D refills | 3,806 total, **0.03 per 1000 CCK** | essentially zero |
| L1I refills | 245 total | zero |
| L2D refills | 185 total | zero |
| L1D/L1I TLB refills | 1 / 0 | zero — the 1 GiB block map excluded |
| MEM_ACCESS / L1D_CACHE | 187 per CCK, all L1 hits | dense, but resident |

Against the decision rule written before the run (dossier §5): IPC near
the core's width with near-zero refills and sub-1% misprediction is
**instruction-bound**, not memory- or branch-bound. **The dossier's
memory-bound prior (§5, §11.2) — inferred from the M1/A72 ratio — is
refuted by measurement.** The loop is compute-dense and cache-resident:
the per-CCK cost is the number of ARM instructions the engines retire,
not stalls waiting on memory. This is the reading that makes the build
reserve (RTF-2) the right next lever, and it makes the hot/cold struct
split (dossier Group C1) a non-candidate — there is nothing for it to
recover (L1D refills are already zero).

### 9.4 The build reserve, measured — and it boots (session 1's no-boot refuted twice over)

Four reserve images, on the R0433-era engine (built before the serial
gate; compare against session 2's BASE_GATED, 23.531 s):

| image | wall clock | speed | vs BASE_GATED |
|---|---|---|---|
| GATED_O2_LTO | 21.086 s | 1.80× | −10.4% |
| GATED_O3 | 19.709 s | 1.93× | −16.2% |
| GATED_O3_MCPU | 20.103 s | 1.89× | −14.6% |
| **GATED_O3_MCPU_LTO** | **17.972 s** | **2.11×** | **−23.6%** |

All four booted and ran to completion — as the session-2 boot-marker
images did. **Session 1's four silent captures are now refuted twice
over and were a handling error, not a flag effect** (the state-file row
closes accordingly). The reserve is worth **16% (`-O3`) to 24% (`-O3
-mcpu -flto`)** on the target, consistent with an instruction-bound
loop (§9.3): `-O3` and LTO cut and schedule instructions, `-mcpu` alone
is within noise, and the combination is best. `-mcpu=cortex-a72` binds
the image to the A72 (§30.11; a Pi 5 would need its own), which is the
one reproducibility cost of taking it.

### 9.5 Where the criterion stands, and what is decided vs owed

- **The idle criterion (≥ 1.25× sustained, reserve unspent) is met with
  room: 1.70×**, two captures apart (BASE_GATED_R0434 and its PMU twin),
  no throttle, no drift. With the reserve spent it would be **2.11×**.
- **The cost class is settled (instruction-bound)**, so RTF-2 (the build
  reserve) is now an evidence-backed lever, not a held reserve of
  unknown value — its return is measured at 16–24%. Spending it remains
  Francesco's one-shot decision (Roadmap v1.4): its value is margin for
  Platform Output and the busy machine, not the idle figure, which is
  already above the floor.
- **Still owed, and unchanged:** the busy machine has never been
  measured — every figure here is the idle R0362 guest, which opens no
  display and plays no sound; the gates return nothing on a busy
  machine, and the criterion's "sustained" is unproven until a
  busy-machine frozen guest exists (a Research activity, its own R0362-
  class program with its own golden). That instrument is the next
  research step, and it is the one that tells whether Platform Output
  can be approached with a net.

### 9.6 Corrections to earlier statements

- Dossier §5 and §11.2 (the memory-bound prior): **refuted** (§9.3);
  §5's verdict is rewritten to "instruction-bound, measured".
- Dossier §7.4 and the state file's "≈ 1.0 GHz, throttle or default"
  row: **refuted** (§9.2) — the core boosts to 1.5 GHz and is not
  throttled; the row closes.
- The serial gate's projected 88 ns/CCK target benefit (§8.1): the
  measured figure is 8.3 ns/CCK on the gated machine (§9.1); the
  projection was an ungated-slow-clock measurement that did not
  transfer.
- Group C1 (hot/cold struct split): dropped — L1D refills are zero,
  there is nothing to recover.

## 10. Session 4 — the busy machine on the target: below real time (Francesco, 2026-09-05; `data/images/target/rtf-s4-01-BUSY_GATED.log`)

One capture. The BUSY_GATED image (all three gates, a live display, the
Copper and audio 0) ran the busy guest to completion, twenty lines, the
interval within 104 CCK of two seconds, output identical to
`busy68k.golden` (only the harness's own 38.001/38.000-s rounding of the
identical 134,784,170-CCK count differs — deterministic host↔target).

| machine (target) | wall clock | ns/CCK | speed |
|---|---|---|---|
| idle (BASE_GATED_R0434, session 3) | 22.411 s | 166 | 1.70× |
| **busy (BUSY_GATED)** | **46.841 s** | **348** | **0.81×** |

**The busy machine does not hold real time on the reference target:
0.81×, below the 1.0× floor of §4.5.1.** The busy/idle ratio is **2.09×**
(the host measured 1.66×; the target penalises the per-colour-clock
engine work more, exactly as §9.3's 20× engine factors predict), and it
is measured with the three quiescence gates already in — they disengage
under load by construction, so they buy nothing here; the 348 ns/CCK is
the genuine cost of a working display, Copper and one audio channel.

### 10.1 What this decides, and the number still to measure

This is the §4.5.1 crossing the whole exercise was built to find: the
idle machine is comfortably above real time (1.70×), and the busy
machine is below it (0.81×). The criterion's "sustained ≥ 1.25× with the
reserve unspent" is **not met for the busy workload** — the reserve is
now needed, not merely available. Projected from session 3's idle
reserve figures (§9.4), `-O3 -mcpu=cortex-a72 -flto` (−24%) would bring
the busy machine to ≈ 35.8 s ≈ **1.06×** — above the floor, still short
of the 1.25× margin. That projection is from the idle guest and must be
measured on the busy one before it carries a decision; the busy machine
is instruction-bound too (more so — more engine instructions per CCK),
so −24% is a reasonable lower bound but not a measurement.

### 10.2 The three-way decision is now live (§4.5.1, Francesco's, with its own ADR)

With the reserve unspent the busy machine fails real time. The options,
all Historical Fidelity decisions under §4.5.1 and therefore
Francesco's, each needing its own ADR with documented alternatives
(§7.5):

- **Recover margin by spending the reserve (RTF-2, point 1).** Measured
  −24% idle; projected 1.06× busy — clears the floor, not the 0.25×
  margin. The reserve is one-shot (Roadmap v1.4), so spending it leaves
  Platform Output without it.
- **Recover margin by structure (E1, next-event scheduling).** Its own
  ADR; the only lever whose ceiling is the whole idle-engine cost and
  whose return grows with every future engine; it does not spend the
  reserve, so the two are additive.
- **Accept 1.0× without the 0.25× margin for the busy case**, and
  re-derive the margin when Platform Output measures its own cost — the
  criterion's declared-convention trigger already anticipates this.
- **Change the reference platform** (a faster Pi) — the last resort.

### 10.3 The measurement to spend first (measuring is not spending — RTF-1's rule)

A **BUSY_O3_MCPU_LTO** image (the busy guest, the reserve flags, the
current gated engine) is built for the next session (`data/images/session5/`):
one capture turns the −24% projection into a measured busy figure, and
that number is the evidence RTF-2's spend decision needs. Building and
measuring it commits nothing — no release carries the flag until
Francesco decides.

## 11. Session 5 — the reserve recovers the busy machine above the criterion (Francesco, 2026-09-05; `data/images/target/rtf-s5-01-BUSY_O3_MCPU_LTO.log`)

One capture. The busy guest, all three gates, built with the full R0374
§8 reserve (`-O3 -mcpu=cortex-a72 -flto`). Output identical to
`busy68k.golden` (the reserve changes the compiler, not the model; only
the harness's 38.001/38.000-s rounding of the identical CCK count
differs) — so the reserve preserves bit-exactness.

| busy machine (target) | wall clock | ns/CCK | speed |
|---|---|---|---|
| reserve unspent (BUSY_GATED, §10) | 46.841 s | 348 | 0.81× |
| **reserve spent (`-O3 -mcpu -flto`)** | **29.126 s** | **216** | **1.30×** |

**The reserve recovers the busy machine to 1.30× — above the 1.0× floor
AND above the declared 1.25× criterion.** The saving is **37.8%**, larger
than the 24% the idle guest measured in session 3: the busy machine is
more instruction-bound (more engine instructions per colour clock), so
`-O3`/LTO's instruction reduction pays more, exactly as §9.3's cost
class predicts. Bit-exactness holds (§Constraints "bit-exactness is the
floor").

### 11.1 The decision, now fully evidenced

The three-way §4.5.1 decision (§10.2) collapses to one branch that meets
the criterion: **spending the build reserve (RTF-2, point 1) brings the
busy machine to 1.30×, margin included, and the idle machine to ≈ 2.2×,
with the golden byte-identical.** E1 (structure) is not needed to meet
the criterion and is not required now; it remains the additive lever if
a later measurement (Platform Output, or more chipset engines) erodes
the margin again.

The one cost of the branch, unchanged and stated: the reserve is
one-shot (Roadmap v1.4), and Platform Output's output path —
rasterisation of the Display Representation, audio out, pacing — is
still unmeasured and must fit within the 0.30× margin the reserve leaves
above the busy floor (1.30× → 1.0×). Whether it fits is the declared
convention's own discharge trigger; it is Platform Output's
measurement, not this Research's.

### 11.2 Recommendation

Adopt RTF-2 as a build-configuration release: `-O3 -mcpu=cortex-a72
-flto`, declared under §30.11 (the flags and the A72 binding are a
reproducibility property; a Pi 5 image would need its own), with the
R0375 golden as the acceptance floor and the measured 1.30× busy / ≈2.2×
idle in its validation report. It touches no `src/machine/` code, spends
the reserve Francesco alone may spend, and meets the criterion the whole
fidelity exercise set. E1 and Platform Output follow on their own ADRs.
The decision to open it is Francesco's.

## 12. RTF-2 accepted with a condition; E1 held pending data (Francesco, 2026-09-05)

Francesco accepted the RTF-2 recommendation (§11.2) with the conditions
below, and asked they be formalised in the dossier. Recorded verbatim
in substance; the reading is his to correct.

### 12.1 The session-5 datum, re-affirmed as the release's basis

The busy machine with the reserve spent (`-O3 -mcpu=cortex-a72 -flto`,
all three gates, a live display, the Copper and audio) measured
**29.126 s, 216 ns/CCK, 1.30×** on the reference target — above the
1.0× floor and the declared 1.25× criterion — and its output is
**byte-identical to `busy68k.golden`** (only the harness's 38.001/38.000-s
rounding of the identical 134,784,170-CCK count differs). Bit-exactness
holds. This is RTF-2's basis and its exit figure, met in advance.

### 12.2 Condition on closing RTF-3 (Francesco's condition 1)

**RTF-3 may not be declared closed until Platform Output —
rasterisation of the Display Representation, audio output, pacing — is
measured on the target with the reserve spent.** The margin above the
floor with the reserve is **0.30×** (1.30× − 1.0×). If Platform Output
erodes more than **0.05×** of the margin above the criterion — i.e.
brings the machine **below 1.25×** — then **the closure of RTF-3 is
suspended and the evaluation of E1 opens.** This is a hard gate on
RTF-3's closure, owned by the Platform Output measurement and by
Francesco.

### 12.3 E1 held, opened only on data (Francesco's conditions 2 and 3)

- **E1 (next-event scheduling) is NOT opened now.** It remains in
  reserve.
- **E1 is evaluated only if** the Platform Output measurement (§12.2)
  shows the 0.30× margin insufficient (the machine below 1.25×).
- **Even then, E1's ADR is not opened before a per-engine profiling
  session** on the target: PMU-per-function with the engines live, to
  quantify E1's expected recovery from real data, never from
  projection.
- **E1 is not quantifiable today, and the dossier records it as such.**
  The question "how much is E1 worth to the whole machine" has no answer
  until a per-active-engine cost profile exists; the session in the
  bullet above is what would produce it. Every E1 figure in this dossier
  (§6 Group E, the "ceiling is the whole idle-engine cost" statement) is
  a bound on an idle machine, not a busy-machine profile, and is not a
  quantification.

### 12.4 The record (Francesco's condition 4)

Formalised here and in the state file: the session-5 datum (§12.1); the
RTF-3-closure condition (§12.2); that E1 remains in reserve, not opened
(§12.3); and the E1-evaluation trigger — **Platform Output erodes the
margin below 1.25×** (§12.2/§12.3). RTF-2 proceeds under this condition;
E1 and Platform Output follow on their own ADRs.
