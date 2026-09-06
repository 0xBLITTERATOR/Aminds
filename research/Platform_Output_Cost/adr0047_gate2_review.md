# ADR-0047 — blind Gate 2 Architecture Review

- **Reviewer model:** Opus (`claude-opus-5`), effort Max, invoked as the
  `gate-architecture-review` subagent under the Gate Model Policy's
  ordinary escalation rule (rule 13). **No Machine Timing design-phase
  override applies**: that phase closed 2026-08-24 (`CLAUDE.md`, the
  retained override section), and this review sits in the Custom Chipset
  milestone's RTF-3 track. No Fable invocation was attempted and none was
  required; this is the frontmatter default, not a fallback, and nothing
  is being recorded here as a rule-14 substitution.
- **Date:** 2026-09-06.
- **Mode:** **BLIND.** Worked from the files only: the ADR, its two PMU
  sessions and their raw capture, ADR-0013/0015/0037/0038/0039/0042/0044/
  0046, the conventions register, the RTF dossier and milestone proposal,
  `src/machine/am_chipset.c`, `include/aminds/am_chipset.h`,
  `tests/check_denise_structure.sh`, and Manifest §4.5.1, §6.3, §6.4,
  §6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3. The author's
  conclusions were re-derived, not accepted.
- **Authority:** this is a recommendation to Francesco. Gate 2 is not
  passed by this document (Manifest, *Human and AI Collaboration*;
  Roadmap §3).

---

## VERDICT: **FAIL** — re-attemptable after B-1, B-2 and B-3

The **data chain reproduces exactly**, the **bucket selection is correct
under all three readings of the pre-declared rule**, **D1's outcome is
robust** (no reading of E1 reaches 7.2%), and **D2's equivalence
conclusion is TRUE** — I could not construct a divergence between the
fast path and the full path under the stated predicate.

The ADR nevertheless fails Gate 2 on three counts, two of them
architectural rather than editorial:

- **B-1** — the central equivalence proof contains a **false lemma**
  that contradicts a *ratified* ADR's own recorded fact. The conclusion
  survives on a different ground the ADR never states.
- **B-2** — D2's stated fast-path shape **reverses a ratified structural
  decision (ADR-0042 D3) and breaks two ratified structural invariants**
  (`check_denise_structure.sh` checks (8) and (11)), one of which is the
  sole guard on convention C-DS9 — and the ADR names neither the
  reversal nor the rejected alternative it re-adopts.
- **B-3** — D4 reads convention **C-DN8's trigger to license the exact
  remedy the convention's own trigger text forbids**, on a truncated
  quotation, and reassigns its recorded owner.

None of the three requires D2's design to change. B-1 is a proof
correction; B-3 is a scope/ownership correction; B-2 requires the ADR to
*decide* an implementation shape it currently gets wrong in one clause.
A corrected draft should pass.

Finding count: **3 blocking (B), 8 conditions (C), 8 minor (m)**.

---

# B — Blocking

## B-1. The D2 collision lemma is false, and contradicts ADR-0042 D1

**Claim under review.** ADR-0047:181-182 — "*and its collision step sets
no bit (no playfield code, no sprite presence)*".

**Evidence it is false.** `den_collide`'s closed form
(`src/machine/am_chipset.c`:7347-7350) is exactly the `code == 0 &&
present == 0` case, and it **does** set a bit:

```c
if (code == 0u && present == 0u) {
    hits = (((clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & clxcon
             & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u)
           ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u;
}
```

ADR-0042 D1 says so in its own words (`docs/adr/0042-denise-quiescence-gate.md`:106-111):
"*the bits one in-window period contributes when `code = 0` and
`present = 0` are `PF1_PF2` iff `((clxcon >> 6) & clxcon & 0x3F) == 0`*".
The dossier says so too (`research/RealTime_Fidelity_Recovery/dossier.md`:266-268:
"*`den_collide` (bit 0 of CLXDAT set — **observable**: CLXDAT reads
$0001 from reset, ADR-0039's own fact)*"). So "no playfield code, no
sprite presence" is **not** sufficient to conclude "sets no bit"; on the
default machine (CLXCON = 0) it sets bit 0 on *every* such period.

**Why the conclusion nevertheless holds.** The operative ground is the
one the ADR does not give: `den_collide` returns before anything else
when the period is outside the window
(`src/machine/am_chipset.c`:7336-7338), which is convention C-CX1 under
ADR-0039 D3. D2's predicate forces `in_window = 0` on all four periods,
so the early return fires four times and `clxdat` is untouched. I
verified there is no other path: `clxdat` is ORed at exactly one site
inside this function (check (14) pins two writers file-wide), and the
MVBP/ENSP/ENBP logic is entirely below the window test.

**Fix.** Replace the ground: *"its collision step returns before its
closed form, because C-CX1 (ADR-0039 D3) confines collision to
in-window periods and the predicate makes every period out-of-window —
NOT because `code` and `present` are 0, which ADR-0042 D1's C-6 records
is insufficient on its own."* This is load-bearing: a future reader who
relaxes the window half of the predicate while keeping the quiescence
half would, on the ADR's current lemma, believe collisions still cannot
fire. They would.

## B-2. D2's stated fast-path shape reverses ADR-0042 D3 and breaks checks (8) and (11), unacknowledged

**Claim under review.** ADR-0047:183-184 — "*The fast path emits exactly
that tuple four times **and sets the hold once**.*" — together with a
predicate (ADR-0047:173-176) that is necessarily evaluated **once per
colour clock**, i.e. above the per-period loop.

**What is already decided.** ADR-0042 D3
(`docs/adr/0042-denise-quiescence-gate.md`:182-185) decides, in terms:
"***Nothing moves above the loop**; `hstart`, `hstop`, `vertical_open`
and the four locals are computed as today, and the window test stays the
per-period one*". The engine records why, naming the rejected
alternative and the Gate 2 finding behind it
(`src/machine/am_chipset.c`:7593-7602): "*a gate above the loop would
have needed a second spelling of node0071's rule, a fourth `den_spr`
assignment, **a second `den_hold` site** and a third clxdat writer …
(ADR-0042's rejected alternative (G), Gate 2 attempt 1's B-3)*".

**What breaks.** Two of those four objections bite on the shape as
stated, and both are enforced by ratified structural checks:

- **check (11)** (`tests/check_denise_structure.sh`:398-414; header
  95-102) requires **exactly one** `chipset->den_hold =` outside reset
  **and that it be `= rgb;`**. It exists specifically because C-DS9 is
  the one place the project overrides a literal sentence of the Hardware
  Manual (node008F) and "*the override is invisible in the emitted line
  whenever no sprite is armed*". "Sets the hold once" outside the loop
  is a **second** assignment site, from something that is not `rgb`.
- **check (8)** (`tests/check_denise_structure.sh`:344-359; header
  77-83) requires **exactly one** `chipset->den_spr[..][..] =` outside
  reset, **inside** the `AM_CHIPSET_DEN_LINE_PERIODS` guard. A fast path
  that emits four tuples of its own adds a second.

The remaining two objections do **not** bite, and the ADR should say so:
no third `bpl_vertical_open` caller is needed (the predicate reuses the
local computed at `am_chipset.c`:7563 — check (6) safe), and no third
`clxdat` writer is created (the fast path writes none — check (14)
safe).

**Fix — the ADR must decide the shape, and it currently does not.** The
shape that satisfies everything is available and should be named:
**hoist only the predicate; keep the four-iteration loop, the single
guarded three-store block and the single `den_hold = rgb;` site**, and
gate only the *computation* of steps 4-6 —

```
fast = den_pf_quiet && den_spr_quiet && !(window covers 2*hpos or 2*hpos+1);
for (q = 0; q < 4; q++) {
    if (fast) { in_window = 0; code = 0; rgb = den_color[0]; merged = rgb; present = 0; }
    else      { ...steps 4, 5, 5c exactly as today... }
    ...the ONE guarded store block, the ONE den_hold = rgb;...
}
```

— which is ADR-0042 D3's own shape extended, keeps checks (6), (8),
(10), (11), (12), (14), (15) untouched, and still removes the window
compare, the `den_sprites` and `den_collide` calls and the colour load
on 41.8% of colour clocks. If instead the loop is to be collapsed (which
is what "sets the hold once" implies, and what would actually reach the
projected 10-15 cyc/CCK), then the ADR must say so explicitly, must
propose the amendments to **ADR-0038 D4/D5** and to checks (8) and (11)
by name, and must carry the C-DS9 override's structural guard to a new
site — an §6.3 architectural change requiring Francesco's ratification,
not a Gate 3 detail.

Either way, **the ADR must name that it is re-adopting ADR-0042's
rejected alternative (G) / Gate 2 attempt 1's B-3**, and answer its four
objections one by one. Silently reversing a rejected alternative is the
class of defect the project's own convention discipline exists to catch.

## B-3. D4 reads C-DN8's trigger to license what C-DN8 forbids, on a truncated quotation

**The convention's own text.** `CUSTOM_CHIPSET_MILESTONE_STATE.md`:619
and `docs/adr/0037-denise-playfield.md`:855:

> trigger: measured Core 0 per-line video cost on the Pi 4 exceeding the
> Platform Output line budget — **remedy on the presentation side, never
> moving HAM out of the machine**; owner: **the Platform Output ADR**

ADR-0037's rendering is even more specific: "*the remedy is
**banding/scheduling on the presentation side**, never moving HAM out of
the machine*".

**What the ADR does with it.** ADR-0047:127-130 quotes the trigger and
**stops the quotation before "never moving HAM out of the machine"**.
ADR-0047:225-232 then declares the trigger fired and assigns its remedy
to "*the per-period cost of the pipeline itself … it touches the
serializer, priority and colour path*" — i.e. the **model side**, which
is the one place the convention's remedy clause excludes. It also
reassigns the disposition away from the recorded owner ("the Platform
Output ADR"), which in this ADR's own scheme is **D3**, not D4.

**A second problem in the same decision.** No "**Platform Output line
budget**" has ever been quantified. Sweeping the repository, the phrase
occurs only in the four places that *state the trigger*
(`CUSTOM_CHIPSET_MILESTONE_STATE.md`:619, `docs/adr/0037`:558 and 855,
`docs/adr/0042`:49) and in this ADR and `pmu_profile.md`. A threshold
that has never been defined cannot be declared exceeded by a whole-run
percentage (33.7%) that is not a per-line figure against it. Manifest
§7.2 forbids exactly this shape of unexplained constant.

**Fix.** Split the two claims:
1. Declare **C-DN8 fired** and record its disposition as **D3** — the
   presentation-side remedy the convention names, under its recorded
   owner (the Platform Output / display release's ADR). This is
   correct, in-boundary, and it is what the measurement actually
   supports (busy 1.25× without output; 1.16× with it).
2. Open **D4 (the Denise in-window per-period cost)** as its **own,
   newly named question with its own trigger**, not as C-DN8's
   disposition — or, if C-DN8's remedy clause is genuinely to be
   widened to the model side, propose that amendment explicitly, quote
   the clause in full, and put it to Francesco (§6.3).
3. Either define the "line budget" numerically (a per-line ns figure
   against the 63.9 µs PAL line at 227 CCK), or restate the fired
   condition as what was actually measured: busy + output below the
   1.25× criterion on the reference configuration.

---

# C — Conditions (apply before ratification; no redesign)

## C-1. The 7.2% comparison uses two different denominators

`A = 6.01%` is a share of the **busy-without-output** run (30.245 s,
≈45.2e9 cycles — `pmu_profile.md`:342). `7.2%` is a share of the
**busy-with-output** run (32.76 s — `pmu_profile.md`:182-185). ADR-0047:96-106
sets them side by side as though they shared a denominator.

Like-for-like, in absolute machine work:

| quantity | cycles | seconds @1.495 GHz | % of the 32.76 s busy+output run |
|---|---:|---:|---:|
| A (strictly idle) | 2.718e9 | **1.82 s** | **5.55%** |
| B (Denise border) | 2.367e9 | 1.58 s | 4.83% |
| C = A + B | 5.085e9 | 3.40 s | 10.38% |
| **needed** (1.16× → 1.25×) | 3.53e9 | **2.36 s** | **7.2%** |

**The error is conservative and changes nothing**: the true deficit
(1.82 s available against 2.36 s needed) is *larger* than 6.01 vs 7.2
suggests, and C still clears the need. Bucket unchanged. **Fix:** state
both denominators and give the absolute seconds, so the comparison is
audit-proof.

## C-2. The ceiling claim is neither the dossier's E1 nor disclosed as a reinterpretation

ADR-0047:99-101 calls 6.01% "*the ceiling of any next-event scheduler*".
Two readings exist and the ADR states neither:

- **E1 as the dossier designed it** — whole-colour-clock skipping:
  "*an idle colour clock would cost one comparison instead of the full
  tick*" (`dossier.md`:506-508). On the busy guest this recovers
  **≈ 0%**, not 6.01%: `aud:1ch` is non-idle on **99.997%** of colour
  clocks (`pmu_profile.md`:352), so there is essentially no colour clock
  on which every engine is idle. Under E1's own definition the answer is
  not "less than the gap" but "nothing at all".
- **E1 read generously as per-engine scheduling** — which is what the
  RTF-3 quiescence gates already are. That reading gives 6.01%, and it
  is the one the ADR uses.

The same asymmetry cuts the other way and should also be disclosed: a
whole-clock skip would additionally remove part of the unprofiled 40.4%
(the tick's glue, `enter_one_cck`, the nine call/returns, timing) — but
that recovery is unreachable for the same reason, so the ceiling is not
in fact understated in any usable way.

**Net: there is no reading under which E1 reaches 7.2%.** D1 is right,
and stating both readings makes it *more* right, not less. **Fix:** add
the two readings, the `aud:1ch` 99.997% fact, and the explicit sentence
that the generous reading is the one being used.

## C-3. Three misattributed citations (§6.4)

- **ADR-0047:214-215** — "*ADR-0044 D3 left buffering and pacing to the
  display/pacing release*". ADR-0044 D3
  (`docs/adr/0044-hal-display-sink.md`:115-133) says the opposite about
  buffering: "***The BUFFER policy is not deferred**, because a draw must
  have one, and it is stated as a decision: single-buffered*". Only the
  **governor** (pacing) and **double-buffering / the swap policy** are
  deferred. Fix the sentence.
- **ADR-0047:235-236 and 267** — "*findings.md, ruling constraint 3*",
  cited **twice for two different things**. `findings.md`:117-127 lists
  four **unnumbered** bullets; by position, #3 is "*Baseline delta must
  be explained first*", which is neither the referent (#1) nor the
  margin (#2). Cite by name, not by an invented ordinal.
- **ADR-0047:215-216** — "*the underrun/**present** policies are output
  conventions per ADR-0046 R1*". R1
  (`docs/adr/0046-hal-audio-sink.md`:6-8, 132-134) covers **the underrun
  policy only**. There is no "present policy" in R1. If a present/pacing
  convention is meant, it is ADR-0044 D3's deferred governor and must be
  cited as such.

None of these is fabricated whole-cloth — each points at a real document
that says something adjacent — but §6.4 and this project's own
Gate 2 record (ADR-0044 attempt 1's B2, a false provenance) hold the bar
at "says what the ADR says it says".

## C-4. The COLOR00 granularity argument is imprecise about the machine, and weaker than the facts allow

ADR-0047:186-188: "*COLOR00 can change only between ticks (a Copper MOVE
lands through the write path after `cop_tick`)*". A Copper MOVE lands
**inside** the chipset tick, in `cop_tick`, which ADR-0015 Decision 4's
per-CCK order (`docs/adr/0015-timed-bus-path.md`:211-222, as amended by
ADR-0040 D3) places **before** `den_tick`; a CPU write lands at step
(3), **after** `den_tick`.

The available argument is airtight and should replace it: `den_color[]`
has exactly **two** writers — `am_chipset_reset`
(`src/machine/am_chipset.c`:881) and `am_chipset_custom_write`
(`:1541`, the one path both the CPU and a Copper MOVE take) — and
ADR-0015 D4's order puts **every** in-tick writer (step (0), `bpl_tick`,
`cop_tick`, `spr_tick`) before `den_tick` and the CPU's granted access
after it. **No writer can land between two periods of one `den_tick`**,
so all four periods necessarily read one value. That is precisely
convention C-DN1's per-period rule
(`CUSTOM_CHIPSET_MILESTONE_STATE.md`:612) satisfied at CCK granularity,
and it is what makes A3 (the per-line sweep) wrong and D2 right. **Fix:**
say it that way, citing ADR-0015 D4 and C-DN1.

## C-5. ADR-0042 D2's "not invalidated" list needs one entry moved, and D2 does not say so

ADR-0042 D2 (`docs/adr/0042`:171-178) lists DIWSTRT/DIWSTOP under
*not invalidated*, with the reason "*read per period by both paths*".
D2 promotes them into the **predicate**. The granularity is fine —
`hstart`, `hstop` and `vertical_open` are already computed once per tick
(`src/machine/am_chipset.c`:7561-7563), so the predicate is evaluated at
exactly the resolution the window compare already has — but the register
list will be stale the moment D2 lands. **Fix:** the amendment must
restate that row (DIWSTRT/DIWSTOP: read per CCK by both paths, and now
gating).

## C-6. Three obligations the equivalence needs and the ADR omits

I verified all three; they are correct, but unstated:

1. **The `hpos == 0` publication block must still run**
   (`src/machine/am_chipset.c`:7528-7534: `den_done_units`,
   `den_done_vpos`, `den_cur ^= 1`, `den_units = 0`, `den_line_vpos`).
   The fast path is a per-period-loop optimisation, never a whole-tick
   skip. R0436's display hook reads the published buffers at this
   boundary.
2. **`den_units` must still advance under its bound guard**
   (`:7811-7816`). A `den_units += 4` that bypasses the
   `AM_CHIPSET_DEN_LINE_PERIODS` test would diverge at the bound — an
   unreachable case (912 = 4 × 228 ≥ any line), but check (8) requires
   the store to sit behind the guard and ADR-0037 D3 step 6 names it as
   a guard the tick may not fail past.
3. **The two end-of-tick re-derivations** (`:7857-7878`) **may be
   skipped, and this is provable rather than lucky**: each is guarded on
   `flag == 0`, the predicate requires both flags `== 1`, and `den_tick`
   is a *setter* of both and never a clearer (ADR-0042 D2; check (15)),
   so both blocks are no-ops under the predicate. **Fix:** state this
   explicitly — the reviewer's question "are they still executed?" has a
   better answer than "yes": "they are no-ops, here is why".

## C-7. Two residuals carry no owner and no reopening trigger

The pinned live-register discipline requires both. ADR-0047:309-312
("*the 40% of the busy run outside the nine engines … is unprofiled*")
and ADR-0047:291-294 (the PMU instrument as a standing research
instrument) are disclosed but unowned and untriggered. **Fix:** give each
a live-register row with an owner and a concrete trigger (e.g. the 40%
row's trigger = "D2 and D3 measured and busy + output still below
1.25×", which is also D1's reopening trigger — say so, they are the same
event).

## C-8. C-DN8 is marked fired in one place and not the other

ADR-0047:288-289 marks C-DN8 fired "*in the conventions register*".
ADR-0037 carries the same row in its own convention table
(`docs/adr/0037-denise-playfield.md`:855) and would then disagree with
the register. **Fix:** annotate ADR-0037's C-DN8 row in place, as R0428
and R0433 annotated theirs — the project's established practice.

---

# m — Minor / editorial

- **m-1.** The two sessions use different denominators for the same run:
  session 1 divides by **45.4e9** (`pmu_profile.md`:152, 30.245 s ×
  1.5 GHz), session 2 by **45.2e9** (`:342`, 30.245 s × 1.495 GHz).
  ≤0.5% relative; pick one and state it once.
- **m-2.** ADR-0047:272-273 calls "give up real-time execution" "*the
  third of the milestone proposal's three options*". In
  `milestone_proposal.md`:252-253 the order is E1, give up, change
  platform — it is the second.
- **m-3.** ADR-0047:4-5 attributes to Manifest §4.5.1 that "*a
  real-time-fidelity decision is his*". §4.5.1 (`Manifest`:746-758)
  classifies real-time execution as **Historical Fidelity** and says
  nothing about authority; the authority is §6.3 and the Preface. The
  shorthand has precedent (`milestone_proposal.md`:254), but cite both.
- **m-4.** The header's "*Amends: nothing ratified*" (ADR-0047:22) sits
  awkwardly against D2, which decides the **substance** of an ADR-0042
  amendment (the predicate, the equivalence, the bound) and defers only
  its transcription. Say that in the header.
- **m-5.** D2's strongest available argument is unused. The dossier's own
  §8 (`dossier.md`:582-584) names, as a §7.3 inversion, "*A1 in any form
  that changes WHEN a CLXDAT bit or a Display Representation line is
  written*". **D2 changes neither** — `clxdat` is not written outside the
  window at all, and `den_line`/`den_code`/`den_spr` are written four
  times per colour clock exactly as now. Citing this is the cleanest
  possible §7.3 disposition for D2.
- **m-6.** D2 is **dossier A1 extended** (`dossier.md`:261-290 — "*publish
  the line by fill instead of by period*"), not a new candidate, and the
  ADR never names A1. Naming it lets the ADR record a genuine finding:
  A1's own prediction, "***zero return on a working display***"
  (`dossier.md`:281-283), is **refuted by measurement** — with the
  standard Kickstart window (DIWSTRT $2C81 / DIWSTOP $2CC1), **41.8% of
  colour clocks are still out of window** (17.95% vclosed + 23.86%
  border, `pmu_profile.md`:353-354). That is worth stating: it is why D2
  is worth doing at all.
- **m-7.** `pmu_profile.md`:399 says the in-window period costs include
  "*two representation writes*"; there are **three**
  (`src/machine/am_chipset.c`:7812-7814 — `den_line`, `den_code`,
  `den_spr`). The ADR has it right (ADR-0047:126); correct the research
  note so the two do not disagree.
- **m-8.** D3's RGB565 option would amend **ADR-0044 D5** (the mapping)
  and the 32-bpp request in `src/hal/rpi4/am_fb_rpi4.h`:38-40
  (`AM_FB_RPI4_REQ_DEPTH 32u`). Say so, so the display release's Gate 0
  inherits the amendment as a stated charge rather than discovering it.

---

# What I verified and found correct — do not re-check

## The data chain (question A) — reproduces exactly

Recomputed from the raw capture
(`research/Platform_Output_Cost/08-R0438_Platform_Output_Cost.log`,
`[PMU]` lines 1377-1398) as (net cyc/CCK × %ofCCK × 134,784,170) ÷
45.2e9:

| class | recomputed | ADR |
|---|---:|---:|
| `den:vclosed` | 3.750% | 3.75% ✓ |
| `cop:wait` | 1.030% | 1.03% ✓ |
| `bpl:open-outDDF` | 0.908% | 0.91% ✓ |
| `bpl:idle` | 0.201% | 0.20% ✓ |
| `cia:noE` | 0.125% | 0.12% ✓ |
| **A** | **6.014%** | **6.01%** ✓ |
| `den:border` (B) | 5.236% | 5.23% ✓ |
| **C = A + B** | **11.25%** | **11.25%** ✓ |
| `den:window` | 33.671% | 33.66% ✓ |
| `aud:1ch` | 8.094% | 8.09% ✓ |
| `bpl:inDDF` | 4.688% | 4.69% ✓ |
| `cia:Etick` | 1.830% | 1.83% ✓ |
| **Denise total** | **42.657%** | **42.6%** ✓ |

Session 1 cross-checks: `den` 141.009 cyc/CCK × 134,784,170 ÷ 45.2e9 =
**42.04%** against session 2's 42.66% — two independent runs agreeing to
0.6 points. The 7.2% gap reproduces: 134,784,170 CCK ÷ 3.546895 MHz =
**38.00 s** of Amiga time; 38.00/1.16 = 32.76 s; 38.00/1.25 = 30.40 s;
2.36/32.76 = **7.203%**.

**The bucket is correct under all three readings**, which is worth
recording because it removes any suspicion of post-hoc re-reading:

| reading | A | C | bucket |
|---|---:|---:|---|
| as printed | 5.275% | 9.894% | A < 7.2 ≤ C ✓ |
| literal pre-declared ×0.935 | 4.932% | 9.251% | A < 7.2 ≤ C ✓ |
| corrected (÷ real run) | 6.01% | 11.25% | A < 7.2 ≤ C ✓ |

**The declared direction error is real and correctly diagnosed.** The
instrumented runs are 49.5-52.7e9 cycles against the real 45.2e9
(`08-*.log`:1338-1374), so `contrib_%run` **understates**; ×0.935 was
the wrong direction, and the corrected figures are the right ones to
carry forward (`pmu_profile.md`:335-346). The bucket is unchanged either
way, as the author says.

**The instrument's own determinism check holds.** DIWSTRT $2C81 /
DIWSTOP $2CC1 → V 44-299 (256 of 313 lines = 81.8% open; measured
vertical-open 82.05%) and lores 129-448 (320 positions = 160 of 227 CCK
= 70.5% of an open line; measured 58.19/0.8205 = **70.9%**). Border:
predicted 29.5%, measured 29.1%. The class fractions are the guest's own
geometry, to a few tenths of a point.

## D1 (question B) — outcome robust

Beyond C-2's disclosure point: I could construct no reading under which
E1-as-a-scheduler reaches 7.2%. Whole-clock skipping ≈ 0%; per-engine
skipping = 6.01% < 7.2% (and 1.82 s < 2.36 s absolute); reaching C
requires the border, which is not idle and needs D2's representation
change, not a scheduler. The dossier's own objections
(`dossier.md`:509-540) and the ADR-0013 D1 / ADR-0015 D4-D5 citations
(`docs/adr/0013`:188-195, `docs/adr/0015`:211-222 and 266-268) are
quoted accurately. The reopening trigger in D1 is well formed.

## D2 (question C) — the equivalence CONCLUSION is sound

Traced every path, and found **no divergence**:

- **Predicate ↔ code.** `p = 2*hpos + (q >= 2)` (`am_chipset.c`:7717) is
  exactly the two lores positions the ADR names; `in_window =
  vertical_open && p >= hstart && p < hstop` (`:7718`). The ADR's
  predicate is the precise negation for all four periods. ✓
- **Steps 1-3** are already skipped by ADR-0042 D3's existing guard
  (`:7604`) since `den_pf_quiet` is in the predicate; `b` stays 0 and is
  unread in the else branch. `hires`, `bpu`, `pf1h`, `pf2h` become dead
  — pure locals, safe to skip. ✓
- **Step 4** else branch: `code = 0; rgb = den_color[0]`
  (`:7740-7743`). `den_colour` is **not reached**, so HAM, EHB, dual
  playfield, PF2PRI and transparency cannot participate. I checked
  `den_colour`'s four paths (`:6800-6913`) — all are inside `in_window`.
  There is **no BPLCON0 COLOR bit modelled** (the defined bits are HIRES
  15, BPU 14-12, HOMOD 11, DBLPF 10, LACE 2 —
  `include/aminds/am_chipset.h`:1289-1293), so it cannot be a divergence
  source. ✓
- **Step 5** `den_sprites` early-returns as its **first statement** under
  `den_spr_quiet` (`:6986-6989`), writing `*out_present = 0` and
  returning `rgb` — reading no sprite state and writing none. Skipping
  the call is identical. ✓
- **Step 5c** — see B-1: right answer, wrong stated reason. ✓ (conclusion)
- **Step 6** `den_line = merged = COLOR00`, `den_code = 0`,
  `den_spr = 0`, `den_units++`, `den_hold = rgb = COLOR00`
  (`:7811-7817`). Four identical tuples; `den_hold` assigned four times
  to the same value. ✓
- **`den_hold` is not read during the tick** under the predicate: its
  only in-tick reader is `den_colour`'s HAM path (`:6845-6863`), which
  requires `in_window`. So collapsing four identical assignments is
  safe. Its **semantics** (C-DN2 as refined by C-DS9 — the *playfield*
  colour, border and line boundaries included) are preserved: COLOR00 is
  exactly what the full path holds there. ✓
- **Per CCK, never per line** is the correct granularity, and A3's
  rejection is right for the right reason (see C-4 for the stronger
  argument).
- **The predicate is conservative in the safe direction**: `den_spr_quiet`
  is re-derived only at `hpos == 0` (ADR-0042 D1/D2 — liveness late by up
  to one line), so the fast path fires *less* often than it could. Never
  the reverse. ✓
- **Bound arithmetic** ≤ 9.0% = 3.75 + 5.23 ✓. The projection is
  internally consistent: 8.98% × (1 − 12.5/72) ≈ 7.4% recovered →
  30.245 × 0.926 = 28.0 s → **1.357×** (the ADR's "≈1.34×" is
  conservative); busy + naive output → 32.76 − 2.24 = 30.52 s →
  **1.245×**, i.e. *just under* the line — which is exactly why D3 is not
  optional and why D5's "a result at the line is an open decision" is the
  right posture. Correctly labelled *projection*. ✓
- **R0439 is a free, never-used identifier** (§10.1) — the ledger's
  highest is R0438 (`CUSTOM_CHIPSET_MILESTONE_STATE.md`:876-887). ✓

## D3/D5 (question D) — architecture, not planning-in-disguise

- **D3 is a real boundary decision**, not release planning: it decides
  *that* the copy leaves Core 0 or halves, and *that* the mechanism is a
  Platform Output concern, while leaving the choice among three named
  mechanisms to the release that measures them. The boundary is right:
  §14.3 is respected in the correct direction (the platform adapts to the
  machine's output; the model is untouched), §14.4 puts framebuffer
  submission in the HAL, and the classification matches the standing rule
  that presentation policies are Platform Output conventions carrying no
  Historical-Fidelity claim (ADR-0046 R1's shape). The 912 × 313 × 4
  figure is exact (`src/hal/rpi4/am_fb_rpi4.h`:38-40). "12-bit colour
  loses nothing" under RGB565 is correct — OCS is 4 bits per channel.
  (Citation defects: C-3.)
- **D5 keeps the pre-declared rule intact**: ≥ 1.25×, frozen busy guest,
  reference configuration, frozen method, **no margin revisitation**, and
  a result at the line kept as an open recorded decision — matching
  `findings.md`:117-127 exactly. The fixed order (D2 → re-measure → D3 →
  re-measure → rule) is a genuine decision and the right one. ✓
- **D4 is legitimately deferred** ("*Nothing in the pipeline changes under
  this ADR*") and correctly identified as the most fidelity-sensitive
  lever. Its **scoping** is sound; only its **attachment to C-DN8** is
  not (B-3).

## Source discipline (question E)

Every citation was checked against its source. **No fabricated citation
was found** — no invented ADR decision, no invented convention, no
invented code behaviour. The three defects (C-3) are misreadings of real
documents plus one invented ordinal, not inventions. The one substantive
misreading of a convention's *meaning* is B-3.

## Alternatives, §6.3, §7.3, §6.5 (question F)

- **§7.5 structure complete**: problem (Context), alternatives (A1-A7),
  chosen solution (D1-D5), consequences, future implications. ✓
- **A1-A7 are honest and non-strawman.** A2 ("E1 restricted to Denise …
  strictly dominated") is the correct disposition. A4 and A5/A6 correctly
  refuse to relax the criterion or reach for decisions that are
  Francesco's under §4.5.1. A7 ("start with D4") is named and correctly
  ordered last on §7.3 grounds. The one gap is m-6 (A1 is not named).
- **§6.3**: the ADR **does not** unilaterally modify core architecture. It
  is PROPOSED, awaits ratification, and explicitly declines to amend the
  time-advance mechanism (ADR-0013 D1, ADR-0015 D4/D5) — which is the
  substantive architectural restraint of the whole document and it is
  correct. The one place it strays past "propose and analyse" is B-2's
  silent reversal and B-3's silent widening of a convention.
- **§7.3 order holds** for D1 (fidelity: refuses to touch the mechanism
  every other decision is timed by), D2 (equivalence first, projection
  explicitly not a claim), D3 (zero fidelity exposure), D4 (deferred
  *because* it is the most fidelity-sensitive), D5 (no margin
  manufacture). Performance never outranks fidelity anywhere in the
  document.
- **§6.5**: D2 is one guard in one function in one release, with no
  incidental refactoring. ✓
- **Milestone scope**: R0439 as an RTF release under the Custom Chipset
  milestone's RTF-3 track is within the active milestone
  (`CUSTOM_CHIPSET_MILESTONE_STATE.md`, RTF-3 open) and within Roadmap
  §12's scope. ✓
- **§14.2 / §15.6 / §16.2 / §16.3 (question F, boundaries)**: D2 touches
  no boundary. It stays inside `den_tick`, adds no cross-engine call, no
  new state, no new owner, no new coupling; it reads only chipset state
  the chipset owns (§15.6) and consults the same `bpl_vertical_open`
  helper by call rather than by copy (§7.2 / ADR-0037 D8, check (6)).
  The one boundary it *does* stress is the **structural-invariant
  surface** of ADR-0038 D4/D5 — which is B-2.

---

## Recommendation to Francesco

**Do not ratify as drafted.** The engineering is right and the
measurement work behind it is of high quality — the numbers reproduce
exactly, the pre-declared rule was honoured, the direction error was
self-declared and correctly corrected, and D2's fast path really is
equivalent. What fails is the *record*: a false lemma in the central
proof (B-1), an unacknowledged reversal of a ratified structural
decision (B-2), and a convention read backwards (B-3). All three are
correctable without changing D2's design or D1's outcome.

Suggested disposition: return the ADR for a second draft addressing
B-1..B-3 and C-1..C-8, then a second blind Gate 2 on the revision — the
same two-attempt shape ADR-0044 and ADR-0042 already went through.
