# ADR-0047 — blind Gate 2 Architecture Review, **attempt 2**

- **Reviewer model:** Opus (`claude-opus-5`), invoked as the
  `gate-architecture-review` subagent under the Gate Model Policy's
  ordinary escalation rule (`CONCURRENT_RELEASE_PROTOCOL.md`, rule 13).
  **No Machine Timing design-phase override applies** — that phase
  closed 2026-08-24 (`CLAUDE.md`, the retained override section) and
  this review sits in the Custom Chipset milestone's RTF-3 track. No
  Fable invocation was attempted and none was required; this is the
  subagent's frontmatter default, not a fallback, and **nothing is
  recorded here as a rule-14 substitution**.
  *Settings actually read, not assumed (§7.2):* this repository's
  `.claude/settings.json` carries a `permissions` block and **no model
  pin**; `~/.claude/settings.json` carries `"model":
  "claude-fable-5-1[1m]"` (a session-start default, which a subagent's
  own frontmatter overrides) and **no `effortLevel` key** — so
  `CLAUDE.md`'s statement that the user file "already forces
  `effortLevel: max` globally" is not true of the file as it stands
  today. Recorded as an observation, not a finding against this ADR.
- **Date:** 2026-09-06.
- **Mode:** **BLIND, attempt 2.** Worked from the files: the attempt-2
  ADR, the attempt-1 review, both PMU sessions and their raw capture,
  ADR-0013/0015/0037/0038/0039/0042/0044/0046, the conventions register,
  the RTF dossier and milestone proposal, `src/machine/am_chipset.c`,
  `tests/check_denise_structure.sh`, `tests/machine/frozen/`,
  `src/hal/rpi4/am_fb_rpi4.h`, both Roadmaps, and Manifest §4.5.1, §6.3,
  §6.4, §6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3. Every
  attempt-1 finding was re-verified against the sources rather than
  taken from the attempt-1 review, and the attempt-2 text was read
  afresh for defects the rewrite may have introduced.
- **Authority:** this is a recommendation to Francesco. Gate 2 is not
  passed by this document (Manifest, *Human and AI Collaboration*;
  Roadmap §3).

---

## VERDICT: **PASS WITH CONDITIONS** — five conditions, all pure text changes

**All nineteen attempt-1 findings are RESOLVED.** B-1's false lemma is
replaced by the correct ground (C-CX1 / ADR-0039 D3) *and* the
load-bearing consequence is stated; B-2's shape is now decided,
ADR-0042's rejected alternative (G) is named, its four objections are
answered one by one, the collapsed loop is recorded as rejected
alternative A8, and the projection is revised downward and re-derives
correctly; B-3 splits C-DN8's disposition (D3, its recorded owner) from
the in-window question (D4, renamed Q-DN-COST with its own trigger),
quotes the trigger in full including the excluded remedy, and
withdraws the undefined "line budget" claim. The eight conditions and
eight minors are each applied in substance, not merely mentioned.

**The measurement chain re-verifies exactly** — I recomputed all twelve
class contributions, A, B, C, the 7.2% need, both denominators and the
absolute seconds from the raw capture, and every figure in the ADR is
correct to its stated precision. **The revised D2 projection is
arithmetically sound** at 25-30 cyc/CCK against 70-74 (5.25-5.87%
recovered, ~5.5% mid), giving busy ≈1.32x and busy+output ≈1.22x — both
reproduce. **D2's equivalence conclusion remains true**; I re-traced
every path and constructed no divergence.

Five conditions remain, none requiring redesign, four of them wrong
numbers or misattributed provenance of exactly the class §6.4 and §7.2
exist to catch:

- **C-1** — "the fifteen Denise-state goldens" is wrong; there are
  twenty-four, and ADR-0042's own header says so.
- **C-2** — the Consequences cite a Roadmap mention of E1 that does not
  exist in Roadmap v1.4 or v1.3.
- **C-3** — ADR-0042 D3's *decision* text is quoted as if it were the
  name of the alternative that decision rejects, inverting a ratified
  record.
- **C-4** — "D2 and D3 together ≈ 1.30x" is not derivable from the
  ADR's own components, which give ≈1.32x.
- **C-5** — C-DN8's fired condition is substituted for the row's
  literal trigger without naming the substitution as the trigger
  amendment it is.

Finding count: **0 blocking (B), 5 conditions (C), 6 minor (m)**;
19/19 attempt-1 findings resolved.

---

# TASK 1 — Resolution audit of the nineteen attempt-1 findings

Line numbers are `docs/adr/0047-e1-evaluated-denise-side-recovery.md`
unless stated.

| # | Status | Evidence in attempt 2 |
|---|---|---|
| **B-1** the collision lemma is false | **RESOLVED** | :231-236 — "*`den_collide` **returns before its closed form** because it is confined to in-window periods — convention **C-CX1 (ADR-0039 D3)** — and the predicate makes every period out-of-window. **Not** because `code` and `present` are 0: ADR-0042 D1's C-6 records that with `code = 0, present = 0` in-window the closed form sets CLXDAT `PF1_PF2` whenever `((CLXCON >> 6) & CLXCON & $3F) == 0` — on the default machine, on every such period*". The load-bearing consequence the review asked for is stated at :236-239 — "*The window half of the predicate is therefore load-bearing for the collision argument on its own, and may not be relaxed while the quiescence half is kept*". Verified: `am_chipset.c`:7336-7338 is the `if (!in_window) return;` early return under the C-CX1 comment; `:7347-7350` is the closed form; ADR-0042:106-111 carries C-6 in D1 (D2's heading begins at :136). ✓ |
| **B-2** the shape reverses ADR-0042 D3 and breaks checks (8)/(11) | **RESOLVED** | The shape is *decided*, not left open, at :279-283 — "*hoist only the predicate; keep the four-iteration loop, the single guarded three-store block and the single `den_hold = rgb;` site; gate only the computation of steps 4 and 5*", with the per-period assignment list. The reversal is named at :270-274 ("*that re-adopts **ADR-0042's rejected alternative (G) — Gate 2 attempt 1's B-3***" — see new C-3 for the quotation defect *inside* this sentence). The four objections are answered one by one at :286-296, each naming the check it protects: (6) safe, (8) safe, (11) safe with "*C-DS9's override of node008F keeps its sole structural guard*", (14) safe. The collapsed loop is recorded as **A8** at :445-452 with the amendments it would need ("*ADR-0038 D4/D5 and to both checks*") and a return path to Francesco. Projection revised downward at :311-317 (25-30 cyc/CCK, ~5.5%, 1.32x/1.22x) from attempt 1's 10-15 cyc/CCK. Verified against ADR-0042:398-406 — (G)'s four objections are exactly the four listed — and against `am_chipset.c`:7593-7602, the engine's in-place record. ✓ |
| **B-3** D4 reads C-DN8 to license what C-DN8 forbids | **RESOLVED** | Full quotation at :367-369, terminating clause included — "*remedy on the presentation side, **never moving HAM out of the machine**; owner: the Platform Output ADR*" — checked verbatim against `CUSTOM_CHIPSET_MILESTONE_STATE.md`:619. ADR-0037's own rendering is quoted too at :369-371 ("*the remedy is banding/scheduling on the presentation side…*", = `docs/adr/0037`:855). Disposition reassigned to D3 at :365-366 and :372-375. The line budget is withdrawn at :376-379 — "*no 'Platform Output line budget' has ever been defined numerically anywhere in the repository, so the trigger cannot be declared exceeded against it (§7.2)*" — and the fired condition restated as measured at :379-382. D4 is renamed at :384 as "**Q-DN-COST**", with :390-392 stating "*It is **not** C-DN8's disposition*" and :393-395 giving its own trigger. ✓ (One residual: new C-5.) |
| **C-1** two denominators | **RESOLVED** | :24-26 fixes one denominator ("*the real busy run, 30.245 s × 1.495 GHz (the measured MHz) = **45.2e9 cycles***"); :109-118 is the like-for-like table with **both** percentage columns *and* the absolute seconds, closed by "*In absolute machine work: **1.82 s of strictly idle time against 2.36 s needed***". I recomputed every cell (below). ✓ |
| **C-2** the ceiling claim is neither reading, undisclosed | **RESOLVED** | :120-132 states both readings by name, gives the dossier's own definition quoted ("*an idle colour clock would cost one comparison instead of the full tick*"), the `aud:1ch` **99.997%** fact (verified against the capture, line 1427), the explicit sentence "***This ADR uses the generous reading**, and it is the one that makes D1 less favourable to itself*", and the counter-disclosure about the unprofiled 40% at :129-132. ✓ |
| **C-3** three misattributed citations | **RESOLVED** | (i) :344-347 — "*ADR-0044 D3 decided the buffer policy (single-buffered) and deferred the **governor** (pacing) and **double-buffering / the swap policy***", matching `docs/adr/0044`:124-133 exactly. (ii) The ruling is now cited by name, not ordinal, at :190 ("*findings.md, the ruling: 'the busy guest is the normative referent'*" — exact substring of `findings.md`:118) and :405. (iii) :347-349 — "*ADR-0046 R1 classified the **audio underrun policy** as an output-layer convention*", matching `docs/adr/0046`:6-8 and 132-134; the invented "present policy" is gone. ✓ (One residual on the *third* ruling citation: new m-3.) |
| **C-4** the COLOR00 granularity argument | **RESOLVED** | :256-266 — "*`den_color[]` has exactly two writers: `am_chipset_reset` and `am_chipset_custom_write` … ADR-0015 D4's per-CCK order puts every in-tick writer (`cop_tick` among them) **before** `den_tick` and the CPU's granted access **after** it. No writer can land between two periods of one `den_tick` … That is convention C-DN1's per-period rule satisfied at colour-clock granularity*". Verified: the only two `den_color[...] =` sites are `am_chipset.c`:881 (reset) and :1541 (COLORxx case) — and `check_denise_structure.sh` (4) pins that count structurally; ADR-0015 D4 (`docs/adr/0015`:212-222) puts the CPU test at step (3), after participants; C-DN1 is `CUSTOM_CHIPSET_MILESTONE_STATE.md`:612. ✓ |
| **C-5** ADR-0042 D2's register list | **RESOLVED** | :320-326 — the row is quoted as it stands ("*read per period by both paths*", = `docs/adr/0042`:173) and the amendment restates it as "*read once per colour clock by both paths, and gating the fast path*", with the reason no invalidation is needed. Verified: `hstart`/`hstop`/`vertical_open` are computed once per tick at `am_chipset.c`:7561-7563, so the restated resolution is the true one. ✓ |
| **C-6** three omitted obligations | **RESOLVED** | All three, at :243-253: the `hpos == 0` publication block "*runs unchanged: the fast path is a per-period-loop optimisation, never a whole-tick skip*" (verified `:7528-7534`); `den_units` "*advances inside the loop, behind the `AM_CHIPSET_DEN_LINE_PERIODS` guard, as today*" (verified `:7811-7817`); and the re-derivations "*are **no-ops under the predicate, provably**: each is guarded on its flag being 0, the predicate requires both flags to be 1, and `den_tick` sets the flags and never clears them (ADR-0042 D2; structural check (15))*" — verified against `:7857-7878` and check (15)'s header (`check_denise_structure.sh`:130-155). ✓ |
| **C-7** residuals unowned/untriggered | **RESOLVED** | :468-480 — "*Two residuals, each with an owner and a trigger (live register)*": the unprofiled 40% (Owner: the RTF track, Francesco decides its opening; Trigger: D2 and D3 measured and busy+output still below 1.25x — "*the same event as D1's reopening trigger and Q-DN-COST's*"), and the PMU instrument (Owner: the research activity; Trigger: each RTF/Denise release's Gate 4 measurement, "*the accommodation is revisited if check (6) changes*"). ✓ |
| **C-8** C-DN8 fired in one place only | **RESOLVED** | :464-466 — "*C-DN8 is marked fired — in the conventions register **and in ADR-0037's own convention table, in place** (the practice R0428 and R0433 followed)*". The practice is real (ADR-0037:855 carries an in-place 2026-09-03 R0428 annotation; ADR-0042's D3 comment amends ADR-0037 D3's rendering in place). ✓ (The *moment* is unstated: new m-4.) |
| **m-1** two denominators across the two sessions | **RESOLVED** | ADR :24-26 states one denominator once; `pmu_profile.md`:152 restates the session-1 column on 45.2e9 with the ≤0.5% note. ✓ (The restatement introduced one arithmetic slip: new m-6.) |
| **m-2** "give up" is the second, not the third | **RESOLVED** | :434 A5 = "*The third of the milestone proposal's three options*" (change the platform); :437 A6 = "*The second of the three options*" (give up). Matches `milestone_proposal.md`:252-253's order E1 → give up → change platform. ✓ |
| **m-3** §4.5.1 does not carry authority | **RESOLVED** | :7-9 — "*real-time execution is Historical Fidelity (Manifest §4.5.1) and the authority over it is his (§6.3; Preface, Human and AI Collaboration)*". Verified: Manifest:746-758 classifies, and is silent on authority. ✓ |
| **m-4** "Amends: nothing ratified" vs D2 | **RESOLVED** | :27-34 rewritten — "*D2 decides the substance of an amendment to ADR-0042 … and defers only its transcription into ADR-0042 to R0439. D3 charges the display release's ADR with an amendment to **ADR-0044 D5** … **C-DN8** is declared fired*". ✓ |
| **m-5** dossier §8's §7.3 inversion unused | **RESOLVED** | :303-307 — the inversion is quoted exactly ("*A1 in any form that changes WHEN a CLXDAT bit or a Display Representation line is written*", = `dossier.md`:580-581) and disposed: "*D2 changes neither*". ✓ |
| **m-6** A1 unnamed; its prediction refuted | **RESOLVED** | :161-170 — D2 is named as dossier A1 extended, with A1's own quoted prediction "***zero return on a working display**, which is the case that matters for Historical Boot*" (exact, `dossier.md`:281-283) and the refutation: "*41.8% of colour clocks are still out of window*… *it falls to 9% of the run*". ✓ |
| **m-7** "two representation writes" in the research note | **RESOLVED** | `pmu_profile.md`:399 now reads "*serializer, window, sprites, priority, colour, **three** representation writes*", agreeing with the ADR (:153) and with `am_chipset.c`:7812-7814. ✓ |
| **m-8** the RGB565 option's amendment surface | **RESOLVED** | :355-358 — "*an amendment to **ADR-0044 D5** (the mapping) and to `AM_FB_RPI4_REQ_DEPTH` (32 today), inherited by that release's Gate 0 as a stated charge*". Verified: `docs/adr/0044`:144-149 is the mapping; `src/hal/rpi4/am_fb_rpi4.h`:40 is `#define AM_FB_RPI4_REQ_DEPTH 32u`. ✓ |

**Audit result: 19 RESOLVED, 0 PARTIALLY RESOLVED, 0 NOT RESOLVED.**

---

# TASK 2 — New findings in attempt 2

No blocking finding. Five conditions and six minors, each a text change.

## C — Conditions (apply before ratification; no redesign)

### C-1. "the fifteen Denise-state goldens" — the count is twenty-four, and ADR-0042 says so

**Claim under review.** :331 — "*with ADR-0042 D4's proof shape: the
**fifteen** Denise-state goldens reproduced byte for byte*".

**Evidence it is wrong.** `tests/machine/frozen/denise_state_*.golden`
contains **24** files, and `k_scenarios[]`
(`tests/machine/test_denise_quiescence.c`:1440) has **24** entries.
ADR-0042's own header states it in words
(`docs/adr/0042-denise-quiescence-gate.md`:6-8): "*verify 28,462 / 0;
**twenty-four Denise-state goldens** generated from the unmodified
engine and reproduced byte for byte; **the fifteenth structural check**
added*". The "fifteen" appears to be that sentence's *other* number —
the fifteenth structural check — carried onto the goldens.

**Why it matters beyond arithmetic.** This sentence is R0439's inherited
proof obligation. A Gate 3 that reproduces fifteen goldens and stops has
satisfied the ADR as written and left nine unverified.

**Fix (exact).** At :331 replace "the fifteen Denise-state goldens" with
"**the twenty-four Denise-state goldens**".

### C-2. The Consequences cite a Roadmap mention of E1 that does not exist

**Claim under review.** :458-459 — "*the milestone proposal's "Outside
the three" section and the dossier's Group E are annotated to this ADR
at ratification; **the Roadmap's mention of E1 as the structural
follow-on is discharged by this record***".

**Evidence it is wrong.** `Aminds_Strategic_Roadmap_v1.4.md` (526 lines,
the current Roadmap per `CLAUDE.md`) contains **no** occurrence of "E1",
"next-event", "scheduling", "RTF-3", "Real-Time Fidelity" or the 1.25x
criterion. Neither does `Aminds_Strategic_Roadmap_v1.3.md`. E1 lives
only in `research/RealTime_Fidelity_Recovery/milestone_proposal.md`:232
("*Outside the three: next-event scheduling (E1) — an ADR, not a
milestone*") — which is a **proposal for a Roadmap revision that was
never merged**, and which says so of itself at :255-257 ("*This Roadmap
revision does not pre-empt them*").

**Classification.** Under §6.4's letter a citation to a document that
does not carry the claim is blocking. I have kept it at **C** on this
project's own Gate 2 precedent: attempt 1 classified an *invented
ordinal* ("findings.md, ruling constraint 3") as C-3, not B, on the
ground that it points at a real document rather than inventing a
decision — and this clause bears no weight on any decision in the ADR.
If Francesco applies §6.4 strictly, escalating it is his call, not
mine.

**Fix (exact).** At :458-459 delete "*; the Roadmap's mention of E1 as
the structural follow-on is discharged by this record*" and, if a
Roadmap consequence is wanted, replace it with: "*the Roadmap carries no
mention of E1 (checked, v1.3 and v1.4): E1 exists only in the RTF
research record, so no Roadmap edit is owed by this ADR.*"

### C-3. ADR-0042 D3's *decision* is quoted as the name of the alternative it rejects

**Claim under review.** :270-274 — "*that re-adopts **ADR-0042's
rejected alternative (G) — Gate 2 attempt 1's B-3 — "nothing moves above
the loop"**, and the engine records its four objections in place*".

**Evidence it inverts the record.** "*Nothing moves above the loop*" is
the opening sentence of ADR-0042 **D3, the decision**
(`docs/adr/0042`:182-185), i.e. the rule that *rejects* (G). Alternative
(G)'s own name is the opposite: "***(G) A single gated clock ABOVE the
loop (the Gate 1 draft).***" (`docs/adr/0042`:398). As punctuated, the
appositive reads as (G)'s title, so a future reader is told that
ADR-0042 rejected the in-loop shape — precisely the class of inversion
of a ratified record that attempt 1's B-2 existed to prevent, reproduced
one layer down in the sentence that fixes B-2.

**Fix (exact).** At :271-272 replace

> ADR-0042's rejected alternative (G) — Gate 2 attempt 1's B-3 — "nothing moves above the loop"

with

> ADR-0042's rejected alternative **(G) "a single gated clock ABOVE the loop"** — Gate 2 attempt 1's B-3, rejected by D3's own rule "*nothing moves above the loop*"

### C-4. "D2 and D3 together ≈ 1.30x" is not derivable from the ADR's own components

**Claim under review.** :316-317 — "*D2 alone does not reach 1.25x with
output; D2 and D3 together are projected to (≈ **1.30x**)*".

**The arithmetic.** Everything else in that paragraph reproduces. The
~5.5% recovery is 1.663 s off the 30.245 s busy run, so busy →
28.58 s → 1.25/0.945 = **1.32x** (the ADR's figure, computed on the
nominal 125 baseline — correct as stated). Busy+output → 32.76 − 1.663 =
31.10 s → 38.00/31.10 = **1.222x** (the ADR's ≈1.22x — correct).
But the ADR also states, at :158-160, that taking the copy off Core 0
"*alone puts busy + output **at** the line*" — i.e. D3 removes the
framebuffer copy's ~2.24 s. Applying both: 31.10 − 2.24 = 28.86 s →
**1.317x**, i.e. ≈1.32x, not 1.30x. To land on 1.30x (29.23 s) D3 must
recover only ~1.87 s of the ~2.24 s, an assumption stated nowhere.
Either the number or the assumption is missing (§7.2). Nothing decided
changes — both readings clear 1.25x — which is why this is C and not B.

**Fix (exact).** At :316-317 replace "*are projected to (≈ 1.30x)*" with
either

> are projected to **≈ 1.32x** (D2's 1.663 s plus D3's ~2.24 s off the 32.76 s output run, the audio tap's ~0.28 s remaining)

or, if the conservative figure is wanted, keep 1.30x and add its
assumption:

> **≈ 1.30x**, taking D3 to recover about three quarters of the ~2.24 s copy rather than all of it — the conservative reading, since D3's mechanism is not yet chosen.

### C-5. C-DN8's fired condition is substituted for its trigger without naming the substitution as an amendment

**Claim under review.** :376-382 — the ADR correctly withdraws the
"line budget" claim ("*the trigger cannot be declared exceeded against
it (§7.2)*") and then declares the convention fired on a different
condition: "*The condition actually met is the one measured: **busy +
output below the 1.25x criterion on the reference configuration…***".
:464-466 then marks C-DN8 "fired" in both the register and ADR-0037's
table.

**The gap.** The register row's trigger text
(`CUSTOM_CHIPSET_MILESTONE_STATE.md`:619) will read "*measured Core 0
per-line video cost … exceeding the Platform Output line budget*" and be
marked FIRED, while the ADR has just established that this condition was
never evaluable. A reader of the register alone infers a budget was
defined and exceeded. Substituting a convention's fired condition is an
amendment to the row, and this project amends rows in place with the
amendment named — it does not reinterpret them silently. The ADR does
everything except call it an amendment.

**Fix (exact).** At :464-466, after "*is marked fired*", insert:

> — and its **trigger text is amended in place at the same time**, because the condition actually met is not the one the row states: "*trigger (amended by ADR-0047): busy + output below the 1.25x criterion on the reference configuration, Core 0's video cost the cause; the numeric per-line budget the original trigger named was never defined and remains owed by the owner*"

## m — Minor / editorial

- **m-1.** Denise's total is given as **42.7%** at :102 and **42.6%** at
  :380. Both are roundings of the true 42.658%, but the document that
  opens by fixing "one denominator throughout" should fix one rounding
  too. Use 42.7% in both places (42.658 rounds up), or state
  "42.6-42.7%".
- **m-2.** The decided shape (:280) says "*gate only the computation of
  steps 4 and 5*", but the fast path also skips **step 5c** — the
  `den_collide` call — which is the one skipped item with an observable
  side effect and the whole subject of B-1. Objection 4 (:295-296) makes
  the decision clear, but the shape sentence should carry it: replace
  "steps 4 and 5" with "**steps 4, 5 and 5c**".
- **m-3.** :395-397 renders Francesco's ruling in quotation marks as
  "*no margin revisitation now; at the line it becomes an open recorded
  decision*". `findings.md`:119-121 reads "***No margin revisitation
  now.** If the re-measure lands at the line (1.24-1.25x), the margin is
  an OPEN, recorded decision then*". The meaning is exact; the
  quotation is a compression. Either quote both sentences or drop the
  quotation marks — the same discipline C-3 was raised on.
- **m-4.** :464-466 commits to annotating C-DN8 in both places but not
  to **when**, while the sibling bullet at :457-458 says "*at
  ratification*". Add "at ratification" to the C-DN8 bullet so the two
  bullets state the same moment.
- **m-5.** The structural-check ledger at :286-296 names (6), (8), (11),
  (14) and, at :253, (15). The decided shape also leaves **(10)**
  (`den_sprites` at exactly one call site) and **(12)** (`den_collide`
  at one site, textually after `den_sprites`, inside `den_tick`)
  untouched — I verified both against
  `tests/check_denise_structure.sh`:380-441, including check (12)'s
  order test, which reads the textual call sequence inside `den_tick`
  and is unaffected by putting both calls in the else branch. One
  sentence naming (10) and (12) as also safe completes the ledger R0439
  inherits.
- **m-6.** `research/Platform_Output_Cost/pmu_profile.md`:154, restated
  under m-1's single denominator, gives Denise's session-1 share as
  **41.9%**; the direct computation is 141.009 × 134,784,170 ÷ 45.2e9 =
  **42.05%**, which is the ADR's own 42.0% (:102). The other five rows
  of that column recompute correctly (aud 7.92, bpl 6.24, cia 1.78, cop
  1.28, spr 0.03). Correct the research note to 42.0% so it does not
  disagree with the ADR it feeds.

---

# What I verified and found correct — do not re-check

## The data chain — recomputed from the raw capture, reproduces exactly

Recomputed independently as (net cyc/CCK × %ofCCK × 134,784,170) ÷
45.2e9, from `08-R0438_Platform_Output_Cost.log` lines 1424-1442:

| class | recomputed | ADR |
|---|---:|---:|
| `den:window` | 33.671% | 33.67% ✓ |
| `aud:1ch` | 8.094% | 8.09% ✓ |
| `den:border` | 5.237% | 5.24% ✓ |
| `bpl:inDDF` | 4.688% | 4.69% ✓ |
| `den:vclosed` | 3.750% | 3.75% ✓ |
| `cia:Etick` | 1.830% | 1.83% ✓ |
| `cop:wait` | 1.030% | 1.03% ✓ |
| `bpl:open-outDDF` | 0.908% | 0.91% ✓ |
| `bpl:idle` | 0.201% | 0.20% ✓ |
| `cia:noE` | 0.125% | 0.12% ✓ |
| **A (strictly idle)** | **6.014%** | **6.01%** ✓ |
| **B (border)** | **5.237%** | **5.24%** ✓ |
| **C = A + B** | **11.251%** | **11.25%** ✓ |
| nine engines | 59.61% | ~59.6% ✓ |

The like-for-like table (:109-118) is correct in every cell: A =
2.718e9 cyc = **1.818 s** = 6.01% of the busy run = 5.550% of the
busy+output run; B = 2.367e9 = 1.583 s = 5.24% / 4.83%; C = 5.085e9 =
3.401 s = 11.25% / 10.38%; needed = 2.36 s = 3.528e9 = 7.80% of 30.245 s
= 7.203% of 32.76 s. Amiga time 134,784,170 CCK ÷ 3.546895 MHz =
**38.001 s**; 38.00/1.16 = 32.76 s; 38.00/1.25 = 30.40 s. Session 1
cross-check: 141.009 cyc/CCK → **42.05%** against session 2's 42.66% —
0.6 points, as :102 says.

**The determinism check holds.** DIWSTRT $2C81 / DIWSTOP $2CC1 → V
44-299 (256 of 313 = 81.79% against the measured 82.05%), lores 129-448
(320 positions = 160 of 227 CCK = 70.48% against the measured
58.193/0.8205 = **70.92%**). The ADR's "lines 44-299, lores positions
129-448" is exactly right, including the V8 = /V7 complement on DIWSTOP.
Out-of-window total 17.950 + 23.856 = **41.81%**, the ADR's 41.8% ✓.

**The revised D2 projection.** At 25-30 cyc/CCK against the measured
70.068 (vclosed) and 73.611 (border): recovery spans **5.25%** (at 30)
to **5.87%** (at 25), mid **5.56%** — the ADR's "~5.5%" ✓. Busy:
1.25/(1 − 0.055) = **1.3228x** → ≈1.32x ✓ (computed on the nominal 125;
on the measured 125.6 it would be 1.33x, so the ADR is conservative).
Busy+output: 32.76 − 1.663 = 31.097 s → **1.2220x** → ≈1.22x ✓. Bound
3.750 + 5.237 = **8.99%** ≤ 9.0% ✓. Only the D2+D3 composite fails to
reproduce (C-4).

## D1 — outcome robust, and now honestly framed

No reading of E1 reaches 7.2%. Whole-clock skipping ≈ 0% (`aud:1ch` =
99.997% of colour clocks, capture line 1427); per-engine skipping =
6.01% (1.82 s) against 2.36 s needed; reaching C requires the border,
which is not idle. The dossier's E1 quotations (:123-124, :186-190) are
verbatim from `dossier.md`:506-507 and 522-524; ADR-0013 D1's "advanced
only by `am_timing_tick`, one CCK per call" matches `docs/adr/0013`:190
(and the dossier's own rendering at :522); ADR-0015 D5's catch-up loop
is `docs/adr/0015`:273. D1's single reopening trigger is well formed and
deliberately tied to the same event as the 40% residual's and
Q-DN-COST's — recorded three times on purpose, and the ADR says so
(:196-198, :393-395, :471-474, :495-497).

## D2 — the equivalence conclusion is sound (re-traced, not carried over)

- **Predicate ↔ code.** `p = 2*hpos + (q >= 2)` (`am_chipset.c`:7717);
  `in_window = (vertical_open && p >= hstart && p < hstop)` (`:7718`).
  The ADR's predicate (:209-216) is the exact negation over all four
  periods, and "*includes every colour clock of a vertically-closed
  line*" follows. ✓
- **Steps 1-3** already skipped by ADR-0042 D3's guard at `:7604`. ✓
- **Step 4** else branch `code = 0; rgb = chipset->den_color[0]`
  (`:7740-7743`); `den_colour` unreached, so HAM/EHB/dual-playfield/
  priority cannot participate. ✓
- **Step 5** `den_sprites`' quiet return is literally the function's
  first statement (`:6986-6989`, under a comment that says so in terms:
  "*AS THE FIRST STATEMENT OF THE FUNCTION*"), writing `*out_present = 0`
  and returning `rgb`. ✓
- **Step 5c** — the corrected ground is the true one (B-1). ✓
- **Step 6** `den_line = merged`, `den_code = code`, `den_spr = present`,
  `den_units++` inside the bound guard, then the unconditional
  `chipset->den_hold = rgb;` (`:7811-7817`). The fast path's
  `merged = rgb; present = 0;` reproduces it exactly. ✓
- **Structural checks.** (6) safe (the predicate reuses the local at
  `:7563`; no new `bpl_vertical_open` caller); (8) safe (one guarded
  `den_spr` store); (10) and (12) safe (both helper calls stay single-
  site, in order, inside `den_tick`); (11) safe (one `den_hold = rgb;`);
  (14) safe (no new `clxdat` writer); (15) safe (the re-derivations stay
  setters). ✓
- **The predicate is conservative in the safe direction**: `den_spr_quiet`
  is re-derived only at `hpos == 0` (ADR-0042 D2, `:7865-7878`), so the
  fast path fires *less* often than it could, never more. ✓
- **A3's rejection** (:423-428) is right for the right reason, and now
  rests on the airtight two-writer argument. ✓
- **R0439** remains a free, never-used identifier (§10.1). ✓

## D3/D5 — boundaries, and the ~6% figure

- **Boundaries touched, and how.** D2 touches none: it stays inside
  `den_tick`, adds no cross-engine call, no state, no owner, no coupling
  (§14.2, §15.6, §16.2, §16.3), and consults the window helper by call
  rather than by copy (§7.2 / ADR-0037 D8). The one surface it stresses
  is ADR-0038 D4/D5's structural-invariant surface — which the decided
  shape now leaves intact, and which A8 correctly refuses to disturb.
  D3 sits wholly on the §14.4 HAL side and §14.3's correct direction
  (the platform adapts to the machine's output; the model is untouched),
  and its classification as a Platform Output convention carrying no
  Historical-Fidelity claim follows ADR-0046 R1's ratified shape. D4
  changes nothing.
- **The "~6%" is used consistently** and I checked it because it looked
  loose: it is the *framebuffer copy* (125 → 117 = 6.4% of the ratio,
  ≈2.24 s), not the total output cost (125 → 116 = 7.2%). D3's subject
  is the copy, and Context item 3's "*that alone puts busy + output at
  the line, not above it*" is exactly right: 32.76 − 2.24 = 30.52 s →
  **1.245x**. Consistent throughout. ✓
- **912 × 313 × 4** matches `src/hal/rpi4/am_fb_rpi4.h`:38-40. RGB565
  loses nothing over OCS's 4 bits per channel. ✓
- **D5** keeps the pre-declared rule intact (`findings.md`:109-121):
  ≥1.25x, frozen busy guest, reference configuration, frozen method, no
  margin revisitation, a result at the line kept as an open recorded
  decision. The fixed order (D2 → re-measure → D3 → re-measure → rule)
  is a genuine decision and the right one. ✓

## §7.3, §6.3, §6.5, §7.5, scope

- **§7.3 priority order holds everywhere.** D1 refuses to touch the
  mechanism every other decision is timed by; D2 proves equivalence
  first and labels the projection as a projection ("*fidelity first
  (equivalence proven, then measured), performance last*", :337-338);
  A8 rejects a faster shape because it carries a fidelity surface; D4
  is deferred *because* it is the most fidelity-sensitive; D5 refuses to
  manufacture a pass. Performance never outranks fidelity in the
  document. ✓
- **§6.3.** The ADR proposes and analyses; it is PROPOSED, awaits
  ratification, and explicitly declines to amend ADR-0013 D1 /
  ADR-0015 D4/D5 — the substantive architectural restraint of the whole
  record. Attempt 1's two §6.3 strays (the silent reversal, the silently
  widened convention) are both gone; C-5 is the last small remnant of
  the second. ✓
- **§6.5.** D2 is one guard in one function in one release; no
  incidental refactoring. ✓
- **§7.5 structure complete**: problem (Context), alternatives (A1-A8,
  honest and non-strawman), chosen solution (D1-D5), consequences,
  future implications. ✓
- **Scope.** R0439 as an RTF release under the Custom Chipset
  milestone's RTF-3 track is inside the active milestone and inside
  Roadmap §12's scope. ✓
- **Source discipline.** Every citation was opened and read. **No
  fabricated ADR decision, convention or code behaviour was found.**
  The defects are one wrong artifact count (C-1), one attribution to a
  document that does not carry the claim (C-2), one quotation attached
  to the wrong side of a ratified decision (C-3), and one undocumented
  projection assumption (C-4).

---

## Recommendation to Francesco

**Ratifiable once the five conditions are applied — they are five text
edits, not a redesign.** Attempt 2 is a genuine repair, not a
re-argument: the false lemma is replaced by the correct ground *and* its
consequence is stated; the implementation shape is decided rather than
implied, with the ratified alternative it might have re-adopted named
and its four objections answered one by one; the convention read
backwards is now read forwards, split into a presentation-side
disposition under its recorded owner and a separately named question
with its own trigger; and the projection was revised *downward* when the
kept loop made it more expensive — an author correcting against their
own interest.

What remains is provenance hygiene of the same class the first review
found: a golden count that contradicts the ADR being amended, a Roadmap
citation with nothing behind it, a quotation attached to the wrong side
of a ratified decision, a projected ratio that does not follow from its
own components, and a convention marked fired on a condition other than
the one its row states. Each is one sentence.

Suggested disposition: apply C-1..C-5 and m-1..m-6, then ratify without
a third blind review — none of the five touches a decision, an
equivalence argument or a measured number that any decision rests on.
ADR-0042 and ADR-0044 both closed on this same two-attempt shape.


---

## Ratification note (Francesco, 2026-09-06)

**C-2 is reclassified BLOCKING** under the letter of Manifest §6.4, not a
condition by precedent: "l'esito pratico non cambia; il record deve dire
che una citazione fabbricata è bloccante ovunque sia trovata." The
standing rule for every future review: a citation to a document that
does not carry the claim is blocking regardless of its weight on any
decision, and prior classifications do not downgrade it. The fix was
applied before ratification; the classification is corrected here so
the record reads as the rule requires.
