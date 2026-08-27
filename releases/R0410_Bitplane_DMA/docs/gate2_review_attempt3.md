<!-- R0410 Gate 2, third attempt - verdict FAIL (three blockers, all artifact-consistency: the record un-revised on SRC-1; the single-spelling repair absent from the ADR; the hires modulo-gate hole). The physics is CLOSED: 'the DDF rule is now correct... algebraically identical to F-BP2's own printed relations'; 'the architecture has not moved across three attempts and I found nothing wrong with it.' Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-29. Archived verbatim; the thirteen conditions applied as the rev 3 condition pass. -->

I have everything I need. Here is the review.

---

# ADR-0026 rev 3 — Gate 2 Third Attempt

*Gate ran on Opus (claude-opus-5) at Max effort — the frontmatter default. The Machine Timing design-phase Fable override is closed (`CLAUDE.md`, "CLOSED 2026-08-24"); the active milestone is Custom Chipset, so the Gate Model Policy's ordinary rules apply and there is no substitution to record.*

## Verdict

**FAIL**

Ten of the thirteen conditions are genuinely discharged with their execution shown. I re-derived every number rather than accepting it: all seven DDF cases, the 8.5/4.5 lead asymmetry against node0072's printed equations, the eight call sites against `am_machine.c`, the 24-byte record against `am_bus.h`, the tick/eligibility ordering against `am_bus.c`, the three header sentences against their real wording, and Figure 6-11's mark columns against the raw cached HTML. **The DDF rule — the thing that failed twice — is now correct.** It is not merely anchor-compatible: it is algebraically identical to F-BP2's own printed relations, which is a stronger property than the last two revisions ever had.

Three conditions are partial, and the partiality is a single repeated shape: **the repair was applied to some artifacts and not others.** That is the drift discipline this project maintains an in-code counter for (`am_chipset.c:192`), and it is what fails this attempt:

- Condition 3's inversion never reached the **research record**, which still resolves the discrepancy the opposite way, calls node0089 "the outlier", and numbers the residual `DS-5`.
- Condition 5's single-spelling repair never reached the **ADR**, which still describes a recomputing predicate and states a cost the design explicitly contradicts.
- Condition 4's new modulo gate has the wrong spelling for hires, reintroducing in one mode exactly the pointer drift it was written to prevent.

**Boundaries touched, and how.** §15.6 (State Ownership) — the chipset owns the fetch registers, pointers, latches and bookkeeping; memory keeps owning contents: satisfied. §14.2 (Layer Responsibility) — the fetch calls `am_memory_storage_read16`, memory's public interface, never `memory->chip[]`: satisfied. §16.3 (No Hidden Coupling) — every Chipset→Memory edge is visible at its call site because the view is a call argument; satisfied *in mechanism*, but NF-6 (the termination property loses its only guard) and NF-8 (DS-2's transferred trigger) are couplings by omission. §24.2 — five controlled redefinitions declared, correctly; NF-7 shows one of them is over-broad. §16.2 (Component Isolation) — the NULL-storage bench posture holds. §14.3/§14.4 — untouched; nothing platform-side enters the model. §17.6 — the "DDF mapping: cycle-accurate" row is now *earned*, which it was not at rev 2. §7.3 — Historical Fidelity is respected everywhere I could test it; NF-3 is the one place an unsourced behaviour ships without a numbered convention.

## Condition-by-condition

**1. Replace the window rule with the 4-CCK hires unit; seven-case table; cite the lead asymmetry; reconcile the ADR and release-document lines; re-check §8 — DISCHARGED.**

I re-ran all seven cases independently against design §4's rule (units of 8 lores / 4 hires anchored at the masked-and-clamped start; last unit at `stop`; plus one further hires unit, suppressed past the $D8 clamp):

| case | rule | printed/derived | ✓ |
|---|---|---|---|
| lores $38/$D0 | (208−56)/8+1 = 20 | 20 | ✓ |
| lores $18/$D8 | (216−24)/8+1 = 25 | 25 (node0085) | ✓ |
| lores $30/$D0 | (208−48)/8+1 = 21 | 21 (node0089, one extra word) | ✓ |
| hires $3C/$D4 | 39 units + 1 at $D8 = 40 | 40 | ✓ |
| hires $18/$D8 | 49 units, +1 at $DC suppressed = 49 | 49 (node0085) | ✓ |
| hires $3C/$D0 | 38 units + 1 at $D4 = **39** | F-BP2: (208−60)/4+2 = 39 | ✓ |
| hires scroll $38/$D4 | 40 units + 1 at $D8 = **41** | F-BP2+F-BP13: (212−56)/4+2 = 41 | ✓ |

And the algebraic check the task asked for: units($3C..$D4) = ($D4−$3C)/4+1 = 152/4+1 = **39**, +1 = 40. Generally, hires units-plus-one = (stop−start)/4 + 2, which **is** F-BP2's high-resolution relation exactly; lores units = (stop−start)/8 + 1, which **is** F-BP2's low-resolution relation exactly. Verified verbatim at node0072: *"DDFSTRT = DDFSTOP - (8 * (word count - 1)) for low resolution; DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution."* The rule is no longer anchor-fitted; it is the printed relation, with one clamp exception. The lead asymmetry is verbatim too — node0072 prints `$81/2 − 8.5 = $38` and `$81/2 − 4.5 = $3C`, and 64.5−8.5 = 56 = $38, 64.5−4.5 = 60 = $3C both check. Hires-scroll is in the acceptance suite (§7 group 5); the ADR's Ground-truth line now reads "hires 4-slot unit `[4,2,3,1]` — the unit the window rule now honours"; the release document's "-2 means one block past DDFSTOP" survives only inside the attempt-1 history bullet, which the attempt-2 bullet then overturns — legitimate as history. §8's row re-checked.

Two independent corroborations I ran that the artifacts do not use, both in the design's favour: node012B's own hires arithmetic (*"40 * 4 = 160 time slots"*) is exactly 40 units × 4 cells, and its *"steals 50 percent of the open slots"* is exactly cells 2 and 6 of four even cells. The model reproduces the source's slot counts as well as its word counts.

**2. Enumerate eight `am_machine.c` call sites, naming line 340 and its cost — DISCHARGED.**
Recounted at source: settle at 303, 362, 442, 464 (four); boundary at 168, 322, 477 (three); `am_bus_elapse(&machine->bus, 1u)` at **340** (one). Exactly eight, exactly those lines. ADR D4 and design §6 both name all eight and both name 340 as the stopped-CPU clause with its cost ("bitplane DMA would go dark for the whole of every STOP"). No ninth exists — `am_bus_cpu_cycle` is not called from `am_machine.c` at all.

**3. Re-write DS-5's resolution; invert; renumber out of `DS-n` — PARTIALLY. Blocking (NF-1).**
The ADR and design carry the inversion correctly, and I verified its substance rather than its wording. R0395's grid (`am_chipset.c`, `am_chipset_slot_class`) gives `AM_SLOT_CLASS_SPRITE` for odd cck in $18..$37 — sixteen slots, two per sprite. The extra lores unit at DDFSTRT $30 claims odd cells $31/$33/$35/$37. Four claimed slots against two-slot sprites means **at least two sprites lose DMA under every possible assignment**, so "sprite 7 alone" is unreachable — the load-bearing claim is provably true. (The parenthetical "two whole pairs" is exact only under adjacent pairing from $19, which is the grid's own reading; the weaker claim is the one that does the work, and it is airtight.) node0089 and node0085 both check verbatim, and node012B's *"one or more of the highest-numbered sprites"* genuinely discriminates nothing.

But `research_bitplane_dma_ground_truth.md:155-166` is **unrevised**. It still reads: *"Resolution (2-to-1 shape, R0395's F-13 precedent): the model follows the figures' cells and the grid; node0089's single-sprite sentence is recorded as the outlier. Numbered residual **DS-5** … trigger hardware evidence or the sprite release's own implementation."* Every clause there is one the re-attempt retracted. Confirmed mechanically: rev 3's commit `db48688` touched four files and not this one.

**4. Define the modulo boundary under mid-line writes; gate the modulo add — PARTIALLY. Blocking (NF-3).**
Design §3 defines both. The ADR carries neither: `grep` for "backstop", "per-CCK modulo", "1..bpu" returns nothing, and D2 still says flatly *"it adds the plane's modulo"*, unqualified. And the gate's spelling is wrong in hires — NF-3 below.

**5. Make the claim rule single-spelled — PARTIALLY. Blocking (NF-2).**
The design's mechanism is correct and I verified its premise at source: `enter_one_cck` (`am_bus.c:29`) calls `am_timing_tick` then `am_chipset_tick`, so the tick for CCK N runs when N is entered, before any eligibility test at N; `cpu_slot_is_eligible` reads `bus->timing->hpos` after that. `am_bus.h:48-50` already states the same invariant as a contract (*"tested FIRST against the CCK the machine is already at … established either by the tick that arrived there or, at the origin, by reset itself"*) — a citation the design could use and doesn't. `am_timing_tick` has exactly one caller (`am_bus.c:33`), so no path advances time without ticking the chipset. `am_bus_init` rejects a NULL chipset, so the inline can dereference safely. The design's ordering claim is sound. The ADR does not contain it — see NF-2.

**6. Correct the trace-record text; declare the contract change — DISCHARGED.**
`am_bus.h:240-253` verified: after R0408 exactly **one** `uint16_t reserved` remains; 8+4+2+2+1+1+1+1+2+2 = 24 exactly. `steal_wait` consumes it entirely, with no remainder — both artifacts now say so. `tests/machine/test_bus_trace.c:46-47` is `r.reserved = 0u;` / `CHECK(r.reserved == 0u, …)`, named as the one moving test semantic. Declared in the Amends block.

**7. "five" → eight; fix D6's "re-anchors" — DISCHARGED.**
Alternatives (A) now reads EIGHT; I listed the eight definers of `machine_state_equal` and they match `am_chipset.c:192`'s own counted history. D6 reads "an I-6 register row is ADDED (none exists — rev 2's 're-anchors' was in error)", and I confirmed against `CUSTOM_CHIPSET_MILESTONE_STATE.md` that no I-6 row exists.

**8. Overlap row verbatim; schedule the I-6 code-comment correction — DISCHARGED.**
The overlap row is given verbatim in Consequences. The stale sentence is real and correctly located: `src/machine/am_chipset.c:458-459`, *"Discharge: BPLCON0/LACE at the bitplane-DMA release, or contrary hardware evidence"* — contracted to Gate 3.

**9. Reproduce §7 in full, keeping pointer/modulo distinct — DISCHARGED.**
Ten groups, written out, no delta. Group 4 is pointer/modulo arithmetic; group 5 is the seven-case table. The two are distinct, which is what the condition protected.

**10. Amend the third header sentence; quote `am_bus.h` accurately — DISCHARGED** (refined by NF-7).
All three quoted against their real wording and all three check: `am_bus.h:53-54` *"they are what breaks the Memory -> Bus -> Chipset -> Memory call cycle"*; `am_memory.h:127` *"…impossible at type level as well as at call level"*; `am_memory.h:530` *"a path that cannot re-enter the bus is what makes Memory -> Bus -> Chipset -> Memory impossible."*

**11. Fix the signature; the ADR's ground-truth line; the release document's Gate 0 bullet — DISCHARGED.**
The real signature is `am_bus_cpu_cycle(bus, address, is_write, width, cls)` (`am_bus.h:473-475`); design §6 now matches with `storage` appended. The ADR reads F-BP1…F-BP13. The Gate 0 bullet now states what the sweep actually was, naming the false claim.

**12. Name the class accurately; state the long-word decomposition — PARTIALLY.**
Design §2 does both, and the 25-select count checks (1 + 12 + 2 + 2 + 2 + 6 = 25, with twelve composing halves). The Amends block says DIRECT-REGISTER. But ADR Alternatives (F), lines 261 and 263, still says *"the shared switch gains a **plain-write** class band"* and *"**plain-write** cases return before the tail"* — the ADR names one class two ways.

**13. State the even-anchor property — DISCHARGED.**
Design §4 states it. I verified it is load-bearing and true: mask $F8/$FC and clamps $18/$D8 all yield even values, so cell parity equals hpos parity, which is what makes the theft model work. A property the design does not state but which follows from the same masks: (stop − start) is *always* an exact multiple of the unit in both modes, so "last unit at stop" never has a truncation case.

## New findings

**NF-1 — BLOCKING — The research record was never revised. It still carries the adjudication the re-attempt retracted, and contradicts the ADR that cites it as ground truth.**
`releases/R0410_Bitplane_DMA/docs/research_bitplane_dma_ground_truth.md:155-166` resolves the F-BP6 discrepancy "2-to-1", records node0089 as "the outlier", numbers the residual `DS-5` inside the namespace R0400 reserved for global disclosed simplifications, and gives it the trigger the re-attempt showed cannot fire. The ADR and design say the opposite on all four points, and the design's own Status line cites "SRC-1" as though it lived in the record. Confirmed mechanically: `git show --stat db48688` lists four files, and the record is not among them. This is worse than the reverse would be: under §11.1 the ADR wins the contradiction, which leaves the retracted claim standing in the *evidence* tier, where a future release will read it as the finding of record. Repair: one paragraph, plus the renumbering.

**NF-2 — BLOCKING — Condition 5's single-spelling repair is absent from the ADR, and the ADR states a cost the design contradicts.**
`bpl_claimed` appears nowhere in `docs/adr/0026-bitplane-dma.md`. D3 still describes a predicate that *recomputes* — *"consults a chipset predicate for even slots inside an active fetch window"* — and states: *"the dmacon mask test is paid per denial-loop iteration and per ARBITRATED cycle."* Design §5 states the opposite: *"Cost: one scalar read in the denial loop; the mask test lives in the tick where it always was."* Both cannot be true. Under §11.1's authority order the ADR outranks the design specification, so a Gate 3 reader following the authority order implements the two-spelling form the re-attempt blocked on — and inherits the R0396 defect `am_chipset.h:317-329` exists to memorialise. Repair: carry the design's two sentences into D3 and delete the superseded cost claim.

**NF-3 — BLOCKING — The new modulo gate is spelled `plane <= bpu`, which is wrong for hires and reintroduces the drift the gate was written to prevent.**
Design §3: *"add the modulo **to planes 1..bpu only** (review condition 4's gate: planes that fetch, advance)."* In hires the cell pattern is `[4,2,3,1]` — there is **no cell for plane 5 or plane 6 in any unit**. So at HIRES with BPU=5 or 6 (an out-of-spec but trivially writable BPLCON0), planes 5 and 6 satisfy `plane <= bpu`, never fetch, and receive a modulo add on every line. Their pointers drift by `bpl1mod`/`bpl2mod` per line without a single fetch — precisely the defect the gate exists to stop, surviving in the one mode nobody re-checked. The stated intent ("planes that fetch, advance") is right; the predicate does not implement it. Two things are needed: the predicate must be mode-aware (a plane advances only if the active pattern gives it a cell **and** `plane <= bpu`), and hires BPU=5/6 needs a numbered convention in the shape CC-14 already uses for BPU=111, since what hardware does there is unsourced.

**NF-4 — CONDITION — The per-CCK modulo boundary can fire more than once per line, and the wrap backstop is provably unreachable.**
The boundary fires at any CCK where `bpl_fetched` is set and the window is inactive, then clears the flag. A mid-line DDFSTRT/DDFSTOP write that re-opens a window behind the current hpos sets the flag again, and the boundary fires a **second** time on the same line, adding the modulo twice to a declared observable (BPLxPT). The design's "no line can leak its modulo into the next" reads as once-per-line and does not say this. Separately: because DDFSTOP clamps to $D8 and the last hires unit ends by $DB, no window can still be active at the line wrap, so the backstop is unreachable by construction. Defensive code is fine; presenting an unreachable path as a mechanism is not (§7.2). State it as defensive with the clamp as its proof, or drop it.

**NF-5 — CONDITION — The modulo boundary's position relative to the enable gate is undefined.**
Design §3 lists five steps "cheapest first" with `DMAEN && BPLEN` as step 1, then states the modulo boundary in prose afterwards. If the tick early-returns at step 1, clearing BPLEN mid-line suppresses that line's modulo add entirely and carries `bpl_fetched` into the next line; if it does not early-return, the modulo fires normally with the enables off. D2's *"a mid-line disable … leaves pointers where they stand"* is about the increment, not the modulo, and does not settle it. Gate 3 would have to invent the answer, which §4.1 forbids. One clause fixes it either way.

**NF-6 — CONDITION — The release downgrades "impossible" to "terminates" and leaves the termination without a guard.**
Three header sentences become behavioural claims. Termination rests entirely on one fact: `am_chipset.c` calls only `am_memory_storage_*`, never a timed accessor and never the bus. If that is ever broken, `Memory → Bus → Chipset → Memory` recurses without bound. `tests/check_bus_discipline.sh` guards two facts of exactly this kind and states its own reason for existing: *"a fact that is easy to keep true is also easy to break silently, and neither of these has any other guard."* That argument applies with more force to a fact that becomes breakable for the first time in this release — before R0410 the chipset touched no memory at all. Neither artifact proposes the third check.

**NF-7 — CONDITION — The `am_memory.h:127` amendment is over-broad, and the forward declaration that keeps it partly true is unstated.**
That sentence says the cycle is *"impossible at type level as well as at call level."* After R0410 the call-level half is false; the **type-level half remains true**, because no header includes the other. Replacing the whole sentence with "terminates" discards a guarantee that still holds. Related and unstated anywhere: `am_chipset.h` currently forward-declares only `struct am_timing` (line 129), so threading storage into `am_chipset_tick` requires adding `struct am_memory;` there and never including `am_memory.h` — the ADR-0015 E3 property that preserves the type-level acyclicity. Both artifacts are silent on it.

**NF-8 — CONDITION — DS-2's transferred trigger fires here, undisposed.**
ADR-0015 D12: *"S-2 stands: no locked-bus-cycle primitive for TAS. **With no DMA participant, a lock is unobservable** … S-2's remedy trigger transfers to the Custom Chipset arbiter work."* `CORRECTNESS_CAMPAIGN_STATE.md:410` and `CUSTOM_CHIPSET_MILESTONE_STATE.md:210` both carry DS-2 as open on exactly that trigger. R0410 creates the first DMA participant that takes cycles from the 68000 — and this release's own quoted source is the sentence in question: node012B, *"the indivisible read-modify-write cycle that is used only in this instruction will not fit into a DMA memory access slot."* Neither the ADR nor the design mentions DS-2 or TAS. It either fires or is explicitly deferred with a reason; silence is the one option the residual discipline does not allow.

**NF-9 — CONDITION — Condition 12's renaming is uneven inside the ADR.**
Amends and design §2 say DIRECT-REGISTER; Alternatives (F) says "plain-write" twice. One class, two names, one document.

**NF-10 — OBSERVATION — The release document still mis-attributes the storage sextet.**
Its Gate 1 bullet reads *"ADR-0015 D13's DMA sextet."* ADR-0015 D13 is *"Structural confirmations owed by ADR-0013 are scheduled as Gate obligations"* — `check_bus_discipline.sh`'s own header says so. The sextet is Decision 3 / Alternative A3. The ADR was corrected at rev 2; the release document was not.

**NF-11 — OBSERVATION — Design §3 defers to a revision that no longer exists.**
*"Overlay-blindness and the re-entrancy argument as rev 2"* — the same delta-against-an-overwritten-document defect condition 9 was raised for §7, in a different section. The substance survives in ADR D4, which is what keeps this an observation.

**NF-12 — OBSERVATION — "review condition N" is ambiguous across the two artifacts.**
The ADR's numbers are attempt 1's fifteen; the design's are attempt 2's thirteen; both use the identical phrase. "Review condition 12" means "settle the arbiter predicate's form" in the ADR and "name the plain-write class accurately" in the design.

**NF-13 — OBSERVATION — Parameter-name homonym in one header.**
`am_bus.h:552` already uses `storage` for the trace record array (`am_bus_trace_attach(bus, trace, am_bus_trace_record_t *storage, capacity)`). The four threaded entry points introduce a second `storage`, meaning `struct am_memory *`, in the same header.

**NF-14 — OBSERVATION — Consequences retains an absolute the Amends block contradicts.**
*"no test's SEMANTICS move, only signatures"*, unqualified, against Amends' named `test_bus_trace.c` exception.

**NF-15 — OBSERVATION — Hires BPU=3 steals, and nothing says so.**
Cell 2 carries plane 3 at an even hpos, so BPU=3 hires takes half the CPU's even slots. The artifacts state only BPU=1..2 (no theft) and BPU=4 (lockout); acceptance group 3 does not cover BPU=3.

**NF-16 — OBSERVATION, in the design's favour — the unit rule has no truncation case at all.**
$F8 makes lores start/stop multiples of 8; $FC makes hires multiples of 4; both clamp bounds ($18, $D8) are multiples of 8. So (stop − start) is always an exact multiple of the unit, and "the last unit is the one starting at stop" is always exactly realizable. One sentence would retire the first question a Gate 3 reader asks. Relatedly, F-BP2 already contains a *more direct* statement of the unit lengths than the lead asymmetry — *"a programming resolution of 16 pixels (8 clocks in low resolution mode, 4 clocks in high resolution mode)"* — worth citing beside it.

## Conditions for approval

Each is satisfied only when its execution is *shown* in the artifact named.

1. **Revise the research record** (`research_bitplane_dma_ground_truth.md`, the F-BP6 cross-check section) to carry the inversion: no majority exists because node012B and F-BP9 discriminate nothing; four claimed odd slots cannot be one sprite under any assignment, so the conflict is the region boundary and not the assignment; node0089 constrains the sprite release's own region derivation; renumber `DS-5` → `SRC-1`. The record and the ADR must not state opposite resolutions of the same discrepancy.
2. **Carry the single-spelling repair into ADR D3**: the tick records its decision in `bpl_claimed`; the header inline reads the fact; delete "the dmacon mask test is paid per denial-loop iteration" and replace it with the design's actual cost. Optionally cite `am_bus.h:48-50`, which already contracts the ordering the repair relies on.
3. **Correct the modulo gate for hires and number the hole**: a plane advances only if the active mode's pattern gives it a cell *and* `plane <= bpu`; add a CC-numbered convention for HIRES with BPU=5/6, whose hardware behaviour is unsourced.
4. **Settle the modulo boundary's two open edges**: state whether more than one add per line is permitted under mid-line DDF writes (and if so, that BPLxPT reflects it), and fix the boundary's position relative to the enable gate. State the wrap backstop as defensive-and-unreachable with the clamp as its proof, or drop it.
5. **Extend `check_bus_discipline.sh`** with the third check the "terminates" downgrade now depends on: `am_chipset.c` calls only `am_memory_storage_*`, never a timed accessor and never `am_bus_*`.
6. **Narrow the `am_memory.h:127` amendment** so the type-level half survives, and state that `am_chipset.h` gains `struct am_memory;` as a forward declaration and never includes `am_memory.h`.
7. **Dispose of DS-2 explicitly** — fired here, or deferred with a stated reason — citing this release's own node012B sentence and ADR-0015 D12's transfer.
8. **Finish condition 12 inside the ADR**: Alternatives (F)'s two "plain-write" occurrences.
9. **Correct the release document's "ADR-0015 D13"** to Decision 3 / Alternative A3.
10. **Reproduce the overlay-blindness and re-entrancy arguments in design §3** rather than deferring to the overwritten rev 2, and disambiguate "review condition N" (name the attempt).
11. **Rename the threaded parameter or note the homonym** against `am_bus_trace_attach`'s existing `storage`.
12. **Qualify Consequences' "no test's SEMANTICS move"** with the exception Amends already names.
13. **Add hires BPU=3 to acceptance group 3** (it steals half the even slots) and state the no-truncation property of NF-16 in §4.

Items 1-3 are the blockers; 4-13 are conditions on a pass.

## Closing question, answered explicitly

**"What is the most likely way revision 3 causes trouble later, and is that acceptable?"**

The most likely trouble is no longer the physics — it is **the artifacts disagreeing with each other**, and that is not acceptable in the specific form it now takes. Revision 3 fixed the DDF rule properly: it is not anchor-fitted any more, it *is* F-BP2's printed relation, and I could not break it in seven cases plus two independent slot-count cross-checks the design never used. That question is closed. What replaced it is a pattern visible in all three partials: a repair applied where the reviewer pointed and not where the same claim also lives. The research record now says node0089 is an outlier while the ADR says node0089 is a constraint; the ADR says the arbiter recomputes while the design says it reads a fact; the ADR names one register class two ways. None of these is a physics error, and every one of them will be read later by someone who has only one of the two documents in front of them. The sprite release will open the research record — that is what a research record is *for* — and find the adjudication this Gate spent two attempts overturning, presented as settled. Gate 3 will open the ADR, because §11.1 tells it to, and find the recomputing predicate. Each repair is one paragraph today and a cross-release archaeology problem in 2027.

The second-most-likely is **NF-3**, and it has the exact signature of the previous two failures: a rule written this revision, correct in the mode it was checked against, wrong in the mode nobody was asked to check. Hires BPU=5/6 is not something Kickstart 1.3 does, which is precisely why it will not be caught — the pointers drift silently, on a declared observable, in a configuration whose hardware behaviour the sources do not state. It costs one clause now.

The third is **DS-2**, and it is quiet in the way inherited residuals are quiet. ADR-0015 deferred the TAS lock explicitly *until a DMA participant existed*. One now does. If R0410 freezes without disposing of it, the trigger has fired and nobody was watching, and the next release that has occasion to notice is the blitter — two components and an unknown number of months later. That is acceptable to record today and expensive to rediscover, which is, again, the same sentence this Gate has now written for the third time.

What I want on the record in the release's favour: the architecture (D1-D7) has not moved across three attempts and I found nothing wrong with it. The threaded storage path is right, the no-stored-pointer discipline is right, the per-CCK enable reading is right, the clamp genuinely bounds the denial loop, the determinism contract survives `bpl_claimed` because every comparison point in all eight suites compares machines at matched machine times, and the slot model reproduces the AHRM's word counts, its slot counts and its "50 percent" simultaneously. A fourth attempt should be short.

---

*Presented as a recommendation for Francesco's approval, not as a completed gate-pass. Final authority over architecture and release approval rests with him (Manifest, Human and AI Collaboration; Roadmap §3).*

**Files read for this review (absolute paths):**

- `/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md`
- `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/R0410_Bitplane_DMA.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/bitplane_dma_design.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/research_bitplane_dma_ground_truth.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md`
- `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `am_chipset.h`, `am_memory.h`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `am_chipset.c`, `am_machine.c`, `am_memory.c`
- `/home/francesco/projects/Aminds/tests/machine/test_bus_trace.c`, `test_agnus_skeleton.c`, `test_machine_boundary_poll.c`, `test_machine_skeleton.c`, `test_machine_timed_bus.c`
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`, `CORRECTNESS_CAMPAIGN_STATE.md`
- `/home/francesco/projects/Aminds/Aminds_Development_Manifest_v1.3.md`, `Aminds_Strategic_Roadmap_v1.3.md`, `CLAUDE.md`
- AHRM cache: `.../scratchpad/ahrm_full/node0072.html`, `node0085.html`, `node0089.html`, `node008C.html`, `node012B.html`, `node0022.html`