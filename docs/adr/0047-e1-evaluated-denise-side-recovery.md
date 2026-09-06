# ADR-0047 — E1 evaluated: next-event scheduling is not the lever; the real-time recovery after Platform Output is Denise-side and output-side

- **Status:** **PROPOSED, 2026-09-06** — awaiting the blind Gate 2
  architecture review, then Francesco's ratification (Manifest §4.5.1:
  a real-time-fidelity decision is his). Not yet a release's ADR: it
  closes an evaluation the Roadmap opened and names the releases that
  follow.
- **Date:** 2026-09-06.
- **Evaluation it closes:** **E1** (next-event scheduling), the
  Real-Time Fidelity Recovery dossier's Group E
  (`research/RealTime_Fidelity_Recovery/dossier.md` §6), held by
  Francesco's condition of 2026-09-05 (`milestone_proposal.md`, "Outside
  the three") and **opened for evaluation on 2026-09-06** by RTF-3's
  pre-declared re-measure rule
  (`research/Platform_Output_Cost/findings.md`, last sections).
- **Data it is quantified from:** the two per-engine PMU profiling
  sessions on the reference target
  (`research/Platform_Output_Cost/pmu_profile.md`), both under the frozen
  R0375 method on the frozen busy guest, at the locked 1.5 GHz, cool,
  unthrottled. Every number below is measured there unless marked
  *projection*.
- **Amends:** nothing ratified. It **does not** amend ADR-0013 D1 or
  ADR-0015 D4/D5 (the time-advance mechanism) — that is the point.
  It records the **C-DN8 trigger as fired** (state file, conventions
  register). It opens an **amendment to ADR-0042** (D2 below), to be
  written by the release that implements it.

## Context

### The condition and the measurements

RTF-3 (the quiescence gates: R0432 audio, R0433 Denise, R0434 serial)
brought the **idle** machine to 1.61× real time and the **busy** machine
— the frozen busy guest: one lores bitplane fetched every line, a Copper
list rewriting COLOR00 down the frame, one audio channel looping — to
1.30× (R0435, the build reserve spent), then 1.25× once the Platform
Output plumbing was present with its sinks detached (the honest current
baseline; delta explained in findings.md).

Francesco's closure condition for RTF-3 (2026-09-05): Platform Output —
rasterisation, audio out — is measured on the target; if it erodes the
busy machine below **1.25×**, closure is suspended and E1's evaluation
opens. Measured 2026-09-06 with the shippable framebuffer fill:
**busy + output = 1.16×** (`+fbeff+audio=116`, four `none` controls flat
at 125). The efficient fill (117) cost the same as the naive one (118):
the ~6% output cost is memory-bandwidth-bound — writing every pixel of
every line into the framebuffer each frame — not an implementation
artefact. Reproduced on a second boot. The rule fired; E1's evaluation
opened.

E1's own standing rule (Francesco, 2026-09-05): its ADR is quantified
from **a per-engine PMU profile measured on the target, never from
projection**. Two sessions were run.

### What the profile measured

**Session 1 — total cost per engine** (one engine wrapped per run, the
instrument's own 9.000 cycles/call calibrated out), as a share of the
real busy run (45.2e9 cycles):

| engine | net cyc/CCK | share of run |
|---|---:|---:|
| **Denise (`den_tick`)** | **141** | **~42%** |
| audio | 27 | 8% |
| bitplane fetch | 21 | 6% |
| CIA E-block | 6 | 1.8% |
| Copper | 4.3 | 1.3% |
| sprites | 0.1 | 0.03% |
| disk, serial, blitter | ≲1 | below resolution |
| *nine engines* | | *~59%* |

**Session 2 — the same, per class of colour clock**, the class computed
at the call site from the engine's own gating expressions, before the
first counter read:

| engine : class | % of CCK | net cyc/CCK | share of run | idle for E1? |
|---|---:|---:|---:|---|
| **den : window** (a period inside DIW) | 58.2 | **194** | **33.66%** | no |
| aud : one channel playing | 100 | 27 | 8.09% | no |
| **den : border** (vertical open, outside DIW horizontally) | 23.9 | **74** | **5.23%** | not idle — batchable |
| bpl : inside DDF | 57.8 | 27 | 4.69% | no |
| **den : vertical closed** | 17.95 | **70** | **3.75%** | **yes** |
| cia : E tick | 20 | 31 | 1.83% | no |
| cop : WAIT not met | 99.8 | 3.5 | 1.03% | yes |
| bpl : gate open, outside DDF | 24.2 | 12.6 | 0.91% | yes |
| bpl : idle (early return) | 17.95 | 3.8 | 0.20% | yes |
| cia : not an E tick | 80 | 0.5 | 0.12% | yes |
| everything else | | | ≈0 | |

The class fractions equal the busy guest's own window (DIWSTRT `$2C81`,
DIWSTOP `$2CC1`: lines 44-299, lores positions 129-448), which is the
determinism check on the instrument.

### The gap and the bound

- **Needed:** from 1.16× to 1.25× on the busy guest is **7.2%** of the
  run, with no margin.
- **A — strictly idle, summed = 6.01%.** The colour clocks on which
  some engine has nothing to do. This is the ceiling of any next-event
  scheduler: a perfect one, with zero overhead, skipping every such
  clock, recovers 6.01% — **less than the gap.**
- **B — Denise's border = 5.23%.** Not idle: every period emits the
  background colour into the Display Representation. But a run of
  identical units, producible in one sweep rather than four steps per
  colour clock.
- **C = A + B = 11.25%.**

The reading rule was written before the capture (pmu_profile.md,
"Reading the result"): *A < 7.2% ≤ C → skipping alone is insufficient;
the recovery must be a Denise-representation change as much as a
scheduler.* That is the bucket the data select.

### What the data say beyond the rule

1. **The per-engine gates have already done E1's work.** Disk, serial
   and the blitter cost ≲1 cycle per colour clock; the Copper's WAIT
   3.5; the fetch engine's idle return 3.8. RTF-3's three releases
   harvested, engine by engine, what a global scheduler would harvest,
   and left 6% — of which **3.75 points are one engine in one state:
   Denise with the vertical window closed**, costing 70 cycles per
   colour clock to emit four identical background units.
2. **Denise inside the window is the machine.** 194 cycles per colour
   clock — 48.5 per hires period — for a one-bitplane lores display with
   no sprite: the pipeline's own per-period cost (serializer, window,
   sprites, priority, colour, three representation writes, HAM hold).
   33.7% of the run. A quarter off this one class is worth 8.4% — more
   than the entire idle budget. This is what convention **C-DN8**'s
   trigger names — "measured Core 0 per-line video cost on the Pi 4
   exceeding the Platform Output line budget — remedy on the
   presentation side" — and it is now measured.
3. **The output cost is removable from Core 0 without touching the
   model.** Busy without output is exactly 1.25×. The ~6% is bandwidth
   spent by Core 0 writing the framebuffer; the display release can move
   that copy to the DMA engine, or halve its bytes, or both. That alone
   puts busy + output *at* the line, not above it.

## Decisions

### D1 — E1 is evaluated and NOT adopted

Next-event scheduling of the chipset tick — replacing ADR-0015 D5's
iteration of idle colour clocks by arithmetic over the next scheduled
event, amending ADR-0013 D1 and ADR-0015 D4/D5 — is **not adopted**.

Grounds, all measured: its ceiling on the normative referent is 6.01%
of the run against a 7.2% need; the return would be bought by changing
the one mechanism every other decision is timed by (dossier §6's own
warning), with its equivalence proof (no skipped span may cross an event
that generates a bus cycle) as the whole cost; and the engines it would
schedule are already at or near their floor. The dossier ranked E1
highest by its *idle-machine* ceiling; on the busy machine, which is the
criterion's referent, that ceiling is mostly spent.

E1's register entry moves from "evaluation OPEN" to **"evaluated 2026-
09-06, not adopted"**, with one reopening trigger: D2 and D3 delivered
and measured, D4 evaluated, and busy + output still below 1.25× on the
reference configuration. No other trigger reopens it.

### D2 — Denise's out-of-window fast path: ADR-0042's gate extended to steps 4-6

The Denise quiescence gate (ADR-0042 D3) skips steps 1-3 of the
per-period loop — serializer shift, history shift, tap — when
`den_pf_quiet` holds, because under that predicate every value those
steps would produce is already present. **This decision extends the
same argument to steps 4-6 — window compare, sprite merge and collision,
emit — for the colour clocks on which no period is inside the display
window and both quiescence flags hold:**

> predicate: `den_pf_quiet == 1 && den_spr_quiet == 1` and neither
> lores position of the colour clock (`2·hpos`, `2·hpos+1`) lies in
> `[HSTART, HSTOP)` with the vertical window open — which includes every
> colour clock of a vertically-closed line.

Under it, for each of the four periods, step 4 yields `in_window = 0`
and the background colour; step 5's sprite merge yields the background
unchanged with no presence (that is what `den_spr_quiet` asserts — no
channel armed, shifting or holding output) and its collision step sets
no bit (no playfield code, no sprite presence); step 6 writes
`(COLOR00, code 0, presence 0)` and sets `den_hold = COLOR00`. The fast
path emits exactly that tuple four times and sets the hold once. **Every
value is the value the full path produces**, so the two are equivalent
at every inter-tick instant — the equivalence D4 of ADR-0042 already
proves for steps 1-3, now stated for steps 4-6.

Granularity is **per colour clock, never per line**: COLOR00 can change
only between ticks (a Copper MOVE lands through the write path after
`cop_tick`), so a per-CCK fast path sees every change the full path
sees; a per-line sweep would not, and is rejected (Alternatives, A3).

Measured bound: **≤ 9.0% of the busy run** (vertical-closed 3.75% +
border 5.23%), the whole cost of those two classes. *Projection, to be
replaced by the release's own target measurement:* a fast path of ~10-15
cycles per colour clock against the measured 70-74 recovers ~7% —
busy ≈ 1.34×, busy + naive output ≈ 1.25×.

Implemented by **R0439**, an RTF release under the Custom Chipset
milestone's real-time-fidelity track, as an **amendment to ADR-0042**
(a D3' guard) written by that release, with ADR-0042 D4's proof shape:
the fifteen Denise-state goldens reproduced byte for byte, the frozen
R0362 and busy guests bit-identical, a structural check that the
predicate is spelled once, and the per-class PMU figure for `den:vclosed`
and `den:border` as its Gate 4 target measurement. Manifest §7.3 order
holds: fidelity first (equivalence proven, then measured), performance
last (the projection is not a claim).

### D3 — The output copy leaves Core 0: the display release's charge

The ~6% Platform Output cost is Core 0 writing 912 × 313 × 4 bytes per
frame into the framebuffer. It is a **Platform Output convention** (ADR-
0044 D3 left buffering and pacing to the display/pacing release; the
underrun/present policies are output conventions per ADR-0046 R1), not
machine behaviour. That release's ADR decides among, and measures:

- the BCM2711 DMA engine copying each completed line from a small,
  cache-resident staging buffer into the framebuffer;
- a 16-bit framebuffer format (RGB565: 12-bit colour loses nothing),
  halving the bytes;
- the VideoCore scaling a narrower framebuffer, where the content
  allows.

This ADR decides only that the copy is **off Core 0 or halved or both**,
and that the release re-measures busy + output under the frozen method.
Model untouched; zero fidelity exposure.

### D4 — Denise's in-window cost: C-DN8 has fired; its release is opened only if needed

The C-DN8 trigger is declared **fired** (33.7% of the busy run, 194
cycles per colour clock, measured). Its remedy — the per-period cost of
the pipeline itself — is the largest single lever and the most
fidelity-sensitive: it touches the serializer, priority and colour path
whose every convention (C-DN1…C-DN8, C-DS9) was decided against the
Hardware Manual. It is therefore **evaluated after D2 and D3 are
measured**, and opened as its own release with its own ADR only if
busy + output on the reference configuration is still below 1.25× — or
at the line, where Francesco's margin decision (findings.md, ruling
constraint 3) is taken first. Nothing in the pipeline changes under this
ADR.

### D5 — The closure rule is unchanged, and the order is fixed

RTF-3 closes when **busy + output ≥ 1.25×** on the frozen busy guest,
reference configuration, frozen method — unchanged, no margin
revisitation. The order: **R0439 (D2) → busy re-measure** (the same
instrument, `none` runs) **→ the display release (D3) → busy + output
re-measure → the rule.** A result at the line (1.24-1.25×) is an open,
recorded decision, not an outcome. The per-class PMU instrument stays in
the tree, off by default and byte-identical when off, as the Gate 4
target instrument of each of these releases.

## Alternatives considered and rejected

- **A1 — E1 as designed (global next-event scheduling).** Ceiling 6.01%
  < 7.2%, measured. Rejected on data, not on cost.
- **A2 — E1 restricted to Denise (a per-line event table for the
  display window).** It is D2 wearing the time-advance mechanism: the
  same 9% ceiling, plus the ADR-0013/0015 amendment and its equivalence
  proof. D2 recovers the same classes with a per-CCK guard and no change
  to how time advances. Rejected as strictly dominated.
- **A3 — a per-line background sweep in Denise** (emit the border line
  in one pass at hpos 0). Faster than D2 but not equivalent: a Copper
  MOVE to COLOR00 mid-line changes the background for the remaining
  periods, and the busy guest's own list does exactly that at line
  boundaries; sprites may appear in the border. Rejected on fidelity.
- **A4 — relax the criterion or the referent** (a lower line; a
  "realistic" workload instead of the busy guest). Forbidden by the
  ruling that opened this evaluation (constraint 3): the busy guest is
  the normative referent and the margin is not revisited to manufacture
  a pass.
- **A5 — change the reference platform** (a Cortex-A76 board). Out of
  Roadmap §12's scope; a §4.5.1 decision of Francesco's own, not a
  remedy this ADR may propose.
- **A6 — give up real-time execution.** The third of the milestone
  proposal's three options; §4.5.1, Francesco's. The data do not require
  it: D2 + D3 project above the line, and D4 is unspent.
- **A7 — start with D4 (the biggest lever).** Largest return, largest
  fidelity surface, no equivalence-by-construction; taken only if the
  two provable levers leave the gap open (§7.3: fidelity before
  performance).

## Consequences

- **E1 is closed as evaluated and not adopted**; the milestone proposal's
  "Outside the three" section and the dossier's Group E are annotated to
  this ADR; the Roadmap's mention of E1 as the structural follow-on is
  discharged by this record.
- **R0439 opens** (Denise out-of-window fast path; ADR-0042 amendment;
  RTF track). **The display/pacing release** carries D3 as a stated
  charge in its Gate 0. **C-DN8** is marked fired in the conventions
  register with D4 as its disposition.
- **RTF-3 stays open** until D5's rule is met.
- The **per-engine, per-class PMU instrument** becomes a standing
  research instrument (`include/aminds/am_engine_profile.h`, off by
  default; the one test-layer accommodation in
  `tests/check_denise_structure.sh` (6) is recorded in pmu_profile.md).
- **Cost of this decision if wrong:** if D2's fast path measures well
  below its bound, or D3 recovers little, the sequence reaches D4
  sooner; nothing decided here has to be undone, because none of it
  changes the time-advance mechanism or the pixel pipeline.

## Future implications

- Every future engine release under this milestone owes the same
  per-class profile on the busy guest at its Gate 4 (the realtime-is-
  fidelity rule), read against this ADR's table.
- A future guest that keeps Denise's window open for more of the frame
  (an overscan display) shrinks D2's classes and grows D4's: D4's
  evaluation must use such a guest as **supplementary** evidence, the
  frozen busy guest remaining the referent.
- The 40% of the busy run outside the nine engines (CPU model, bus,
  timing, the tick's own glue) is unprofiled. It is the next
  instrument's subject if D2-D4 are exhausted — and the point at which
  E1's reopening trigger (D1) would be tested.
