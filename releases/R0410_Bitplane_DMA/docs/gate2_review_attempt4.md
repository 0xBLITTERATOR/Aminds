<!-- R0410 Gate 2, fourth attempt - verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-29. All three blocker repairs verified at their sources; 'the physics did not move, the architecture did not move.' Ten conditions (registration/coverage/wording), applied as revision 4. -->

# ADR-0026 rev 3+cp — Gate 2 Fourth Attempt

*Ran on Opus (claude-opus-5), the frontmatter default, at Max effort. The Machine Timing design-phase Fable override is closed (`CLAUDE.md`, "CLOSED 2026-08-24"); the active milestone is Custom Chipset, so the Gate Model Policy's ordinary rules apply and there is no substitution to record.*

## Verdict

**PASS WITH CONDITIONS**

The three blockers are genuinely repaired, verified at their sources and not merely at the pointer's location. The physics stayed closed — I re-checked only what this pass newly wrote, and found one arithmetic error inside a *proof* (NF-2) whose conclusion nevertheless survives. Eight of thirteen conditions are discharged; five are partial, and every partial is registration, coverage or wording, not architecture. Nothing here sends the release back to Gate 0 or Gate 1: the scope is unchanged and the specification's substance is unchanged.

**Blocker repairs, verified:**
- **(1) The record is inverted.** `research_bitplane_dma_ground_truth.md:152-173` now carries all four required moves: no majority (node012B's "one or more" and F-BP9's "some sprites" discriminate nothing, "the earlier '2-to-1' counted abstentions as votes and is retracted"), four claimed odd slots against two-slot sprites, node0089 as the constraint on the sprite release's region derivation, and `SRC-1`. `DS-5` now appears in **zero** of the ADR, design and record, and in **neither** state file — the `DS-n` namespace was never polluted (`CORRECTNESS_CAMPAIGN_STATE.md` carries DS-1…DS-4 only). Its three surviving occurrences are all in the release document's Gate-history bullets, each overturned by the next bullet — legitimate history, the same disposition attempt 3 granted the "-2 means one block past DDFSTOP" line.
- **(2) `bpl_claimed` is in ADR D3** (`0026-bitplane-dma.md:178`), and `grep "per denial-loop iteration"` returns nothing across all four artifacts. D3's cost now reads "one scalar read in the denial loop; the mask test lives in the tick where it always was", word-for-word the design's §5. The new `am_bus.h` citation is accurate: the header really says *"tested FIRST against the CCK the machine is already at … established either by the tick that arrived there, or, at the origin, by reset itself"* (`am_bus.h:47-50`).
- **(3) The gate is mode-aware in both artifacts.** ADR D2 (`:113-119`) and design §3 (`:52-56`) both read "the planes the ACTIVE PATTERN gives a cell AND whose number ≤ BPU", both name **CC-16**. CC-16 is a free number (highest pre-existing is CC-13 in `CUSTOM_CHIPSET_MILESTONE_STATE.md:213`; CC-14/CC-15 are R0410's own).

**Boundaries touched.** Unchanged from attempt 3 and re-confirmed: §15.6 State Ownership (chipset owns fetch registers/pointers/latches/bookkeeping; memory keeps contents) — satisfied; §14.2 Layer Responsibility (the fetch calls `am_memory_storage_read16`, never `memory->chip[]`) — satisfied; §16.3 No Hidden Coupling (every Chipset→Memory edge visible at its call site, the view being an argument) — satisfied in mechanism, with NF-3/NF-4/NF-7 as couplings-by-omission; §24.2 five controlled redefinitions declared, now with the line-127 narrowing NF-7 of attempt 3 asked for; §16.2 Component Isolation (NULL-storage bench posture) holds; §14.3/§14.4 untouched. §7.3: Historical Fidelity is respected; NF-2 is a Priority-2 (§7.2 No Magic) defect in a stated proof, not a fidelity one.

## Condition-by-condition

**1. Revise the research record (inversion, SRC-1) — DISCHARGED.** Verified above. The record and the ADR now state the same resolution of the same discrepancy, with the same trigger and owner. Section heading still carries a bare attempt number (NF-9).

**2. Carry the single-spelling repair into ADR D3 — DISCHARGED.** Verified above, including the deleted cost claim and the optional `am_bus.h` citation, which is quoted correctly.

**3. Correct the modulo gate for hires and number the hole — PARTIALLY.** The gate is correct and identically spelled in both artifacts, and CC-16 is named in both plus the release document. But CC-16 is **created and never registered**: it is absent from the ADR's own ratification enumeration (`:313` lists "CC-14/CC-15/SRC-1 and the overlap row"), it has no verbatim row in the Consequences block that gives verbatim text for I-6, I-7, CC-14, CC-15, SRC-1, H-2/H-3 and the overlap row, and it is absent from design §8's residual row (`:203`). D2's inline "row at ratification" is the only instruction, and it says nothing about what the row says. See NF-1. No acceptance coverage either — NF-5.

**4. Settle the modulo boundary's two open edges — PARTIALLY.** Both edges are settled, identically, in both artifacts: enable-independent (`ADR:122-125`, `design:56-60`) and may-fire-more-than-once with BPLxPT reflecting every add. The backstop is named defensive-and-unreachable in both. **Its stated proof is wrong in lores** — NF-2. Structural placement of the boundary relative to §3's early-returning list is still prose-only — NF-11.

**5. Extend `check_bus_discipline.sh` with the third check — PARTIALLY.** Declared in the ADR Amends (`:50-55`) and echoed in the release document. Absent from the design entirely (`grep check_bus_discipline` on the design returns nothing), including §7, which advertises itself as the Gate 3 shape "IN FULL". And as literally worded the check cannot be implemented — NF-3.

**6. Narrow the `am_memory.h:127` amendment; state the forward declaration — DISCHARGED.** ADR `:45-50` narrows correctly (type-level half stays true) and states the `struct am_memory;` forward declaration. Verified at source: `am_chipset.h:129` forward-declares `struct am_timing` and nothing else. Design silent — NF-4.

**7. Dispose of DS-2 explicitly — PARTIALLY.** The condition as worded is met: ADR Consequences `:352-363` fires it, cites this release's own node012B sentence and ADR-0015 D12's transfer, and resolves it as no-lock-by-platform-doctrine with the residue placed on the bus-trace/blitter track. What is missing is the row text, in the same bullet block that invokes "State-file rows, verbatim at ratification". Answering the question directly: **no, the ADR does not specify the update text**, and it names neither file, while two DS-2 rows exist with different shapes — `CORRECTNESS_CAMPAIGN_STATE.md:410` (four columns, the ADR-0015 D12 transfer in its third) and `CUSTOM_CHIPSET_MILESTONE_STATE.md:210` (three columns, "open, strengthened at R0404 … the chipset arbiter quotes F-CC4"). See NF-6.

**8. Finish condition 12 inside the ADR — DISCHARGED.** `grep "plain-write"` across all four artifacts returns exactly one hit, `design:23`, where it is the retracted name in quotes explaining the rename. ADR Alternatives (F) `:291-292` now reads DIRECT-REGISTER in both places.

**9. Correct the release document's "ADR-0015 D13" — DISCHARGED.** Now "ADR-0015 Decision 3 / Alternative A3's DMA sextet" (`:22`). The attribution is right: `check_bus_discipline.sh`'s own header names D13 as the Gate-obligation decision.

**10. Reproduce overlay-blindness and re-entrancy in §3; disambiguate "review condition N" — PARTIALLY.** §3 (`:64-73`) carries both arguments in full, in the R0406 structural style, with no deferral. But **design §6:160 still reads "ADR-0015 D5(iii) and Alternative E3 discharged as rev 2 stated"** — the identical defect, one section further on (NF-8). Disambiguation reached only the lines this pass touched (NF-9).

**11. Note the homonym — DISCHARGED.** Design `:149-153`. Verified: `am_bus_trace_attach(bus, trace, am_bus_trace_record_t *storage, capacity)` at `am_bus.h:551-553`.

**12. Qualify Consequences' "no test's SEMANTICS move" — DISCHARGED.** ADR `:299-302`: "no test's semantics move EXCEPT the one Amends names — `test_bus_trace.c`'s `reserved` assertion — only signatures."

**13. Hires BPU=3 in group 3; the no-truncation property in §4 — DISCHARGED.** Design §7 group 3 (`:171-174`) and §4 (`:97-104`). I re-derived both: with the hires unit `[4,2,3,1]` on an even anchor, cell 2 is even and carries plane 3, so BPU=3 takes half the even cells — the design's claim is right. And the no-truncation property holds: `$F8`/`$FC` make start and stop unit-multiples, and both clamp bounds ($18 = 24, $D8 = 216) are multiples of 8, so (stop − start) is always an exact multiple of the unit in both modes. ADR silent on BPU=3 — NF-14.

## New findings

**NF-1 — CONDITION — CC-16 is created by this pass and never registered.** ADR `:118` promises "row at ratification"; the enumeration at `:313` and the verbatim-row block at `:323-347` both omit it, as does design §8's residual row. Every sibling residual this release creates (CC-14, CC-15, SRC-1) has verbatim row text. A convention that is not in the state file does not exist for the next release: this is the same class of loss as the un-revised record, moved from the evidence tier to the registration tier.

**NF-2 — CONDITION — The backstop's stated proof is false in low resolution.** Both artifacts say "the $D8 clamp ends every window by $DB" (`ADR:128-129`, `design:61-63`), presented in the design as "its proof". That is the hires bound: a hires unit is 4 CCK, so a last unit at the clamped $D8 ends at $DB. A **lores** unit is 8 CCK, so a last unit at $D8 ends at **$DF**. The conclusion survives — lines are 227 or 228 CCK (`AM_TIMING_LINE_CCK_SHORT`/`_LONG`, i.e. $E3/$E4), so $DF is still short of the wrap and the backstop is still unreachable — but the number printed as the proof proves only half of what it is asked to prove, which is exactly the §7.2 shape this Gate has failed the release for twice.

**NF-3 — CONDITION — The contracted third check cannot be implemented as worded.** The ADR contracts: "`am_chipset.c` calls only `am_memory_storage_*`, never a timed accessor, never `am_bus_*`". `src/machine/am_chipset.c` today contains `am_bus_reset` at lines 233, 247 and 249 and `am_memory_reset` at line 274 — all inside comments, all deliberate and load-bearing prose (the R0407/R0406 reset-ordering rationale). A grep-shaped check in the existing script's style goes red on the first run. Also, the script's check (2) uses an explicit participant-TU list precisely so that a new participant file "must be ADDED here deliberately"; the new check names only `am_chipset.c` and does not say whether `am_cia.c` joins it.

**NF-4 — CONDITION — Two of this pass's repairs live only in the ADR.** Neither the third check nor the `struct am_memory;` forward declaration appears anywhere in the design, whose §6 is the threading section and whose §7 declares itself the Gate 3 shape "IN FULL". §11.1 keeps the obligations alive, but a Gate 3 working from the specification implements neither.

**NF-5 — CONDITION — The mode-aware gate has no acceptance coverage.** Design §7 group 4 still reads "planes > bpu NOT advanced (the condition-4 gate)" — the pre-repair spelling — and no group exercises hires BPU=5/6, the case CC-16 exists for and the case the blocker was about. Its sibling convention CC-14 is tested (group 8). A hole that has now been described three times but never asserted.

**NF-6 — CONDITION — DS-2's disposition carries no row text and names neither file.** See condition 7 above. The two rows differ in column count and content, so "DS-2's row updates" is not executable as written.

**NF-7 — CONDITION — The light-pen latch: a trigger this release inherits, disposed in half a clause.** ADR-0025 `:329-330`: *"The three discharge triggers anchored here — I-6 (LOF), the light-pen latch, BPLCON0 generally — fire at the bitplane-DMA release, in the Agnus phase"*; ADR-0025 `:242-245` puts the latch on D4's deferral list "with the BPLCON0 trigger"; and the **active** state file's own next-action line names it — `CUSTOM_CHIPSET_MILESTONE_STATE.md:144`, "BPLCON0 (discharging I-6, LPEN, LACE's carrier)". ADR-0026 gives I-6 a named successor release, a verbatim row and a §24.3 impact clause, and gives BPLCON0 D1's full treatment. The latch gets `D6`'s last line: "LPEN likewise stored; the light-pen latch stays deferred (no pen)." No trigger, no owner, no row, no named successor. This is DS-2's shape under a different name, and attempt 3's own sentence applies to it verbatim: it either fires or is deferred with a stated reason *and a trigger*, and prose-with-a-parenthesis is the disposition the residual discipline does not accept for its two siblings in the same sentence of the same prior ADR.

**NF-8 — CONDITION — The "as rev 2" deferral survives, one section over.** `design:160`, "ADR-0015 D5(iii) and Alternative E3 discharged as rev 2 stated." Attempt 2 raised this shape for §7; attempt 3 raised it for §3; both were repaired where pointed. §6 was never checked. The substance survives in ADR D4, which is what keeps this a condition rather than a blocker — the same reasoning attempt 3 applied.

**NF-9 — CONDITION — Attempt-name disambiguation is partial, and the ADR now mixes two attempts' numbering inside one document.** The ADR's bare "review condition" 7, 9, 10, 11, 13 and 14 are attempt 1's; but `ADR:347`'s "review condition 8" is **attempt 2's** (attempt 1's condition 8 was "reconcile the modulo point"; attempt 2's was "schedule the correction of `am_chipset.c`'s I-6 discharge sentence", which is exactly what that line describes). The design's bare numbers are attempt 2's, its explicit ones attempt 2's and 3's. The research record's own section heading, `:152`, reads "(the review's condition 6)" — attempt 1's — three lines above a clause that says "the third-attempt inversion". Three artifacts, three numbering bases, one phrase.

**NF-10 — CONDITION — Artifact identity is stale in three places.** (a) The ADR is still labelled "revision 3" after a 75-line condition pass, against this release's own two-step precedent — `d053407` bumped rev 1→2 on applying fifteen conditions, `db48688` bumped rev 2→3 on applying thirteen, `6b10429` applied thirteen and bumped nothing. The archived attempt-3 report now quotes "revision 3" text (D3's "per denial-loop iteration") that revision 3 does not contain. (b) `ADR:19`, "Third attempt before freeze", and a Status narrative that recounts revision 1's and revision 2's FAILs in detail and never mentions the third — the ADR, the artifact §11.1 sends Gate 3 to, records two of three FAILs. (c) `design:3`, "two Gate 2 FAILs".

**NF-11 — OBSERVATION — §3's structure still contradicts its own prose on the enable gate.** The five-step "cheapest first" list early-returns at `DMAEN && BPLEN`; the boundary's enable-independence is asserted in prose after the list. The declaration is explicit enough to be normative, so the ambiguity attempt 3 raised is settled — but the shape Gate 3 will code from is the list, and the list does not contain the boundary. One structural edit (evaluate the boundary before the list, or add it as step 0) makes the prose unnecessary.

**NF-12 — OBSERVATION — `SRC-n` is coined without saying what it is.** Fourteen occurrences across the four artifacts, no expansion of the letters and no class definition, while the namespace it was moved *out of* is defined explicitly at its own coinage (`CORRECTNESS_CAMPAIGN_STATE.md:325`, "Naming convention (R0400) — `DS-n` for simplifications"). SRC-1 will land in a state file at ratification as the first member of an undefined class.

**NF-13 — OBSERVATION — "SRC-1 records the one discrepancy" is not literally true.** Design §8 `:199`. The record carries a second source conflict at `:142-149`: node012B's six-plane lores "160 time slots" against its own 80-cycle allocation line and Figure 6-11's 6×20 = 120, resolved in favour of 120. I read node012B directly to be sure these are two different sentences and not one misread: the source contains *"During the display time for a six bitplane display (low resolution, 320 pixels wide), 160 time slots will be taken by bitplane DMA"* **and**, separately, the hires *"(40 \* 4 = 160 time slots)"* which attempt 3 cited as corroboration. The record's characterisation is correct; only §8's "one" is. The model contradicts a printed source sentence, and that fact lives in the evidence tier alone.

**NF-14 — OBSERVATION — ADR D3's hires paragraph still stops at BPU=1/2 and BPU=4.** Condition 13 put BPU=3's half-theft in the design's group 3; the ADR's own theft profile does not mention it. Not a contradiction — "with one or two hires planes the claimed cells are odd and steal nothing" is true — but an ADR-only reader gets two of three cases.

## Conditions for approval

Applied before Gate 3 opens (they change what Gate 3 reads):

1. **Register CC-16.** Add it to the ADR's ratification enumeration and give it verbatim row text with owner and trigger, in the form its three siblings already have; add it to design §8's residual row.
2. **Fix the backstop's proof.** The bound is $DF (lores, 8-CCK unit at the clamped $D8), not $DB; state both modes and keep the conclusion, whose real proof is that $DF is short of the 227/228-CCK line.
3. **Re-word the third check so it is implementable**, excluding comment text (`am_chipset.c` today has four comment references to `am_bus_reset`/`am_memory_reset`), and say whether it covers the participant-TU list or `am_chipset.c` alone.
4. **Carry the third check and the forward-declaration property into the design** — §6 for the declaration, §7 for the check — so the specification contains the whole of what Gate 3 must build.
5. **Cover the mode-aware gate in the suite**: hires BPU=5/6 advances no plane-5/6 pointer (CC-16), the way group 8 covers CC-14.

Applied before freeze:

6. **Give DS-2 its row text**, naming both files and both row shapes.
7. **Dispose of the light-pen latch the way I-6 was disposed** — a named successor release, an owner, a trigger and a row — since ADR-0025 anchored its discharge here and the active state file says so.
8. **Repair `design:160`'s "as rev 2 stated"** by reproducing the D5(iii)/E3 discharge argument in place.
9. **Finish the attempt-name disambiguation** in all three artifacts, including `ADR:347` (attempt 2's condition 8, currently sitting among attempt 1's numbers) and the record's section heading.
10. **Bump the ADR to revision 4, record the third attempt's FAIL and its thirteen conditions in the Status block, replace "Third attempt before freeze", and correct the design's "two Gate 2 FAILs".**
11. *(Optional, one line each)* Move the modulo boundary into §3's numbered structure; define what `SRC-n` denotes at its coinage; correct design §8's "the one discrepancy"; add BPU=3 to the ADR's hires theft profile.

## Closing question, answered explicitly

**"What is the most likely way this causes trouble later, and is that acceptable?"**

The most likely trouble is **CC-16 silently failing to exist**. It is the only item on this list that survives Gate 3, Gate 4 and Gate 5 untouched and then disappears: Gate 3 will implement the behaviour, because both artifacts state it plainly and identically; Gate 4 will not test it, because no group asks; and ratification will not record it, because the list Francesco applies does not name it. In eighteen months someone opens the state file, finds CC-13 through CC-15 and SRC-1 with owners and triggers, finds no CC-16, and reads `plane has a cell AND plane <= bpu` in the code as an unexplained conjunction — the No Magic failure in its slowest form, arriving by omission rather than by assertion. That is acceptable **only because it is fixed by one row**, which is why it is condition 1 rather than a fourth FAIL. If it is not applied, the release ships a numbered convention that nothing outside the release folder knows about.

The second is **NF-7, the light pen**, and it is quieter still, because it looks discharged. ADR-0025 named three triggers in one sentence; two of them get rows, impact clauses and named successor releases in ADR-0026, and the third gets a parenthesis. The active state file will say LPEN was discharged at R0410 while nothing was decided about it and no future release owns it. That is the pattern this Gate blocked DS-2 for last attempt, and it was in the same neighbourhood the whole time.

The third is **NF-10**, which is trouble of a kind this Gate has already caused itself: an ADR labelled revision 3 that is not the revision 3 the archived report reviewed, whose Status tells a reader there were two failed attempts when there were three. The reviews are archived precisely so that the reasoning survives; a document whose version label lies about which text it holds makes those archives unusable at exactly the moment someone needs them.

What I want on the record in the release's favour: attempt 3's judgement held. The physics did not move, the architecture did not move, and I found nothing wrong with D1-D7. Every blocker repair is real and reached every artifact this time — the record is inverted at its source, `bpl_claimed` is in the ADR with the contradicting cost sentence deleted, and the mode-aware gate is spelled identically in both documents. The one arithmetic error I found is in a proof, not a model, and its conclusion is true for a reason the artifacts do not yet print. What remains is registration, coverage and the documents' own account of themselves. That is a materially different failure surface from the three that came before, and it does not warrant a fourth FAIL.

**Presented as a recommendation for Francesco's approval, not as a completed gate-pass.** Final authority over architecture and release approval rests with him (Manifest, *Human and AI Collaboration*; Roadmap §3).

**Files read (absolute paths):**
- `/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md`, `/home/francesco/projects/Aminds/docs/adr/0025-agnus-beam-and-arbiter.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/R0410_Bitplane_DMA.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/bitplane_dma_design.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/research_bitplane_dma_ground_truth.md`
- `/home/francesco/projects/Aminds/releases/R0410_Bitplane_DMA/docs/gate2_review_attempt1.md`, `gate2_review_attempt2.md`, `gate2_review_attempt3.md`
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/R0409_Agnus_Beam_And_Arbiter.md`, `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/agnus_skeleton_design.md`
- `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `am_chipset.h`, `am_timing.h`
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `am_machine.c`, `am_timing.c`
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`, `/home/francesco/projects/Aminds/CORRECTNESS_CAMPAIGN_STATE.md`, `/home/francesco/projects/Aminds/CLAUDE.md`
- AHRM cache: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/node012B.html`