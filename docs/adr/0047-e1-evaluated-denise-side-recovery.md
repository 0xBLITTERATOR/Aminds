# ADR-0047 — E1 evaluated: next-event scheduling is not the lever; the real-time recovery after Platform Output is Denise-side and output-side

- **Status:** **RATIFIED by Francesco, 2026-09-06** — D1-D5 as proposed
  after attempt 2, with the 19/19 resolutions and the conditions
  applied. **Ratification notes recorded:** (R1) D1 acknowledged — E1
  evaluated and not adopted, closed by the data, the time-advance
  mechanism intact; (R2) the attempt-2 finding C-2 (a citation to a
  Roadmap mention of E1 that does not exist) is **reclassified BLOCKING
  under the letter of §6.4**, not a condition by precedent — the
  practical outcome is unchanged, the record must say a fabricated
  citation is blocking wherever it is found; (R3) C-DN8's disposition
  ratified as fired under its owner (the presentation side) with the
  trigger amended in place, the annotations in ADR-0037 and the register
  being bookkeeping, not a change to a frozen release — **and the
  amended trigger concretely defines the line budget that was missing**
  (D3 below, as amended); (R4) D5's rule, referent and order approved;
  the at-the-line case stays his open, recorded decision. **R0439 is
  authorised to open.** Two blind Gate 2 reviews (Opus): attempt 1 FAIL,
  attempt 2 PASS WITH CONDITIONS, all findings applied
  (`research/Platform_Output_Cost/adr0047_gate2_review.md`,
  `adr0047_gate2_review_attempt2.md`); at R0439's Gate 5 that history
  moves to its `docs/adr_history.md` and this header is cleaned.
  ***Annotated 2026-09-06, after ratification:*** *D2 was implemented as
  R0439, measured on the target and NOT adopted (a ~5% regression); see
  D2's and D5's annotations in place. R0439 closed the same day,
  implemented, measured, not shipped; its `docs/adr_history.md` carries
  the withdrawn ADR-0042 amendment.*
- **Date:** 2026-09-06.
- **Evaluation it closes:** **E1** (next-event scheduling), the
  Real-Time Fidelity Recovery dossier's Group E
  (`research/RealTime_Fidelity_Recovery/dossier.md` §6), held by
  Francesco's condition of 2026-09-05 (`milestone_proposal.md`, "Outside
  the three") and **opened for evaluation on 2026-09-06** by RTF-3's
  pre-declared re-measure rule
  (`research/Platform_Output_Cost/findings.md`, the ruling and the
  re-measure sections).
- **Data it is quantified from:** the two per-engine PMU profiling
  sessions on the reference target
  (`research/Platform_Output_Cost/pmu_profile.md`; raw capture
  `08-R0438_Platform_Output_Cost.log`), both under the frozen R0375
  method on the frozen busy guest, at the locked 1.5 GHz, cool,
  unthrottled. One denominator throughout: the real busy run, 30.245 s ×
  1.495 GHz (the measured MHz) = **45.2e9 cycles**. Every number is
  measured there unless marked *projection*.
- **Amends:** it does **not** amend ADR-0013 D1 or ADR-0015 D4/D5 (the
  time-advance mechanism) — that restraint is D1's content. **D2 decides
  the substance of an amendment to ADR-0042** (the predicate, the
  equivalence, the implementation shape, the bound, one register-list
  row) and defers only its transcription into ADR-0042 to R0439. D3
  charges the display release's ADR with an amendment to **ADR-0044 D5**
  if it takes the 16-bit option. **C-DN8** is declared fired, with its
  disposition under its recorded owner (D3) and its trigger amended in
  place.

## Context

### The condition and the measurements

RTF-3 (the quiescence gates: R0432 audio, R0433 Denise, R0434 serial)
brought the **idle** machine to 1.61× real time and the **busy** machine
— the frozen busy guest: one lores bitplane fetched every line, a Copper
list rewriting COLOR00 down the frame, one audio channel looping — to
1.30× (R0435, the build reserve spent), then 1.25× once the Platform
Output plumbing was present with its sinks detached (the honest current
baseline; the delta is explained in findings.md).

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
instrument's own 9.000 cycles/call calibrated out):

| engine | net cyc/CCK | share of the busy run |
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
| **den : window** (a period inside DIW) | 58.2 | **194** | **33.67%** | no |
| aud : one channel playing | 99.997 | 27 | 8.09% | no |
| **den : border** (vertical open, outside DIW horizontally) | 23.9 | **74** | **5.24%** | not idle — batchable |
| bpl : inside DDF | 57.8 | 27 | 4.69% | no |
| **den : vertical closed** | 17.95 | **70** | **3.75%** | **yes** |
| cia : E tick | 20 | 31 | 1.83% | no |
| cop : WAIT not met | 99.8 | 3.5 | 1.03% | yes |
| bpl : gate open, outside DDF | 24.2 | 12.6 | 0.91% | yes |
| bpl : idle (early return) | 17.95 | 3.8 | 0.20% | yes |
| cia : not an E tick | 80 | 0.5 | 0.12% | yes |
| everything else | | | ≈0 | |

The class fractions equal the busy guest's own window (DIWSTRT `$2C81`,
DIWSTOP `$2CC1`: lines 44-299, lores positions 129-448 — vertical open
82.05% measured against 81.8% from the registers; in-window share of an
open line 70.9% against 70.5%), which is the determinism check on the
instrument. Sessions 1 and 2 agree on Denise's total to 0.6 points
(42.0% vs 42.7%).

### The gap and the bound — in both denominators

The rule's numbers are ratios of Amiga time to wall time, and the two
runs they compare have different lengths. Stated like for like:

| quantity | cycles | seconds @1.495 GHz | % of the busy run (30.245 s) | % of the busy+output run (32.76 s) |
|---|---:|---:|---:|---:|
| **A — strictly idle** (den:vclosed, cop:wait, bpl:open-outDDF, bpl:idle, cia:noE) | 2.718e9 | **1.82 s** | **6.01%** | 5.55% |
| **B — Denise border** | 2.367e9 | 1.58 s | 5.24% | 4.83% |
| **C = A + B** | 5.085e9 | 3.40 s | 11.25% | 10.38% |
| **needed** (38.00 s of Amiga time: 1.16× = 32.76 s → 1.25× = 30.40 s) | 3.53e9 | **2.36 s** | 7.8% | **7.2%** |

In absolute machine work: **1.82 s of strictly idle time against 2.36 s
needed.** A is below the need in either denominator; C is above it in
either.

**What "the ceiling of a scheduler" means here — two readings, stated.**
E1 as the dossier designed it skips a *whole colour clock* when no
engine has scheduled work ("an idle colour clock would cost one
comparison instead of the full tick", dossier §6). On the busy guest
that recovers **≈ 0%**: the audio channel is playing on **99.997%** of
colour clocks (`aud:1ch`), so there is essentially no colour clock on
which every engine is idle. The generous reading — per-engine skipping,
which is what RTF-3's quiescence gates already are — recovers A = 6.01%.
**This ADR uses the generous reading**, and it is the one that makes D1
*less* favourable to itself. (A whole-clock skip would also remove part
of the unprofiled 40% outside the nine engines — the tick's glue,
`enter_one_cck`, timing — but that recovery is unreachable for the same
reason, so the ceiling is not understated in any usable way.)

The reading rule was written before the capture (pmu_profile.md,
"Reading the result"): *A < 7.2% ≤ C → skipping alone is insufficient;
the recovery must be a Denise-representation change as much as a
scheduler.* That is the bucket the data select — under the figures as
printed, under the literal pre-declared correction, and under the
corrected denominator alike (the review's table).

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
   than the entire idle budget.
3. **The output cost is removable from Core 0 without touching the
   model.** Busy without output is exactly 1.25×. The ~6% is bandwidth
   spent by Core 0 writing the framebuffer; the display release can move
   that copy to the DMA engine, or halve its bytes, or both. That alone
   puts busy + output *at* the line, not above it.
4. **A dossier prediction is refuted.** D2 below is the dossier's **A1**
   ("Denise: skip `den_tick` when no pixel can change … publish the
   line by fill instead of by period", §6 Group A) extended from the
   idle screen to the out-of-window colour clocks of a working display.
   A1's own expected return was "**zero return on a working display**,
   which is the case that matters for Historical Boot". Measured: with
   the standard Kickstart window, **41.8% of colour clocks are still out
   of window** (17.95% vertical-closed + 23.86% border). A1's value does
   not fall to zero when the display is on; it falls to 9% of the run.
   That is why D2 is worth doing.

## Decisions

### D1 — E1 is evaluated and NOT adopted

Next-event scheduling of the chipset tick — replacing ADR-0015 D5's
iteration of idle colour clocks by arithmetic over the next scheduled
event, amending ADR-0013 D1 ("advanced only by `am_timing_tick`, one CCK
per call") and ADR-0015 D4/D5 — is **not adopted**.

Grounds, all measured: under E1's own definition it recovers ≈ 0% on
the normative referent (one engine is never idle); under the generous
per-engine reading its ceiling is 1.82 s against 2.36 s needed; the
return would be bought by changing the one mechanism every other
decision is timed by (dossier §6's own warning), with its equivalence
proof (no skipped span may cross an event that generates a bus cycle) as
the whole cost; and the engines it would schedule are already at or
near their floor. The dossier ranked E1 highest by its *idle-machine*
ceiling; on the busy machine, which is the criterion's referent
(findings.md, the ruling: "the busy guest is the normative referent"),
that ceiling is mostly spent.

E1's register entry moves from "evaluation OPEN" to **"evaluated 2026-
09-06, not adopted"**, with one reopening trigger: D2 and D3 delivered
and measured, D4 evaluated, and busy + output still below 1.25× on the
reference configuration. No other trigger reopens it. (The same event
is the trigger of the unprofiled-40% residual in Consequences; they are
one event, recorded twice on purpose.)

### D2 — Denise's out-of-window fast path: ADR-0042's gate extended to steps 4, 5 and 5c

> ***Annotated 2026-09-06, in place, after ratification — the measured
> outcome (R0439).*** D2 was transcribed into ADR-0042 as D3', implemented
> in the decided shape (predicate hoisted, loop kept, single store and
> hold sites), proven equivalent (twenty-nine goldens, every mutation
> caught) and **measured on the reference target: NOT a recovery — a
> regression of ~5% of the busy run** (`den:vclosed` 70.1 → 65.1 and
> `den:border` 73.6 → 67.1 cycles/CCK, but `den:window` 194.0 → 218.2 and
> every engine's run slower; `releases/R0439_…/tests/target/01-…log`).
> The projection below ("25-30 cycles per colour clock against 70-74,
> ~5.5% recovered") was wrong in its premise: the out-of-window cost is
> mostly the per-period work the shape KEEPS (three stores, the bound
> test, the hold, the loop), and the added predicate and per-period branch
> tax the in-window periods. **D2 is not adopted; R0439 is recorded as
> implemented, measured, not shipped** (its branch kept). The bound
> (≤ 9.0%) stands as a bound; the lever that would reach it is the
> collapsed loop A8 rejects — Q-DN-COST's design space (D4), not a gate.
> D5's order proceeds to D3 without D2's contribution.


**Lineage.** This is dossier **A1**, extended; and it is the decision
ADR-0042 D3 already took for steps 1-3 — "one guard over steps 1, 2 and
3, inside the per-period loop", because under `den_pf_quiet` every
value those steps would produce is already present — now taken for
steps 4, 5 and 5c under a wider predicate. *(Amended in place 2026-09-09
by ADR-0053 D1, R0445, implementation only: steps 1, 2 and 3 and their
one guard are now taken ONCE PER COLOUR CLOCK, above the per-period
loop, in `den_shift_cck` — no longer "inside the per-period loop". The
tail's shape this decision extended — steps 4, 5 and 5c per period — is
unchanged, and D2 (withdrawn by R0439) would have to be re-derived on
that new substrate if ever re-opened.)*

**Predicate**, evaluated once per tick from the locals `den_tick`
already computes once per tick (`hstart`, `hstop`, `vertical_open` —
no new call, no second spelling):

> `den_pf_quiet == 1 && den_spr_quiet == 1` and neither lores position
> of the colour clock (`2·hpos`, `2·hpos+1`) lies in `[HSTART, HSTOP)`
> with the vertical window open — which includes every colour clock of
> a vertically-closed line.

**Equivalence, step by step, under the predicate** (the review traced
every path and found no divergence; the grounds below are the ones that
hold, corrected where attempt 1's were wrong):

- *Steps 1-3* are already skipped by ADR-0042 D3's guard, since
  `den_pf_quiet` is in the predicate.
- *Step 4* (window compare, colour): `in_window = 0` for all four
  periods, so the else branch yields `code = 0` and `rgb =
  den_color[0]`; `den_colour` — where HAM, EHB, dual playfield and
  priority live — is not reached.
- *Step 5* (sprites): `den_sprites` returns as its **first statement**
  under `den_spr_quiet`, writing `present = 0` and returning `rgb`
  unchanged; it reads no sprite state. Skipping the call is identical.
- *Step 5c* (collision): `den_collide` **returns before its closed
  form** because it is confined to in-window periods — convention
  **C-CX1 (ADR-0039 D3)** — and the predicate makes every period
  out-of-window. **Not** because `code` and `present` are 0: ADR-0042
  D1's C-6 records that with `code = 0, present = 0` *in-window* the
  closed form sets CLXDAT `PF1_PF2` whenever `((CLXCON >> 6) & CLXCON &
  $3F) == 0` — on the default machine, on every such period. The window
  half of the predicate is therefore load-bearing for the collision
  argument on its own, and may not be relaxed while the quiescence half
  is kept.
- *Step 6* (emit) and `den_hold` are **not skipped** (see the shape):
  they write `(COLOR00, 0, 0)` and `den_hold = rgb = COLOR00` four times,
  exactly as the full path does.
- *The `hpos == 0` publication block* (`den_done_units`,
  `den_done_vpos`, `den_cur ^= 1`, `den_units = 0`, `den_line_vpos`)
  runs unchanged: the fast path is a per-period-loop optimisation,
  never a whole-tick skip. R0436's display hook reads the published
  buffers at that boundary.
- *`den_units`* advances inside the loop, behind the
  `AM_CHIPSET_DEN_LINE_PERIODS` guard, as today.
- *The two end-of-tick re-derivations* are **no-ops under the
  predicate, provably**: each is guarded on its flag being 0, the
  predicate requires both flags to be 1, and `den_tick` sets the flags
  and never clears them (ADR-0042 D2; structural check (15)).

**Why all four periods read one COLOR00 — the granularity argument,
stated correctly.** `den_color[]` has exactly two writers:
`am_chipset_reset` and `am_chipset_custom_write` — the one path both a
CPU write and a Copper MOVE take. ADR-0015 D4's per-CCK order puts every
in-tick writer (`cop_tick` among them) **before** `den_tick` and the
CPU's granted access **after** it. No writer can land between two
periods of one `den_tick`; the four periods of a colour clock
necessarily read one value. That is convention C-DN1's per-period rule
satisfied at colour-clock granularity — and it is exactly why a
per-*line* sweep (A3) is not equivalent (a MOVE landing at any later
colour clock of the line changes the background for the periods after
it) while a per-*CCK* guard is.

**Shape — decided here, because attempt 1 got it wrong in one clause.**
Attempt 1 said "sets the hold once", which implies a collapsed loop and
a second `den_hold` site: that re-adopts **ADR-0042's rejected
alternative (G), "a single gated clock ABOVE the loop"** — Gate 2
attempt 1's B-3, rejected by D3's own rule "*nothing moves above the
loop*" — and the engine records its four objections in place (a second
spelling of node0071's rule, a fourth `den_spr` assignment, a second
`den_hold` site, a third `clxdat` writer). This ADR names that
alternative and answers the four, one by one, with the shape it
decides:

> **hoist only the predicate; keep the four-iteration loop, the single
> guarded three-store block and the single `den_hold = rgb;` site; gate
> only the *computation* of steps 4, 5 and 5c.** Per period, when the
> predicate holds: `in_window = 0; code = 0; rgb = den_color[0];
> merged = rgb; present = 0;` — then the one store block and the one
> hold assignment, exactly as today.

1. *A second spelling of node0071's rule?* No — the predicate reuses the
   tick's own `hstart`/`hstop`/`vertical_open`, computed once per tick
   at the top of `den_tick`; no new `bpl_vertical_open` call
   (check (6) safe).
2. *A fourth `den_spr` assignment?* No — the single guarded store block
   stays the only writer (check (8) safe).
3. *A second `den_hold` site?* No — `den_hold = rgb;` stays the only
   site, and `rgb` is COLOR00 there (check (11) safe; C-DS9's override
   of node008F keeps its sole structural guard).
4. *A third `clxdat` writer?* No — `den_collide` is not called and the
   fast path writes no collision bit (check (14) safe).
5. And the two checks the four objections do not name are untouched
   too: (10) (`den_sprites` at exactly one call site) and (12)
   (`den_collide` at one site, textually after `den_sprites`, inside
   `den_tick`) — both calls stay at their sites, in the else branch, in
   the same textual order.

The shape ADR-0042 chose for steps 1-3 is kept for steps 4-5. **The
collapsed-loop variant is rejected** (Alternatives, A8): it would need
amendments to ADR-0038 D4/D5 and to checks (8) and (11) and a new home
for C-DS9's guard — an §6.3 change with a fidelity surface, for a few
cycles per period.

**§7.3 disposition.** Dossier §8 names, as an inversion of §7.3, "A1 in
any form that changes WHEN a CLXDAT bit or a Display Representation
line is written". D2 changes neither: no collision bit is written
outside the window at all, and `den_line`/`den_code`/`den_spr` are
written four times per colour clock, at the same instants, as now.

**Bound and projection.** Measured bound: **≤ 9.0% of the busy run**
(vertical-closed 3.75% + border 5.24%), the whole cost of those two
classes. *Projection, to be replaced by R0439's own target
measurement:* with the loop kept, the fast path costs roughly 25-30
cycles per colour clock (four iterations of constant assignments, three
stores, the hold, the bound test) against the measured 70-74 —
recovering ~5.5% of the run: busy ≈ 1.32×; busy + the present output
≈ 1.22×, **below the line**. D2 alone does not reach 1.25× with output;
D2 and D3 together are projected to **≈ 1.32×** (D2's ~1.66 s plus
D3's ~2.24 s copy off the 32.76 s output run, the audio tap's ~0.28 s
remaining: 28.9 s). That is why D5 fixes the order and why D3 is not
optional.

**Register-list correction (ADR-0042 D2).** ADR-0042 D2's
"not invalidated" list carries DIWSTRT/DIWSTOP with the reason "read
per period by both paths". Under D2 they also **gate**: the amendment
restates that row as "read once per colour clock by both paths, and
gating the fast path" — no invalidation is needed, because the
predicate is evaluated at exactly the resolution the window compare
already has.

Implemented by **R0439**, an RTF release under the Custom Chipset
milestone's real-time-fidelity track, as the **amendment to ADR-0042**
(a D3' guard) that release writes, with ADR-0042 D4's proof shape: the
twenty-four Denise-state goldens reproduced byte for byte, the frozen R0362
and busy guests bit-identical, a per-line comparison of the Display
Representation between gated and ungated builds over one PAL frame at
two DIWSTRT settings (the dossier's own instrument for A1), a structural
check that the predicate is spelled once, and the per-class PMU figures
for `den:vclosed` and `den:border` as its Gate 4 target measurement.
Manifest §7.3 order holds: fidelity first (equivalence proven, then
measured), performance last (the projection is not a claim).

### D3 — The output copy leaves Core 0: the display release's charge, and C-DN8's remedy

The ~6% Platform Output cost is Core 0 writing 912 × 313 × 4 bytes per
frame into the framebuffer. It is a **Platform Output convention**, not
machine behaviour: ADR-0044 D3 decided the buffer policy
(single-buffered) and deferred the **governor** (pacing) and
**double-buffering / the swap policy** to the display/pacing release;
ADR-0046 R1 classified the audio underrun policy as an output-layer
convention carrying no Historical-Fidelity claim, and the same
classification applies to the present path. That release's ADR decides
among, and measures:

- the BCM2711 DMA engine copying each completed line from a small,
  cache-resident staging buffer into the framebuffer;
- a 16-bit framebuffer format (RGB565: OCS colour is 4 bits per
  channel, so nothing is lost), halving the bytes — **an amendment to
  ADR-0044 D5** (the mapping) and to `AM_FB_RPI4_REQ_DEPTH` (32 today),
  inherited by that release's Gate 0 as a stated charge;
- the VideoCore scaling a narrower framebuffer, where the content
  allows.

This ADR decides only that the copy is **off Core 0 or halved or both**,
and that the release re-measures busy + output under the frozen method.
Model untouched; zero fidelity exposure.

**C-DN8 is declared fired, and D3 is its disposition.** The convention's
trigger, quoted in full from the register: "*measured Core 0 per-line
video cost on the Pi 4 exceeding the Platform Output line budget —
remedy on the presentation side, never moving HAM out of the machine;
owner: the Platform Output ADR*" — and ADR-0037's own convention table
renders the same clause as "*the remedy is banding/scheduling on the
presentation side, never moving HAM out of the machine*". Two
corrections to attempt 1: (i) the
remedy clause points at the **presentation side** and the owner is
**the Platform Output ADR** — in this ADR's scheme that is D3, under the
display release's ADR, not the Denise pipeline; (ii) no "Platform
Output line budget" has ever been defined numerically anywhere in the
repository, so the trigger cannot be declared exceeded against it
(§7.2). The condition actually met is the one measured: **busy + output
below the 1.25× criterion on the reference configuration, with Core 0's
video cost — Denise 42.7% of the run plus the ~6% copy — the reason.**
**The amended trigger is the line budget's definition** (ratification
note R3): Core 0's per-line video cost is within budget exactly when
busy + output holds ≥ 1.25× on the reference configuration under the
frozen method — the criterion, not a separate per-line figure, is the
budget, and no further numeric definition is owed.

### D4 — Denise's in-window per-period cost: a new question with its own trigger, opened only if needed

The Denise in-window cost — 33.7% of the busy run, 194 cycles per
colour clock, measured — is the largest single lever and the most
fidelity-sensitive: it is the per-period cost of the pipeline itself
(serializer, priority, colour), whose every convention (C-DN1…C-DN8,
C-DS9) was decided against the Hardware Manual. It is **not** C-DN8's
disposition (C-DN8's remedy clause excludes the model side; D3 is its
disposition). It is recorded here as its **own question, Q-DN-COST**,
with its own trigger: **D2 and D3 delivered and measured, and busy +
output on the reference configuration still below 1.25×** — or at the
line, where Francesco's margin decision (findings.md, the ruling — no
margin revisitation now; if the re-measure lands at the line the margin
is an open, recorded decision then) is taken first. If triggered, it opens as its own release
with its own ADR. Nothing in the pipeline changes under this ADR.

### D5 — The closure rule is unchanged, and the order is fixed

RTF-3 closes when **busy + output ≥ 1.25×** on the frozen busy guest,
reference configuration, frozen method — unchanged, no margin
revisitation (findings.md, the ruling). The order: **R0439 (D2) → busy
re-measure** (the same instrument, `none` runs) **→ the display release
(D3) → busy + output re-measure → the rule.** *(Annotated 2026-09-06:
R0439 measured and not shipped — busy stays at 1.25×; the order proceeds
to D3, whose projected effect alone puts busy + output AT the line, the
case Francesco's ruling keeps as his open, recorded decision.)* A result at the line
(1.24-1.25×) is an open, recorded decision, not an outcome. The
per-class PMU instrument stays in the tree, off by default and
byte-identical when off, as the Gate 4 target instrument of each of
these releases.

## Alternatives considered and rejected

- **A1 — E1 as designed (global next-event scheduling).** ≈ 0% under
  its own definition on the referent; 6.01% under the generous reading;
  both below 7.2%, measured. Rejected on data, not on cost.
- **A2 — E1 restricted to Denise (a per-line event table for the
  display window).** It is D2 wearing the time-advance mechanism: the
  same 9% ceiling, plus the ADR-0013/0015 amendment and its equivalence
  proof. D2 recovers the same classes with a per-CCK guard and no change
  to how time advances. Rejected as strictly dominated.
- **A3 — a per-line background sweep in Denise** (emit the border line
  in one pass at hpos 0). Faster than D2 but not equivalent: a Copper
  MOVE to COLOR00 landing at a later colour clock of the same line
  changes the background for the periods after it (the busy guest's own
  list moves COLOR00 at hpos 0 of chosen lines; a list may do so
  anywhere), and sprites may appear in the border. Rejected on fidelity
  — dossier §8's named inversion.
  *Erratum, annotated in place 2026-09-06 at R0439's Gate 0 (after
  ratification; the rejection stands, one of its grounds is restated):*
  "sprites may appear in the border" contradicts the ratified F-DS7
  (node006F: "You cannot display objects outside of the defined display
  window"; node00B4, node01CD) and the model, which clips sprites to the
  window in `den_sprites`. The sprite ground of A3's rejection is
  nevertheless real, and it is this: `den_sprites` records the
  **presence byte before the clip, window or not** (C-DS4), and the
  converters shift regardless of the window — so a per-line sweep would
  miss presence bits and converter state in the border whenever a sprite
  is live there, even though no sprite pixel is displayed. That is also
  exactly why `den_spr_quiet` is in D2's predicate. The COLOR00 ground
  alone already rejects A3.
- **A4 — relax the criterion or the referent** (a lower line; a
  "realistic" workload instead of the busy guest). Forbidden by the
  ruling that opened this evaluation: the busy guest is the normative
  referent and the margin is not revisited to manufacture a pass.
- **A5 — change the reference platform** (a Cortex-A76 board). The
  third of the milestone proposal's three options; out of Roadmap §12's
  scope; a §4.5.1 decision of Francesco's own, not a remedy this ADR may
  propose.
- **A6 — give up real-time execution.** The second of the three
  options; §4.5.1, Francesco's. The data do not require it: D2 + D3
  project above the line, and D4 is unspent.
- **A7 — start with D4 (the biggest lever).** Largest return, largest
  fidelity surface, no equivalence-by-construction; taken only if the
  two provable levers leave the gap open (§7.3: fidelity before
  performance).
- **A8 — D2 with a collapsed loop** (four tuples emitted by a fill, the
  hold set once). Cheaper per colour clock, but it is ADR-0042's
  rejected alternative (G): a second `den_hold` site and a second
  `den_spr` store, breaking structural checks (11) and (8) and moving
  C-DS9's only guard; it would need amendments to ADR-0038 D4/D5 and to
  both checks. Rejected: a few cycles per period against an §6.3 change
  with a fidelity surface. If R0439's measurement shows the kept loop
  leaves too little, this alternative returns to Francesco as an
  explicit proposal, never as a Gate 3 detail.

## Consequences

- **E1 is closed as evaluated and not adopted**; the milestone
  proposal's "Outside the three" section and the dossier's Group E are
  annotated to this ADR at ratification; the Roadmap carries no mention
  of E1 (checked, v1.3 and v1.4) — E1 exists only in the RTF research
  record — so no Roadmap edit is owed by this ADR.
- **R0439 opens** (Denise out-of-window fast path; ADR-0042 amendment,
  including the D2 register-list row; RTF track). **The display/pacing
  release** carries D3 as a stated charge in its Gate 0, with the
  ADR-0044 D5 amendment named. **C-DN8** is marked fired **at
  ratification** — in the conventions register **and in ADR-0037's own
  convention table, in place** (the practice R0428 and R0433 followed)
  — with D3 as its disposition and the line-budget definition as its
  owner's charge; **and its trigger text is amended in place at the
  same time**, because the condition actually met is not the one the
  row states: "*trigger (amended by ADR-0047, ratified 2026-09-06):
  busy + output below the 1.25× criterion on the reference
  configuration, Core 0's video cost the cause — this criterion IS the
  Platform Output line budget the original trigger named without
  defining*".
- **RTF-3 stays open** until D5's rule is met.
- **Two residuals, each with an owner and a trigger (live register):**
  - *The ~40% of the busy run outside the nine engines* (CPU model,
    bus, timing, the tick's own glue) is unprofiled. Owner: the RTF
    track (Francesco decides its opening). Trigger: D2 and D3 measured
    and busy + output still below 1.25× — the same event as D1's
    reopening trigger and Q-DN-COST's; the next instrument's subject.
  - *The per-engine, per-class PMU instrument* stays as a standing
    research instrument (`include/aminds/am_engine_profile.h`, off by
    default, byte-identical when off; its one test-layer accommodation
    in `tests/check_denise_structure.sh` (6) is recorded in
    pmu_profile.md). Owner: the research activity. Trigger: every
    RTF/Denise release's Gate 4 target measurement uses it; the
    accommodation is revisited if check (6) changes.
- **Cost of this decision if wrong:** if D2's fast path measures well
  below its bound, or D3 recovers little, the sequence reaches D4 (and
  A8) sooner; nothing decided here has to be undone, because none of it
  changes the time-advance mechanism or the pixel pipeline.

## Future implications

- Every future engine release under this milestone owes the same
  per-class profile on the busy guest at its Gate 4 (the realtime-is-
  fidelity rule), read against this ADR's table.
- A future guest that keeps Denise's window open for more of the frame
  (an overscan display) shrinks D2's classes and grows Q-DN-COST's: that
  question's evaluation must use such a guest as **supplementary**
  evidence, the frozen busy guest remaining the referent.
- The point at which E1's reopening trigger, Q-DN-COST's trigger and the
  unprofiled-40% trigger fire is one event; if it comes, the three are
  evaluated together, from a profile of the remaining 40%.
