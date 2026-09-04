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
