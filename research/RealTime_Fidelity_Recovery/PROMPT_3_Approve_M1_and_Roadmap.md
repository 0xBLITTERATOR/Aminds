# Prompt 3 — Roadmap revision approved; M1 session authorised, with a reordered run sheet

**To:** the AI Engineering Partner following the Aminds implementation.
**From:** Francesco.
**Acts:** (a) approval of the Roadmap revision in `milestone_proposal.md`; (b) authorisation of
the M1 target session, with one change to the run sheet's order and three findings recorded
before the run.

---

## 1. Decision 2 — Roadmap revision: APPROVED

I approve the revision as proposed: **RTF-1 characterisation**, **RTF-2 build reserve**,
**RTF-3 entry gates and decode**, with next-event scheduling carved out as a separate ADR rather
than folded into a milestone.

The structural choices I am approving, so the record is explicit about what was decided and not
merely accepted:

- the RTF-2 / RTF-3 order is **an output of RTF-1**, decided by a rule written before the run;
- next-event scheduling does not enter a milestone, because it touches the ADR-0013/0014/0015
  engine and the R0396 bus trace is per-cycle — it needs its own ADR with its own alternatives;
- the exit criterion is a **declared convention** until Platform Output measures its own cost,
  not a derived figure wearing derived clothes.

## 2. Decision 1 — M1 session: AUTHORISED

Run it in one sitting. Twelve prepared images, thirteen captures, run sheet in
`attribution.md` §5. Nothing is spent by this session, which is what makes it the right first
move.

**One change to the run sheet, and it is the only instruction in this prompt that alters your
plan.**

### Reorder: capture 1 and the two PMU images run first, in that order

Forty minutes on the target is a long sitting, and a session can be interrupted for reasons that
have nothing to do with engineering. Three captures answer the two questions on which the entire
remainder of the plan is dimensioned:

1. **Capture 1** — settles H-P1 (the ~0.80× / ~0.68× conflict) and fixes the true baseline.
2. **PMU image A**, **PMU image B** — settle the cost class against the decision rule already
   written in advance.

The other ten captures are attribution refinement. They are **repeatable in a later session with
nothing lost**, because each is an independent variant measured against the same golden. The
first three are not: without them, the other ten have no baseline to be relative to and no cost
class to be interpreted against.

If the session is cut short after three captures, RTF-1 still has what it needs to decide the
RTF-2 / RTF-3 order. If it is cut short after ten captures in the current order, it may not.

Record the reorder in the run sheet with this reason, so a future reader sees a decision rather
than a shuffle.

---

## 3. Three findings to record before the run

These are observations about your host-proxy results. They change no plan except as stated in
§2; they change what RTF-1 should expect to find, and they are worth being in the record before
the data arrives rather than after.

### 3.1 Denise idle at 67% is the third instance of one pattern

A guest with no display window and DMACON essentially off should pay approximately nothing for
pixel generation. Denise idle costing 67% of the per-CCK budget is therefore not a Denise
finding — it is the third occurrence of a design shape already documented twice in the source:

- `aud_tick` — no entry gate, and the comment states the absence is deliberate: *"AUDxON is a
  PER-CHANNEL condition on the arcs themselves, not a freeze switch like SPREN."*
- `ser_tick` — runs unconditionally because the UART *"can run with every DMA channel off"*.
- Denise — to be confirmed on the target, but the host proxy points the same way.

Three instances is a pattern, not three oversights. **Name it as such in the dossier.** The
consequence is not only performance: if the shape is not named, Paula and the Platform Output
work will reproduce it, and the milestone that fixes it today will be re-earning the same margin
in six months.

Where an engine's missing gate is documented as deliberate, the remediation must **argue
observable equivalence** rather than assert it — the arcs taken while idle must be shown to be
no-ops, and any scalar that gates them must be invalidated at every register write that could
change the answer. That is a Gate 2 obligation for whichever release carries it, not a
implementation detail.

### 3.2 The finding puts pressure on the RTF-2 / RTF-3 rule — do not override it, but read it carefully

I am not touching the rule. It was written before the run and it should decide.

But the arithmetic is worth stating before the rule is applied, because it bears on how the rule
is read: **the R0374 §8 reserve is spendable exactly once, and an entry gate is not.** If 67%
of the per-CCK cost sits in one engine that does no work, a gate on that engine may recover more
than the entire reserve — and recover it repeatably, on every future engine that acquires the
same shape.

Spending the reserve first, while the larger recovery is available without it, would consume the
only safety net Platform Output has, to buy less. If your rule points at RTF-3 first, that is
the expected outcome. **If it points at RTF-2 first, state why before following it** — the
divergence would itself be information about the rule.

Carry the once-only spendability into the dossier as an **explicit cost of RTF-2**, quantified:
"how much margin remains after the reserve is spent" is the number that decides whether Platform
Output can be approached with a net or without one.

### 3.3 H-P1: the number was probably right and the label probably wrong

Your reading — that ~47.5 s fits an R0428-era build within 3%, rather than a build without
Denise — is more likely than my original reconstruction, and it explains the host/target
discrepancy I raised without requiring the ratio to have drifted.

I was right that the two figures could not both be true, and wrong about which one was
suspect: it was the configuration label, not the ratio.

Keep H-P1 open until capture 1 settles it, and record the resolution either way — including
the fact that a remembered session label was the weaker artifact. That is a preservation
finding as much as a measurement one (§35.8: the project must never depend on undocumented
conversational memory).

---

## 4. Exit criterion: 1.25× accepted, with a named re-derivation trigger

I accept **at least 1.25× sustained, thermally stabilised, with the reserve's state named in the
figure**, and the 0.25× margin as a declared convention.

One addition, and it is the difference between a placeholder and a fossil. Write the
re-derivation as a **named trigger**, not as a general intention:

> The 0.25× margin is a declared convention. Its discharge trigger is the first Platform Output
> release that measures the per-CCK cost of the output path — rasterisation of the Display
> Representation, audio, and pacing. At that point the margin is re-derived from measurement and
> this criterion is restated. Owner: the Platform Output work.

The reason is concrete: if the Denise gate recovers even half of the 67%, the machine lands well
above 1.25× and the criterion stops biting. A figure that no longer constrains anything, and has
no trigger to be revisited, becomes a historical number that later readers mistake for a
requirement. The same applies to the SMP suspension, which you have correctly demoted from
threshold to convention — give it the same trigger.

---

## 5. Confirmations recorded

- The **golden-identity admissibility rule** for build variants is the right formulation and
  stricter than what I proposed: a variant whose diff diverges is not a measurable variant but a
  defect. It turns the golden from a regression check into an admissibility filter, verifiable
  host-side at zero target sessions.
- **CLAUDE.md** now naming Roadmap v1.4 and the state file §3d pointing at the research: noted.
  Flag in the dossier that v1.4 remains **a proposal pending my approval** — pointing at it is
  correct, treating its content as adopted is not.
- Every image printing **total instructions and total CCK**, with comparison valid only at
  identical workload: this closes the comparability gap and should be stated in the run sheet as
  a precondition for each capture, not only in the method section.

---

## 6. What I want back

**After the session**, in `attribution.md`:

1. Capture 1's figure, and H-P1 discharged or refuted with the resolution recorded.
2. The cost-class verdict from the two PMU captures, against the pre-written rule — or an honest
   *undetermined* with the reason.
3. The RTF-2 / RTF-3 order the rule produces, with the rule's application shown, and — if it
   points at RTF-2 — the argument required by §3.2.
4. The per-engine attribution from the remaining captures, or a note of which were not run and
   when they will be.
5. Whether the target data confirms the host proxy's 6.5× factor at a third point.

**Before the session**, only if something in §2 or §3 is wrong — otherwise run it and report
after. I do not need a check-in for a session that spends nothing.
