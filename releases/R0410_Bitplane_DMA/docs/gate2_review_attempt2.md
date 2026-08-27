<!-- R0410 Gate 2, re-attempt - verdict FAIL (three blockers: the 8-CCK block rule failing spans = 4 mod 8 in hires; the ninth... eighth machine call site missed - the stopped-CPU elapse; DS-5's false majority over a structural constraint). Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Archived verbatim; the thirteen conditions are applied as ADR-0026 revision 3. -->

I have everything I need. Here is the review.

---

# ADR-0026 rev 2 — Gate 2 Re-attempt Review

## Verdict

**FAIL**

Nine of the fifteen conditions are genuinely discharged, with their execution shown — I re-verified every new quotation against the cache and every code claim against the tree. Six are partial, and three of those partials carry blocking defects: the substituted DDF rule is wrong for a documented hires configuration class (and the ADR's own ground-truth line contradicts it), the caller enumeration is *still* incomplete by one entry point, and DS-5's "2-to-1" resolution is not a 2-to-1 and rests on an assignment question that cannot be the real conflict.

The architecture is unchanged and remains right: D1, D2's mechanism, D4's threading, D6, D7 all survive, and the repairs below are local — a rule substitution, one call site, and a re-worded residual.

**Boundaries touched, and how.** §15.6 (chipset owns the custom registers, DMA state, and the fetch bookkeeping; memory keeps owning contents) — satisfied. §14.2 (the chipset calls `am_memory_storage_read16`, memory's public interface, never `memory->chip[]`) — satisfied. §16.3 (every Chipset→Memory edge is visible at its call site; the new Bus→Chipset predicate is an explicit header inline) — satisfied *in mechanism*, but NF-2 and NF-5 are hidden couplings by omission. §24.2 — three redefinitions correctly declared, two more (NF-6, NF-10) not. §16.2 — satisfied via the NULL-storage bench posture. §14.3/§14.4 — not touched; nothing platform-side enters the model. §17.6 — the "DDF mapping: cycle-accurate" row is not earned (NF-1). §7.3 — the order is respected where exercised; NF-1 is the one place Historical Fidelity loses, and it loses to a rule that is merely simpler.

*(Gate ran on Opus at Max effort — the ordinary frontmatter default. The Machine Timing design-phase override is closed per `CLAUDE.md`; no substitution to record.)*

## Condition-by-condition

**1. Re-derive the DDF window rule against all anchors, table printed — PARTIALLY.**
The table is printed and I re-ran all five anchors myself against design §4's rule: lores $38/$D0 → blocks $38…$D0 = 20 ✓; hires $3C/$D4 → ($D4−$3C)/8+1 = 20 blocks × 2 = 40 ✓; lores $18/$D8 → 25 ✓; hires $18/$D8 → 24×2+1 = 49 ✓ under the stated exception; lores $30/$D0 → 21 ✓. Five for five, execution shown. But the rule contradicts the general relation it was derived from — see **NF-1**, blocking.

**2. Execute the sweep, don't publish its counts — DISCHARGED.**
I re-ran all twelve greps over the 745-node cache: 27/11/11/13/14/15/14/8/9/11/9/4 — every count reproduces exactly. Every new quotation is verbatim-exact against the cached HTML: F-BP8 vs `node0092` ("Bits 7-2 - pixel position H8-H3 (bit H3 only respected in Hires Mode.)", identical rows for DDFSTRT and DDFSTOP, plus the BPLCON0 "cannot be independently set" warning); F-BP9 vs `node0085` (all three sentences, ellipsis honest); F-BP10 vs `node008A`; F-BP11 vs `node0072` (all three clauses, including "the pointers always contain an even number"); F-BP12 vs `node012B` (the parenthetical, the precedence sentence); F-BP13 vs `node008C`. The masking decode is right and I checked it independently: bits 7-2 = H8-H3 ⇒ register value = (H & ~7)/2 = the CCK index, H3 ignored in lores ⇒ mask $F8, respected in hires ⇒ $FC; `node002C`'s H8-H4 tables decode to exactly $28/$30/$38/$40 and $C8/$D0/$D8. The sixth erratum is on the record's own head at line 98. The one gap is cosmetic: `node0081`, named in the condition, is nowhere in the record — I read it, and it contains nothing but a cross-reference, so no substance is missing.

**3. Replace CC-15 with the sourced clamp; state that it bounds the denial loop — DISCHARGED.**
ADR D5 replaces the fabricated silence and says so; design §4 models `start = max(start,$18)`, `stop = min(stop,$D8)`; CC-15 is re-scoped to inverted-after-clamp. I re-ran the bound argument: `AM_SLOT_CPU_ELIGIBLE` is pure parity (`am_chipset.h:330`) and `am_chipset_slot_class` never denies an even slot, so with the window unable to begin before $18, hpos 0,2,…,$16 — twelve even slots — are unclaimed on every line, under both 227 and 228 line lengths and both profiles. Worst-case wait ≈ 203 CCK, inside `waits`' uint16. The clamp genuinely bounds `am_bus.c:234`. One labelling note: `node0085` states that limits *exist* and that they bound *words fetched*; reading that as a value clamp is a (well-supported) reading, and the artifacts call it "hardware" without the label.

**4. Thread all four entry points; enumerate the four plus the machine's call sites — PARTIALLY.**
The four entry points are right — I confirmed `enter_one_cck` is reachable only from `am_bus_cpu_cycle` (`am_bus.c:211/235/297`), `am_bus_settle` (335), `am_bus_elapse` (351) and `am_bus_instruction_boundary` (453→468/498). ADR-0015 D5(iii) is quoted verbatim and is verbatim ("idle CCKs tick Timing and participants; no arbiter test", ADR-0015:239-241), and Alternative E3's adopted provision likewise (ADR-0015:133-134). `check_bus_discipline.sh` is genuinely unaffected: check (1) greps `am_cpu.c` only, check (2) greps participant TUs for `am_cpu`. But the call-site count is wrong — see **NF-2**, blocking.

**5. Mask `bpl_pt` to bits 18:1 after every update — DISCHARGED.**
ADR D2 states it for both the increment and the modulo add; design §1 states it in the field table and §3 spells it (`(bpl_pt[p-1] + 2) & AM_CHIPSET_BPLPT_MASK`), with "each add re-masked"; the Consequence is restated with the mask as its precondition; §7 adds the negative-modulo wrap case. The 18-bit reading is confirmed at source: `node0024` gives "Bitplane x pointer (high 3 bits)" / "(low 15 bits)" / "the 18-bit pointer", i.e. bits 18:16 and 15:1 exactly as D1 says, and 2^18 words = 512 KB, matching the ratified chip-RAM configuration.

**6. Label the anchor as inference; run the F-BP6 cross-check; cite the marks — PARTIALLY.**
Labelled in D3, in design §4 and in §8's classification row ✓. The cross-check is run and a numbered residual exists ✓ — the condition's literal alternative. The `+`/`*` citation is correct and I re-verified the column arithmetic independently: box rules at columns 2,10,…,66 give cell centres 6,14,22,30,38,46,54,62; the marks sit at 6, 22, 38, 54 — cells 0, 2, 4, 6 and nowhere else — with `+` on the two blank cells and `*` on the cells carrying planes 6 and 5. Exactly as F-BP12 claims. The adjudication, however, is unsound — see **NF-3**, blocking.

**7. Correct the helper-file count to eight — PARTIALLY.**
Consequences says **EIGHT** with the `am_chipset.c:192` citation, and eight is right: I listed the definers — `test_machine_cia.c`, `test_machine_interrupts.c`, `test_timing_master_clock.c`, `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_machine_skeleton.c`, `test_esync_access.c`, `test_agnus_skeleton.c`. But Alternatives (A) still reads "one pointer breaks **five** memcmp determinism suites by construction" (ADR line 197). The count was corrected in one place and left wrong in the other — which is the drift `am_chipset.c:192` exists to stop.

**8. Reconcile the modulo point — DISCHARGED.**
ADR D2 now says "at the DDFSTOP-defined fetch end — NOT the line wrap" with F-BP11 quoted; design §3 matches word for word in substance; both state the Copper consequence. The source supports it: `node0072`'s sentence and Figure 3-10/3-15's caption ("fetch stops (DDFSTOP) … after the last word on the line has been fetched"). A new gap in the *timing* of that boundary is **NF-4**, not a failure of this condition.

**9. Fix CC-14's clause and design §7 test 3 — DISCHARGED.**
The BPU=111 gate is explicit and placed *ahead* of `plane <= bpu` (design §3 step 2, ADR D3); clamp-to-6 is weighed and rejected with a stated reason, matching H-M8's precedent; the hires lockout is re-scoped to BPU=4. I checked the parity claim: the mask makes the anchor even in both modes, so hires cells 0/2 are even hpos and cells 1/3 odd; BPU=1 claims cell 3, BPU=2 claims cells 1 and 3 — both odd, stealing nothing, exactly as stated (BPU=3 begins to steal, which is consistent though unstated).

**10. Declare the §24.2 redefinitions; weigh the 25-select routing — DISCHARGED.**
The Amends block carries ADR-0015 D4, ADR-0015 D1/D3's structural prose, ADR-0023 D2's contract and ADR-0016 D1; design §6 states the header amendment; Alternative (F) weighs a separate `am_chipset_agnus_write` and rejects it on a §14.2 argument. Two further redefinitions surfaced that this condition did not name — NF-6 and NF-10.

**11. Specify the state-file rows verbatim — PARTIALLY.**
I-6 is correctly re-cast as a row *addition* and given verbatim with its §24.3 impact clause ("interlaced software sees a permanently-short frame and no LOF toggle"); I-7, CC-14, CC-15, DS-5 and the H-2/H-3 appends are all verbatim. I confirmed against `CUSTOM_CHIPSET_MILESTONE_STATE.md` §2 that no I-6 or I-7 row exists, so "addition" is right. Two gaps: the fetch-vs-fixed-grid overlap row is *named* but its text is not given, which is the one row the condition singled out as needing to stop being prose; and D6's own decision text still says the row "re-anchors" while Consequences says no row exists to re-anchor — under §11.1 the decision text is the authority, and it is the wrong half.

**12. Settle the arbiter predicate's form; re-scope the idle-cost claim — DISCHARGED.**
`am_chipset_bitplane_claims` as a static inline in `am_chipset.h`, with `AM_SLOT_CPU_ELIGIBLE`'s own hot-path reasoning cited. Feasible as specified: `am_bus.c` already includes `am_chipset.h` (line 3) and `am_chipset_t` is fully defined there (lines 131-275). The cost claim now covers the denial loop and every ARBITRATED cycle in both artifacts. The naming is consistent across ADR and design (rev 1's `am_chipset_slot_claimed(chipset, timing)` is gone). A structural hazard in the chosen form is **NF-5**.

**13. Decide `waits` explicitly — PARTIALLY.**
The sibling treatment is adopted, R0408's precedent cited, H-3's discrimination preserved, and a new acceptance group asserts it. But the stated mechanism is factually wrong about the record — **NF-6**.

**14. `am_chipset_reset` obligation, overlay-blindness, re-entrancy — DISCHARGED.**
All three present, and the reset obligation is real: `am_chipset_reset` (`am_chipset.c:220`) cannot memset because `initialized` must survive, exactly as the ADR says. Design §1's table header makes the per-field reset an explicit column. Overlay-blindness and the re-entrancy argument are written in the R0406 structural style. The rev-1 pseudocode signature error is also fixed (the out-parameter form is used).

**15. Three errata plus the `node012B` inconsistency — DISCHARGED.**
(i) F-BP5's interlace correction is right and sourced: `node0074` "you use a modulo of 40" for a 40-byte line, `node0077` "Set modulo to 0 for non-interlaced, 40 for interlaced" — adds one line's bytes, does not double. (ii) The attribution is corrected to ADR-0015 Decision 3 / Alternative A3, and I confirmed that is where "DMA participants (their slot is already granted by the arbiter)" lives (ADR-0015:192-198). (iii) `node0022` does say "LPEN =Light pen enable (reset on power up)", likewise LACE and ERSY, and design §1 now sources exactly those three and calls the rest convention. F-16 is recorded with the reading taken (120, not 160).

## New findings

**NF-1 — BLOCKING — The 8-CCK block rule reproduces the five printed anchors and contradicts the relation they come from. It under-fetches every hires window whose span is 4 mod 8.**

Design §4: *"The window is 8-CCK BLOCKS in BOTH resolutions … hires fetches TWO words per plane."* F-BP2's own hires relation is `DDFSTRT = DDFSTOP − 4 × (word count − 2)`, i.e. word count = (STOP−STRT)/4 + 2 — which increments by **one** for each 4-CCK step of DDFSTOP. The block rule increments by two per 8. They agree only when (STOP−STRT) ≡ 0 mod 8. Worked, with the mask applied:

| hires window | F-BP2's relation | design §4's rule |
|---|---|---|
| $3C/$D4 (standard) | 40 | 40 ✓ |
| $38/$D0 | 40 | 40 ✓ |
| $3C/$D0 | 39 | **38 ✗** |
| $38/$D4 (scroll) | 41 | **40 ✗** |

Four sources say the hires quantum is 4 CCK, not 8:

1. F-BP2's relation itself, above.
2. `node0092`, quoted as F-BP8 — "bit H3 only respected in Hires Mode" is stated for **DDFSTOP** as well as DDFSTRT. The design honours H3 in the mask and then quantizes the window to 8, which makes DDFSTOP's H3 bit inert in most alignments. The design's own masking rule and its own window rule disagree.
3. `node008C`, quoted as F-BP13 — "Fetch one extra word per horizontal line and start it 16 pixels before the normal … data-fetch start." F-BP2 defines 16 pixels as 8 clocks lores / **4 clocks hires**. So hires scrolling is $3C→$38 and must yield 41 words. The block rule yields 40 and cannot yield an odd count at all.
4. F-BP2's own printed arithmetic: $81/2 − **8.5** = $38 lores, $81/2 − **4.5** = $3C hires. The lead between DDFSTRT and display start is *one fetch unit plus half a clock* in each mode — 8+0.5 and 4+0.5. That is direct evidence both that the hires unit is 4 CCK **and** that the phase is anchored at DDFSTRT (any other phase breaks the relation). It is a stronger corroboration of the anchor than the `+`/`*` marks, which corroborate parity rather than phase, and the artifacts do not use it.

The ADR's own Ground-truth line already says "**hires 4-slot unit `[4,2,3,1]`**", and the release document's Gate-2 bullet already gives the correct physics — "the hires formula's '-2' means one block past DDFSTOP" — which the adopted rule then does not implement.

The rule that survives everything, and which I checked against all seven cases above plus the two lores anchors: **units of 8 CCK (lores) / 4 CCK (hires), anchored at the masked-and-clamped DDFSTRT; the last unit is the one starting at DDFSTOP, plus — in hires only — one further unit; the extra unit is suppressed when it would start past the $D8 clamp.** That yields 20/40/25/49/21 for the five printed anchors, 39 for $3C/$D0, 41 for the hires scroll, and it explains `node0085`'s "only one word is fetched at this limit" *mechanically* (the pair's second unit would start at $DC) instead of as a named exception.

Two secondary consequences of the current text: the arbiter under-claims 4 CCK per line for misaligned hires windows, which is observable in this release's own CPU-wait acceptance tests; and the $D8 one-word exception is stated in §4 but has no clause in §3's cell logic or §5's predicate, so as written the predicate would claim $DC/$DE where the tick does not fetch.

**NF-2 — BLOCKING — The caller enumeration is still short by one, and the missed site is the stopped CPU.**

ADR D4 and design §6: *"`am_machine.c`'s seven sites (settle ×4, boundary ×3)."* I recounted. Settle at 303, 362, 442, 464 ✓ four. Boundary at 168, 322, 477 ✓ three. And `src/machine/am_machine.c:340`:

```c
return am_bus_elapse(&machine->bus, 1u);
```

That is clause (4), the stopped-CPU path — one CCK per step for as long as the guest sits in STOP. `am_bus_elapse` is one of the four entry points being threaded, so this site must pass storage; left to pass NULL under D4's own bench rule, bitplane DMA goes dark for the entire duration of every STOP, which is neither short nor rare in system code. This is the same defect as rev 1's F-2, one revision later, inside its own repair: **eight** sites, not seven.

**NF-3 — BLOCKING — DS-5's "2-to-1" is not a 2-to-1, and under R0395's frozen grid no per-sprite assignment can satisfy `node0089`, so the residual's own trigger cannot fire.**

The record resolves the conflict by tally: the figures+grid say two sprites, `node012B`'s "one or more of the highest-numbered sprites" and F-BP9's "some sprites" are "compatible with two", therefore 2-to-1 against `node0089`'s "this will disable **sprite 7**". Both supporting sentences are equally compatible with *one* — "one or more" says so in its own words. Neither discriminates, so the tally is one model prediction against one specific primary statement, with two abstentions counted as votes. That is a false claim of majority in an artifact whose whole discipline is that claims be true against evidence (§7.2, §6.4).

Worse, the conflict is mis-located. R0395's grid gives sixteen odd positions in $18-$37 for eight sprites, two each — eight consecutive odd pairs, with no freedom left. The extra lores unit at DDFSTRT $30 with BPU=4 claims $31, $33, $35, $37: four odd positions, i.e. exactly two whole pairs, **under every possible assignment**. So the disagreement is not about *which* sprite; it is structural — either the sprite region's boundary or the fetch phase. (Two repairs would satisfy `node0089`: a region beginning at $15, so that $35/$37 fall outside it; or a +4 phase offset — and NF-1's lead-time argument, 8.5 = one lores unit + 0.5, rules the second one out, which is worth saying because it *strengthens* the anchor the ADR labels an inference.) As written, DS-5's trigger — "the sprite release's own slot placement" — names a degree of freedom that does not exist, so the residual can never discharge through it.

The disposition should be inverted: `node0089` is the only discriminating primary statement available about the fetch/fixed-grid overlap, so it constrains the model rather than being outvoted by it. Nothing observable ships either way in R0410 — there are no sprites — which is exactly why the *record* is the whole deliverable here.

**NF-4 — CONDITION — "The first CCK past the last block" is undefined under a mid-line register write, and the modulo add is unqualified over inactive planes.**

Design §3 evaluates the window per CCK (step 4) but fires the modulo at a *computed edge*. DDFSTRT, DDFSTOP and BPLCON0's HIRES bit are ordinary registers, writable mid-line by the CPU today and by the Copper next release. A DDFSTOP write that moves the edge behind the current hpos means the modulo never fires that line — pointers never advance to the next line — and `bpl_fetched` survives into the following line. This is precisely the question D2 answered honestly for the enables ("per-slot … the only reading the per-CCK tick can honestly give") and left unanswered for the window itself.

Separately: *"add `bpl1mod` to odd planes' pointers and `bpl2mod` to even planes'"* is unqualified, so planes above BPU — which never fetched — have their pointers advanced by a modulo every line. BPLxPT is one of this release's three declared observables. Whether hardware adds the modulo to non-DMA planes is not in the AHRM; the design must either gate the add by `plane <= bpu` or declare the unqualified add a numbered convention with a trigger.

**NF-5 — CONDITION — The header inline duplicates the tick's own claim rule, and a drift between them is a double-grant.**

Design §5 makes `am_chipset_bitplane_claims` recompute the mask/clamp/block/cell arithmetic that §3's tick also computes. If the two spellings ever disagree, the arbiter grants a slot the fetch also takes, or denies one nobody uses — the first is a correctness failure of the thing the arbiter exists for. This is the R0396 lesson verbatim (`am_chipset.h:317-329`: "R0395 introduced the accessor below so the bus and the chipset would share one definition, and the bus kept its own local copy anyway").

There is also an ordering wrinkle: `enter_one_cck` ticks the chipset *for the CCK it enters*, and the denial loop then tests the CCK the machine is already at. A DMACON or DDF write granted at that same hpos would change what a *recomputing* predicate answers about a slot whose fetch decision was already made.

Both dissolve with one change: have the tick record its own decision in a single chipset scalar (`bpl_claimed_this_cck`) and have the inline read it. One spelling, cheaper than any recomputation in the hottest loop — which answers condition 12's cost concern better than the current form — and the arbiter then consults a fact rather than a prediction.

**NF-6 — CONDITION — `steal_wait` consumes the whole reserved half; "the reserved remainder" does not exist, and a test does move.**

`am_bus.h:240-253` — R0408 already split the 32-bit reserved word into `e_wait` and a single `uint16_t reserved`. Taking `steal_wait` from it leaves nothing, so design §5's "the record's remaining reserved half (24 bytes kept; **the reserved remainder asserted zero**)" is false. The 24-byte, no-padding property does survive (8+4+2+2+1+1+1+1+2+2 = 24), but `tests/machine/test_bus_trace.c:46` asserts `r.reserved` by name and must change — which contradicts the ADR's "no test's SEMANTICS move, only signatures". And the header's stated contract, *"an explicit reserved half-word that is always zero"*, is a fourth §24.2 redefinition, undeclared in the Amends block.

**NF-7 — CONDITION — The acceptance specification is a delta against a document that no longer exists.**

Design §7 reads "As rev 1's eight groups, amended". The design was fully rewritten, so groups 1, 2, 5, 6 and 8 are recoverable only at commit `19f3d7a`. Worse, the delta collides with the numbering it references: rev 1's group 4 was *pointer/modulo arithmetic across lines*, and rev 2 says "group 4 reproduces ALL FIVE arithmetic anchors of §4's table". A Gate 3 reader can lose the pointer/modulo suite by following the text. The ADR's Consequences happens to enumerate the substance, which is what keeps this a condition rather than a blocker.

**NF-8 — CONDITION — `DS-5` collides with a registered namespace.**

`CORRECTNESS_CAMPAIGN_STATE.md:325` — *"Naming convention (R0400) — `DS-n` for simplifications"* — and *"From R0400: the four global disclosed simplifications are `DS-1` … `DS-4`"*, all four of the prefetch/TAS family, listed as such in the live register. A source discrepancy is a different animal, and the R0400 convention exists precisely because one prefix meaning two things collided inside a single file once already.

**NF-9 — OBSERVATION — Provenance and cross-artifact drift the revision left behind.**
(i) The ADR's Ground-truth line still reads "research record F-BP1…**F-BP7** (sweep published first)" while the design says F-BP1…F-BP13 — the ADR's own pointer to its sources is stale, and it preserves rev 1's discredited "published" wording. (ii) The release document's Gate 0 bullet still asserts "sweep executed and shown first", which attempt 1 established was false at Gate 0. (iii) Design §6 writes `am_bus_cpu_cycle(bus, cls, address, is_write, storage)`; the real signature is `(bus, address, is_write, width, cls)` — `width` is dropped and the order inverted. (iv) D6 "re-anchors" vs Consequences "row addition", already noted under condition 11.

**NF-10 — OBSERVATION — Two more sentences the release makes false.**
`include/aminds/am_memory.h:127` — *"That is what keeps Memory -> Chipset -> Memory impossible at type level as well as at call level"* — is a third sentence in the same family, not covered by the Amends block's "two headers". Also note the ADR paraphrases `am_bus.h:53-54` as "impossible" when it actually says "they are what **breaks** the … call cycle"; the amendment must be written against the real wording. Separately, `src/machine/am_chipset.c`'s I-6 block states *"Discharge: BPLCON0/LACE at the bitplane-DMA release"* — that sentence becomes false the moment R0410 lands (the carrier arrives, LOF stays 0), and neither artifact schedules its correction.

**NF-11 — OBSERVATION — "Plain-write class" is inaccurate for twelve of its twenty-five members.**
The pointer halves compose into a 32-bit field (PTH → bits 18:16, PTL → bits 15:1, bit 0 forced) and the modulos are signed; they are not stores. Since ADR-0023 D2's contract is being rewritten, the rewrite should say what the class actually does. Relatedly, nothing states that the AHRM's own prescribed idiom — `node0077`, the pointer "written as a long word" — decomposes into PTH-then-PTL through the existing two-word mechanism (`am_memory.c:602`'s R0407 note), which is how the standard Copper/CPU pointer load will actually arrive.

**NF-12 — OBSERVATION, in the design's favour — the even anchor is load-bearing and unstated.**
Masking to $F8/$FC and clamping to $18 all produce even values, which is the only reason "cell parity == hpos parity" holds and therefore the only reason the theft model and the BPU=1..2 claim work. One sentence would make the whole parity argument self-evident instead of coincidental.

## Conditions for approval

Each is satisfied only when its execution is *shown* in the artifact.

1. **Replace the window rule with the 4-CCK hires unit** (units of 8 lores / 4 hires anchored at the masked-and-clamped start; last unit at DDFSTOP, plus one further unit in hires, suppressed past $D8), and print the arithmetic against **seven** cases: the five current anchors plus hires $3C/$D0 = 39 and the hires scroll $38/$D4 = 41. Add the hires-scroll case to the acceptance suite. Cite F-BP2's 8.5/4.5 lead asymmetry as the derivation, and reconcile the ADR's Ground-truth line ("hires 4-slot unit") and the release document's "-2 means one unit past DDFSTOP" with the rule finally adopted. Re-check §8's "cycle-accurate" row against the result.
2. **Enumerate eight `am_machine.c` call sites**, naming `am_bus_elapse(&machine->bus, 1u)` at line 340 and what leaving it NULL would cost (no fetch for the whole of every STOP).
3. **Re-write DS-5's resolution.** State that `node012B` and F-BP9 do not discriminate, so no majority exists; state that under R0395's sixteen-slot region no per-sprite assignment can yield "sprite 7 alone", so the conflict is the region boundary or the phase and not the assignment; make `node0089` the constraint the sprite release must satisfy, and give the residual a trigger that can actually fire (the sprite release's own *region* derivation, or hardware evidence). Renumber out of the `DS-n` namespace (NF-8).
4. **Define the modulo boundary under mid-line writes** to DDFSTRT/DDFSTOP/HIRES, and **gate the modulo add by `plane <= bpu`** or declare the unqualified add a numbered convention with a trigger.
5. **Make the claim rule single-spelled**: have the tick record its decision in one chipset scalar and the header inline read it, or state why two spellings of one rule are acceptable here when `am_chipset.h:317-329` says they are not.
6. **Correct the trace-record text**: `steal_wait` consumes the reserved half entirely; there is no remainder to assert; `test_bus_trace.c:46` changes; and declare the record's contract change in the Amends block.
7. **Correct "five" to eight in Alternatives (A)**, and fix D6's "re-anchors" to match Consequences' "row addition".
8. **Give the fetch-vs-fixed-grid overlap row its verbatim text**, and schedule the correction of `am_chipset.c`'s I-6 discharge sentence.
9. **Reproduce design §7's eight groups in full** rather than as a delta against the overwritten revision, keeping rev 1's group 4 (pointer/modulo) distinct from the new arithmetic-anchor group.
10. **Amend the third header sentence** (`am_memory.h:127`) and quote `am_bus.h:53-54`'s actual wording in the amendment.
11. **Fix design §6's `am_bus_cpu_cycle` signature**, correct the ADR's stale "F-BP1…F-BP7" ground-truth line, and correct the release document's Gate 0 bullet to say what the sweep actually was at Gate 0.
12. **Name the "plain-write" class accurately** (twelve of its members compose rather than store) and state that the long-word pointer idiom decomposes through the existing two-word path.
13. **State the even-anchor property** as the basis of the parity/theft model.

Items 1-3 are the blockers; 4-13 would be conditions on a pass.

## Closing question, answered explicitly

**"What is the most likely way revision 2 causes trouble later, and is that acceptable?"**

The most likely trouble is the **8-CCK block rule**, and it is not acceptable as it stands — not because it is a big error, but because it is a *small, self-consistent* one that this release cannot detect. It reproduces all five anchors the design chose to test, so every acceptance test passes; it fails only on hires windows whose span is 4 mod 8, which is half of all legal hires configurations and includes the one the AHRM prescribes for hires horizontal scrolling. A machine built on it fetches one word per plane too few and steals four CCK too few per line, on exactly those windows — and it will be frozen with a "cycle-accurate" classification. Denise will then place pixels against it, the Copper will time `WAIT`s against it, and when the Visual68000 bus traces eventually disagree, the disagreement will look like a bus bug in a 2027 release rather than a 2026 reading of a word-count formula. What makes this the *most likely* rather than merely the worst is that revision 2 arrived at this rule by following the previous review's own recommendation, verified it against the anchors that recommendation listed, and stopped — the rule's failure lives precisely in the cases nobody was asked to check. The repair is one paragraph, and the correct rule is already half-written in the ADR's own ground-truth line.

The second-most-likely is **`am_bus_elapse` at `am_machine.c:340`**, and it is the same shape as last time: not a crash, not a test failure, just bitplane DMA that does not happen while the guest is stopped, by an amount that varies with the guest's own code. It is acceptable only because it costs one argument to fix, today, before any expected value is written against it.

The third is quieter and worth stating plainly: **DS-5 as currently written cannot be discharged.** It hands the sprite release a question ("which sprite?") that the frozen grid has already answered, and buries the real question (where the sprite region begins, or where the fetch phase sits) inside a majority that does not exist. Residuals that cannot fire do not get revisited; they get inherited. That is acceptable to fix now and expensive to find later, which is the same sentence this Gate has now written three times.

---

*Presented as a recommendation for Francesco's approval, not as a completed gate-pass. Final authority over architecture and release approval rests with him (Manifest, Human and AI Collaboration; Roadmap §3).*

**Files read for this review (absolute paths):**

- `/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/R0410_Bitplane_DMA.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/bitplane_dma_design.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/research_bitplane_dma_ground_truth.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/gate2_review_attempt1.md`
- `/home/francesco/projects/Aminds/docs/adr/0015-timed-bus-path.md`
- `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `am_chipset.h`, `am_memory.h`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `am_chipset.c`, `am_machine.c`, `am_memory.c`
- `/home/francesco/projects/Aminds/tests/machine/test_bus_trace.c`, `test_esync_access.c`
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`, `CORRECTNESS_CAMPAIGN_STATE.md`
- `/home/francesco/projects/Aminds/Aminds_Development_Manifest_v1.3.md`, `Aminds_Strategic_Roadmap_v1.3.md`
- AHRM cache: `.../scratchpad/ahrm_full/` — nodes 0022, 0024, 002C, 0068, 0072, 0073, 0074, 0077, 0080, 0081, 0085, 0089, 008A, 008C, 0092, 00B1, 00C2, 012B, 02CC, 02CD, 02D1, 02D2, 02D4, 01AC