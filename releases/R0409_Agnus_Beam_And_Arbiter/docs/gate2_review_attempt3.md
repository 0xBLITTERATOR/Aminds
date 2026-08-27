<!-- R0409 Gate 2, third attempt - verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. The sweep independently reproduced (12/9/25 nodes), all five additions verbatim, the remainder triaged with nothing falsifying a decided value. Ten conditions, applied and VERIFIED BY DIFF per its own condition 10. -->

I have everything verified. Here is the review.

---

# ADR-0025 rev 3 — Gate 2 Third Attempt

*Model in force: **Opus (claude-opus-5)**, this subagent's ordinary frontmatter default. Read from settings rather than assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `model: claude-fable-5[1m]`, `effortLevel: **xhigh**`. The Machine Timing design-phase override is CLOSED and this is a Custom Chipset release, so ordinary Gate Model Policy rules apply. No fallback observed. I repeat attempt 2's honest note: the settings read `xhigh`, not `max` — `CLAUDE.md`'s "already force `effortLevel: max` globally" remains stale.*

*Method: per instruction I read **every** artifact under review through the shell (`cat -n` / `sed`), never through the `Read` tool. Working tree is clean at `a6c5e47`; HEAD and disk agree. `git diff 1cb4cd1 HEAD` shows **documentation only** — no source or test file changed since attempt 2's baseline, so every code fact attempt 2 verified still holds and the 26,040 PASS baseline is undisturbed.*

## Verdict

**PASS WITH CONDITIONS**

The blocker is genuinely discharged. I re-ran the sweep independently: `grep -l VPOSR` returns **12** nodes and `grep -l DMACON` returns **25** — the record's stated counts, exactly. All five additions (F-AG16…F-AG20) are **verbatim-accurate** against node00A2, node0123, node0126, node02CD and node00A7. Most importantly, I triaged every remaining uncited hit myself, and **no node left in the cache falsifies any decided value** — which is the substantive test attempt 2's blocker failed and this revision passes.

What remains is transcription hygiene and two under-argued reasons. But the hygiene is not trivial in one respect: **the single literal that caused FAIL #2 is still stated inconsistently inside both the ADR and the design.** That is why the conditions below are binding rather than advisory, and why I ask that they be confirmed **by diff, not by commit message** — see NF-3, where a commit message already claims something the diff does not contain.

## Condition-by-condition

**1. Run the sweep (VPOSR, VHPOSR, DMACON, DMACONR); add the five nodes; record a second erratum in the release document *and* the state file. — PARTIALLY**

The core is discharged and independently confirmed:

- **Counts reproduce exactly.** VPOSR → 12 nodes; DMACON → 25 nodes. I ran both.
- **All five additions verify verbatim.** node00A2's bit table (`Use LOF I6 I5 I4 I3 I2 I1 I0 LOL -- -- -- -- v10 v9 V8`) and the three chip-ID lines; node0123's "This flag is set when a blit is in progress"; node0126's "The Zero flag is only valid after the blitter has completed its operation"; node02CD's "If LOF = 0, this is a short frame … If LOF = 1, then this is a long frame"; node00A7's `11 LOLDIS Disable long line/short line toggle`. No transcription defects.
- **I independently verified CC-13's silence claim** the strongest way available: I grepped *every* node containing `DMACON` for power-on/reset/initialization language. Exactly one hit — node0056 — and it states no value. **The silence is genuine.**

Three shortfalls:

- **The VHPOSR sweep is not stated.** Condition 1 named four registers; the record says only "`grep -l VPOSR` → 12 nodes, `grep -l DMACON` → 25". `grep -l VHPOSR` returns **9** nodes, two of which (node0287, node02D3) are outside the VPOSR set. I ran it — see NF-6; nothing on-point was missed — but the record does not show the work condition 1 asked for.
- **The triage is asserted, not published.** "every hit triaged" is a claim about 37 nodes with no record of the outcome. It is unauditable by exactly the discipline this release is correcting.
- **The second erratum is NOT in the state file.** `grep -i "second erratum|sweep|ceremonial|F-AG16|executed"` over `CUSTOM_CHIPSET_MILESTONE_STATE.md` returns nothing on point, and `git show a6c5e47 -- CUSTOM_CHIPSET_MILESTONE_STATE.md` contains **only** the H-1 row change — while that commit's own message reads *"lane-rule citation, **second erratum**, H-1 provenance in the state file"*. See NF-3.

**2. Re-derive I-8 on node00A2 — extent, PAL sourced, NTSC decided, ECS deferral retired. — PARTIALLY**

Substance is right. Extent corrected to bits 14-8; PAL `$00` is now **sourced** for the reference machine rather than picked; NTSC `$10` is modelled per profile; the "an ECS milestone concern" discharge is explicitly retired ("the OCS values themselves are NO LONGER deferred"). The hex reading is disclosed as a reading in both the record and the ADR.

But the derivation is not carried cleanly into the artifacts: **ADR D2's own composition formula still omits the ID term** (NF-2), the design's §6 row still asserts the falsified "bits 14-1=0" (NF-1), the ID's *source* inside the model is unspecified (NF-4), and "bits 7-1 read 0" is presented as a derivation the cited node does not support (NF-5).

**3. Re-source I-7 on node0123 / node0126. — DISCHARGED**

Both quotes verbatim-exact; ADR D3 cites both by node and finding; the values are unchanged, as the condition specified. The framing is right too: BZERO = 0 is offered as "the deterministic rendering of an invalid read", not as a semantic claim about a flag whose polarity (`DMAF_BLTNZERO`) is genuinely confusing.

**4. Correct the ADR's and design's ground-truth headers. — DISCHARGED**

All four sub-items applied. ADR: ground truth reads `F-AG1…F-AG20`; "the completeness family's **FOURTH** occurrence"; "the **fourth** standing corrective"; and "structurally satisfied" is gone, replaced by *"The cache's completeness closes fetch failure modes ONLY; coverage is the register sweep's job."* Design line 4-6 likewise reads `F-AG1…F-AG20` with "complete-cache posture" deleted. (The `Status:` line's own staleness is a *new* defect introduced by rev 3, not a condition-4 miss — NF-8.)

**5. Name I-6's residual; add both strengtheners; cite node02CD. — DISCHARGED**

All three present in ADR D2, and all three check out. The interpretive step is named plainly ("node004D scopes long/short FIELDS to '(interlace only)'"). Strengthener (a) is sound. Strengthener (b) I verified in source: `include/aminds/am_timing.h:87-89` reads *"Interlaced long fields (313 / 263 lines, the Agnus LOF bit) are chipset state and are out of scope until the Custom Chipset milestone"* — the repository has indeed classified 313/263 as the long fields since R0325. node02CD is cited and verbatim-correct.

**6. Record the placeholder-collision; make design §5.1's assertions able to fail. — DISCHARGED**

Design §5.1 now carries it explicitly, correctly **scoped to PAL** ("on PAL, VPOSR = $0000 for all vpos < 256"), with liveness routed through VHPOSR and a driven `vpos >= 256`, and a bench-posture check stated as "a CONTRAST that can fail". The per-profile ID resolves the collision on NTSC for free — a coherence the design does not exploit (NF-11). Minor: the consequence lives only in the design, not in the ADR's Consequences, which is its more durable home.

**7. Fix design §3's lane-rule citation to ADR-0023 D2. — DISCHARGED**

Design line 41-42 now reads *"the **ADR-0023 D2** lane rule (the code's own citation in `timed_byte_read`; rev 2 mis-cited ADR-0024)"* — corrected and the error recorded rather than quietly swapped.

**8. Make design §2's VERTB row match ADR D5; note `changed`'s scoping. — DISCHARGED**

Design line 24 now says the set "**folds into the tick's `changed` flag** (one derivation per CCK — ADR D5; note `changed` is currently scoped below the frame-wrap block, so the fold is a small real restructuring)". I verified the structural claim in `src/machine/am_chipset.c`: the frame-wrap block is lines 401-410, `int changed = 0;` is declared at **line 437** inside a later nested block. The note is exactly right, and the fold is coherent with that block's own comment (`changed` tracks the DERIVATION INPUTS only) since an INTREQ bit 5 set is a derivation input.

**9. Fix H-1's provenance; update the state-file row; name the public symbol. — DISCHARGED**

The strongest of the twelve. All three verified independently:

- `git log -S'227 color clocks long' -- src/machine/am_timing.c` resolves to **`8b97034` (2026-08-22) "feat(machine): R0325 Machine Timing - the CCK master clock"**, and `git show 8b97034:src/machine/am_timing.c` shows the node004C quote *and* the phase-scoping sentence *and* the verification trigger already present at R0325. The ADR's "re-confirms, does not source anew, no production comment changes" is **true**.
- State-file row rewritten to match; I read it at line 172.
- Design §5.1 names `am_timing_line_length()`. Verified public at `am_timing.h:169`; `current_line_length` is `static` at `am_timing.c:31`. The design also names `am_machine_init_with_profile` — verified real at `am_machine.h:163`, with `am_machine_profile_a500_ntsc` at `am_machine.h:84`.

**10. Settle the component order. — DISCHARGED (with one framing caveat)**

The settlement is consistent with the Roadmap text it cites. `Aminds_Strategic_Roadmap_v1.4.md:292-294` reads *"Bitplane DMA is deliberately absent … that is Agnus's first real piece of work"* — exactly the ADR's assignment. And it **really does change no R0409 promise**: R0409 promises no dates, only trigger names; the effect is that I-6, the light pen and BPLCON0 now discharge earlier (Agnus's successor, position 2) rather than at Denise (position 6). Shorter interpretation lifetimes are a gain, and Gate 0's scope is untouched.

The caveat is framing, not substance: the ADR reconciles the Roadmap's *"the Blitter … is the first real competitor with the CPU for arbitrated slots"* (line 284) by reading it as "first **DISCRETIONARY** competitor" and attributing that to "the Roadmap's sense". The Roadmap does not draw that distinction — the ADR is *proposing* a reading of a non-normative document, and should say so. It also calls the section "the Roadmap v1.4 **proposal**'s assignment"; the section is ordinary Roadmap text (`### Component order`, lines 267-285), not a proposal.

**11. Say the two couplings; assert pointer identity. — DISCHARGED**

Both couplings are stated in the ADR's Consequences with the right characterisation (a new *caller* of ADR-0023 D3's second derivation point, not a new point). The predicate is specified as `m->memory.timing == &m->timing`. I verified the existing pattern at `tests/machine/test_machine_cia.c:195-202`, which already asserts `m->bus.timing == &m->timing` — so the new clause yields transitive identity between `memory->timing` and `memory->bus->timing`, closing the divergence hazard attempt 2 named.

**12. Persist the attempt-2 review. — DISCHARGED**

`releases/R0409_Agnus_Beam_And_Arbiter/docs/gate2_review_attempt2.md` exists and is committed, beside attempt 1's.

## New findings

**NF-1 — CONDITION — The design's §6 accuracy table still asserts the exact claim that caused FAIL #2, plus two retired triggers.**

`agnus_skeleton_design.md:100`:

```
| LOF=0 (I-6), BBUSY/BZERO=0 (I-7), VPOSR bits 14-1=0 (I-8), dmacon reset=0 (CC-13) | interpretations/conventions | named, reversible, discharge triggers assigned (playfield/blitter/ECS releases, hardware evidence) |
```

Stale three ways: **"bits 14-1=0"** is false on NTSC and imprecise on PAL after rev 3; **"playfield"** is the vocabulary the ADR's own component-order settlement retired in favour of "the bitplane-DMA release, in the Agnus phase"; and **"ECS"** as a discharge trigger directly contradicts D2's "the OCS values themselves are NO LONGER deferred". A `grep` for `14-1` across the four artifacts shows this is the **only** surviving instance of the falsified claim outside verbatim source quotes and historical narration — and it is in the document Gate 3 reads for its accuracy classification.

**NF-2 — CONDITION — ADR D2's composition formula omits the chip-ID term, so the ADR contradicts itself on the literal that caused FAIL #2.**

ADR-0025 line 75 still reads:

```
VPOSR = LOF<<15 | (vpos >> 8 & 1)
```

That expression evaluates with bits 14-1 zero — i.e. `$0000` on NTSC — while the bolded prose twelve lines below states `$10` for NTSC, and design §5.1 asserts `NTSC VPOSR = $1000`. Under Manifest §11.1 the ADR outranks the design, so an implementer resolving the conflict by authority builds the *wrong* value and then "fixes" a failing test. The formula was correct under rev 2's flat-zero reading and was not updated when the prose was. This is the churn-artefact I was asked to hunt, in its most consequential position.

**NF-3 — CONDITION — The second erratum is missing from the state file, and the commit message says it is there.**

Condition 1 required the erratum in the release document **and** the state file. The release document has it (§2, "**Second erratum against this release's own Gate 0**: the fourth corrective's first application was ceremonial"). The state file does not: its errata block (lines 96-110) still enumerates four correctives with no mention that the fourth's first application failed. `git show a6c5e47 -- CUSTOM_CHIPSET_MILESTONE_STATE.md` contains only the H-1 row edit, yet the commit is titled *"…, second erratum, H-1 provenance in the state file"*.

This matters structurally, not bureaucratically. `CLAUDE.md` item 1 makes the state file the thing every future session reads first; the standing correctives live there precisely so successors inherit them. A lesson about a corrective decaying into ceremony, filed only in the release document of the release that decayed it, is invisible to exactly the audience it exists for. It is also, at reduced scale, the *same shape* as the blocker: written, claimed, not executed.

**NF-4 — CONDITION — Where the per-profile chip ID comes from inside the model is unspecified, and it puts a non-counter datum across the beam attach.**

D2 fixes the signature as `am_chipset_beam_read(const am_chipset_t *, const struct am_timing *, uint8_t reg, uint16_t *out)` and nowhere says which argument supplies "PAL or NTSC Agnus". I checked: it *is* reachable — `am_timing_t` carries `am_timing_standard_t standard` (`am_timing.h:109`) — so the signature suffices and no redesign is needed. But two things follow that the ADR does not state:

1. **A state-ownership choice (§15.6) is left to Gate 3.** "Which Agnus is installed" could be derived per-read from `timing->standard`, or be chipset-owned state seeded at init from the profile. Both are defensible; the ADR chooses neither, and `am_timing.h:39-42` explicitly frames the standard as "a machine-profile property … not a" clock property, which makes the derivation a decision rather than a lookup.
2. **The attach now carries more than counters.** The ADR's own Amends bullet says "the beam registers READ the master clock's counters", and D2 describes the arrow as "read-only (memory → timing, const)". After rev 3, VPOSR also reads the clock's *video standard* — a chip-identity datum, not a counter. Under §16.3 that should be said, not discovered at implementation.

**NF-5 — CONDITION — "Bits 7-1 read 0" is stated as a derivation, and the node it derives from documents the opposite behaviour for OCS-absent hardware.**

D2 asserts: *"Bits 7-1 read 0: LOL and v10/v9 are ECS-only fields absent from an OCS Agnus, the rest unassigned."* The premise (LOL and v10/v9 are ECS-only) is well founded. The inference **absent ⇒ reads 0** is not — and the counter-example is in node00A2 itself, four lines below the table the ADR quotes:

> "The original Denise (8362) does not have this register, so **whatever value is left over on the bus from the last cycle will be there**."

The same node that supplies I-8 documents that, on OCS, hardware which does not implement something returns bus residue rather than zero. Zero is still the right *choice* — the model has no residue mechanism, inventing one is far out of scope, and Reproducibility (§7.3) demands a fixed value — but it is a **convention over an uncertainty**, not a derivation. As written it is the "right decision, invented reason" pattern that failed attempt 1. Note the ADR's named residual for I-8 is currently *only* the hex reading; the unimplemented-bit question is not named at all.

**NF-6 — OBSERVATION — Three on-point sweep hits remain uncited. None contradicts a decided value; all three would strengthen.**

I triaged all 37 hits. The five the record added are the right picks, and nothing left in the cache falsifies anything. Three, however, bear directly on decided claims and appear nowhere:

- **node00AD** (`C Enhanced Chip Set / ECS Registers`) — the ECS register map lists `004 VPOSR **chg** R A`. This is the *hard* corroboration for I-8's "LOL and v10/v9 are ECS-only" premise: VPOSR is explicitly one of the registers **changed** by ECS. Currently that premise rests only on node00A2 sitting in an ECS appendix.
- **node0056** (`Starting the Copper After Reset`) — *"At power-on or reset time, you must initialize one of the Copper location registers … before Copper DMA is turned on."* It states no value, so CC-13's silence claim survives intact — but it is indirect support that DMA channels are **off** at power-on, which is CC-13's chosen value.
- **node02D3** (`sprite_move.asm`) — `MOVE.B VHPOSR(a0),d6 ;Read Vertical beam position.` Commodore's own code performing a **byte read at the even address** to obtain V7-V0. That is a primary-source consumer for design §3's lane-rule application to the newly claimed registers, which currently rests on precedent alone.

**NF-7 — OBSERVATION — The record's sweep statement covers VPOSR and DMACON only; VHPOSR is not shown.** `grep -l VHPOSR` returns 9 nodes, two outside the VPOSR set (node0287, an index; node02D3, above). I ran it so the gap is closed on substance, but the record does not demonstrate the coverage condition 1 asked for. Publishing the triage — even as one line per node — would make the corrective auditable instead of assertable, which is the whole point of erratum #5.

**NF-8 — OBSERVATION — ADR status line vs body.** `docs/adr/0025-agnus-skeleton.md:3` reads **"Status: Proposed, revision 2"**; line 11 of the same block reads "This is revision 3". The design gets it right ("design for ADR-0025 revision 3"). One word, but it is the first line a ratifier reads.

**NF-9 — OBSERVATION — R0325's verification trigger has fired and nothing records that it was visited.** `am_timing.c`'s H-1 comment (verified at `8b97034`) says: *"VERIFICATION TRIGGER: the Custom Chipset milestone's Agnus/beam-counter work, or any primary-source statement of the phase, must confirm or correct this before anything depends on it."* R0409 **is** that work. Rev 3's decision to change no production comment is right on provenance grounds (NF-7 of attempt 2 was correct), but it leaves a live trigger that has now been reached, examined, and consciously left open, with no trace in the file that owns it. A future reader arriving at that comment cannot tell whether it has been visited. One added sentence — "reached at R0409; lengths re-confirmed from node004C, phase still unconfirmed, nothing yet depends on it" — is factual, not provenance-inflating.

**NF-10 — OBSERVATION — Two stale lines in the state file beyond NF-3.** Line 113-117 still describes the Agnus Gate 0 record as "F-AG1…**F-AG9** verbatim from the complete cache" (it runs to F-AG20), and line 121 still reads "**Next action: R0409 Gate 1**" while the release is at its third Gate 2. The file is being actively maintained (rev 3 edited it), so these are live staleness, not frozen history.

**NF-11 — OBSERVATION — The NTSC ID hands design §5.1 a free liveness assertion it does not take.** Because NTSC VPOSR = `$1000` at any `vpos`, the NTSC profile alone distinguishes live from placeholder without needing a driven `vpos >= 256` or a VHPOSR proxy. The design's condition-6 remedy is correct but more elaborate than it now needs to be.

**NF-12 — OBSERVATION — node0123 carries two caveats the blitter release will need.** Beyond the quoted sentence, the node warns that the busy bit "may not yet be set" if the blit has been locked out of memory access, and that "Starting with the Fat Agnus the blitter busy bit has been 'fixed' to be set as soon as you write to BLTSIZE". Correctly out of R0409's scope — the ADR defers both — but worth banking now that the node is read, so the blitter release does not re-discover it.

## Conditions for approval

Ordered by consequence. All are documentary or one-clause; **none requires redesign, new evidence, or a scope change.** D1-D7, the attach shape, the arbiter confirmation, the LOF reversal and the I-8 re-derivation all stand.

1. **Complete ADR D2's composition formula** so it includes the chip-ID term, and make it agree with D2's own prose and design §5.1's `$1000`. The ADR is the authoritative artifact; it must not state the pre-correction value in its normative expression. (NF-2)
2. **Correct design §6's accuracy row**: bits 14-8 per profile (PAL `$00` / NTSC `$10`), bits 7-1 = 0; replace "playfield" with the bitplane-DMA release in the Agnus phase; **delete "ECS"** as a discharge trigger, which the ADR retired. (NF-1)
3. **Record the second erratum in `CUSTOM_CHIPSET_MILESTONE_STATE.md`**, in the errata block where the standing correctives live — not only in R0409's release document. Add the meta-corrective this release actually earned: *a corrective is not applied until it is executed and its execution is shown.* Twice now a corrective has been authored and not run; the state file is the only place a successor will find that out. (NF-3, and fresh-eyes item (c))
4. **Name the chip ID's source and ownership in D2**: state whether it derives from `timing->standard` (verified reachable, `am_timing.h:109`) or is chipset-owned state seeded from the profile, and state explicitly that the beam attach now carries the video standard as well as the counters — an §15.6/§16.3 disclosure, one sentence, not a design change. (NF-4)
5. **Reclassify "bits 7-1 read 0" as a convention over an unstated hardware behaviour**, citing node00A2's own DENISEID bus-residue sentence as the reason it is not a derivation, and add it to I-8's named residual alongside the hex reading. Zero remains the right value. (NF-5)
6. **Publish the sweep's triage** — one line per node for the 37 hits, or at minimum the disposition of the on-point remainder — and **state the VHPOSR sweep** (9 nodes). Bank node00AD as the hard corroboration for I-8's ECS-only premise, node0056 as CC-13's indirect support, and node02D3 as the lane rule's primary-source consumer. (NF-6, NF-7)
7. **Fix the ADR's status line** to "Proposed, revision 3". (NF-8)
8. **Soften the component-order framing**: present "first DISCRETIONARY competitor" as *this ADR's reading* of the Roadmap's sentence rather than as "the Roadmap's sense", and drop "proposal" when citing `### Component order`, which is ordinary Roadmap text. (Condition 10 caveat)
9. **Refresh the two stale state-file lines** (F-AG9 → F-AG20; "Next action: R0409 Gate 1"). (NF-10)
10. **Verify conditions 1-3 by diff before Gate 2 is carried forward.** Given that commit `a6c5e47`'s message claims a state-file erratum its diff does not contain, and given two prior failures of the authored-but-not-executed kind, applied-ness on this release should be confirmed against `git show`, not against commit messages or a session's report.

I record explicitly that I considered **FAIL** and rejected it. The case for a third FAIL is NF-1 plus NF-2: the literal that caused FAIL #2 still appears in its falsified form inside both primary artifacts, and this release's own history argues that "it is stated correctly elsewhere in the document" is precisely the reasoning that produced four errata. But the test a Gate 2 FAIL should meet is whether the *work* is missing, and here it is not: the sweep was run, its counts reproduce exactly under independent execution, all five citations are verbatim, and — the decisive point — I triaged the remainder myself and **found nothing that falsifies a decided value**. That is the substantive question attempt 2 failed and this revision answers. Failing it a third time over five one-line edits would make the gate unpassable by attrition and would punish a revision that did the hard part correctly. The conditions carry the residue instead, with condition 10 as the guard against them becoming ceremonial in turn.

## Fresh-eyes items, answered

**(a) Is modelling NTSC = `$10` the right §7.3 call, and is the hex reading honestly disclosed?**

Yes to both, and the reading is better supported than the ADR argues.

On §7.3: Historical Fidelity is first, and a real NTSC Agnus returns `$10` in bits 14-8. A flat zero would make an NTSC-composed machine identify itself as a **PAL** Agnus — historically false, and *detectably* false: node00A2 exists precisely because `graphics.library` derives `GFXF_HR_AGNUS` from this field. The model ships both profiles as first-class (R0394) and this release's own beam test composes NTSC, so the wrong answer would be reachable in the suite. Nothing below Historical Fidelity in the priority order argues the other way — a per-profile constant costs one lookup, so this is not even a Performance or Maintainability trade. Per-profile is correct.

Note also how narrow the risk is: PAL's `$00` is zero under *any* numeric reading, so the hex reading affects **only the NTSC constant**, on a non-reference profile. That is a single literal, bounded and reversible.

On honesty: yes, disclosed — F-AG16 says "Reading, stated … disclosed as a reading, not bare transcription", and ADR D2 both flags it inline and names it as I-8's residual. The ADR under-sells it, though. It asserts "the IDs are the I5:I4 bit pair" without saying why the alternative fails. The argument it should make: node00A2 says "there are **four** possible settings", and under hex `{00,10,20,30}` maps to I5:I4 = `{00,01,10,11}` — a contiguous two-bit field, exactly four values, with PAL/NTSC on I4 and HiRes on I5. Under decimal, `{0,10,20,30}` = `{0000000, 0001010, 0010100, 0011110}` scatters four values across four non-adjacent bits — a bizarre encoding for a four-value chip ID. Hex is not merely conventional for a hardware manual; it is the only reading under which the field is a field.

On coherence with the NTSC beam test: it interacts **well**, better than the design notices. `$10 << 8 = $1000`, which is what design §5.1 asserts. And because NTSC VPOSR is non-zero at every `vpos`, the NTSC profile the long-line test already uses *by itself* resolves the placeholder collision that condition 6 exists to work around (NF-11). The two decisions reinforce each other; nothing in them conflicts.

**(b) Is the component-order settlement consistent with the Roadmap, and does it really change no R0409 promise?**

Consistent on the load-bearing half, reinterpretive on the other, and it genuinely changes no promise.

The load-bearing half is exact: Roadmap v1.4 line 292-294 assigns bitplane DMA to Agnus in the ADR's own words, "Agnus's first real piece of work". The reinterpretive half is line 284, "the Blitter … is the first real competitor with the CPU for arbitrated slots" — which, taken flatly, is in tension with bitplane DMA (Agnus, position 2) stealing even slots before the Blitter (position 5) exists. The ADR's discretionary/unconditional distinction resolves it and is a *real* distinction — bitplane theft is deterministic within DDF windows, while blitter contention is demand-driven and BLTPRI-dependent, which is what H-3 is actually about. My only objection is attribution: the ADR presents this as the Roadmap's sense when it is the ADR's reading of a non-normative document. Say so (condition 8) and the settlement is clean.

No promise changes. R0409 commits to trigger *names*, not dates; the effect is that I-6, the light-pen latch and BPLCON0 discharge at position 2 rather than position 6 — shorter interpretation lifetimes, which is strictly better. Gate 0's scope is untouched, so this correctly stayed a Gate 2 edit rather than becoming a Gate 0 amendment.

**(c) Is the second-erratum framing accurate and appropriately severe?**

Accurate, and rhetorically severe — but its **placement under-delivers the severity it claims.** The release document adopts the reviewer's own word ("ceremonial"), classifies it correctly as a second erratum against R0409's own Gate 0 rather than laundering it into the existing four, and does not soften it. That is the right register.

What is missing is the consequence. The lesson is filed in the release document of the release that produced it, and **not** in the state file where standing correctives live and where every future session is directed to look. So the record of "a corrective proved optional" is itself stored optionally. Worse, the fourth corrective was *not amended* — it still says "sweep every node", which is the rule that was already broken; what this release actually learned is one level up: *a corrective is not applied until it is executed and its execution is shown*. That meta-corrective is the single highest-value output of three Gate 2 attempts, and it currently does not exist anywhere. Condition 3 exists to fix exactly this.

**(d) Remaining inconsistency among the four artifacts after three revisions.**

Four, all traceable to churn: NF-2 (ADR formula vs ADR prose vs design §5.1 — the ID literal), NF-1 (design §6 vs everything else — the same literal, plus two retired triggers), NF-8 (ADR status line vs ADR body — revision number), NF-10 (state file vs record — F-AG9 vs F-AG20, and a stale next-action). The pattern is consistent and worth naming for future revisions: **prose blocks get rewritten, tables and headers do not.** Every one of these four defects lives in a table cell, a status line, or a summary field — never in the paragraphs the revision was actually editing. A revision pass that greps its own changed literals across all four artifacts (`14-1`, `revision`, `F-AG9`, `playfield`, `ECS`) would have caught all four in one command; I found them that way.

## Closing question, answered explicitly

> *"What is the most likely way revision 3 causes trouble later, and is that acceptable?"*

Not the evidence, and not the architecture. The sweep is real this time — I reproduced its counts, verified its five citations verbatim, and triaged its remainder myself without finding a single node that falsifies a decided value. I-8 is now the best-sourced interpretation in the document, LOF is triple-corroborated and agrees with a classification the repository has carried since R0325, and D1-D7 have survived three independent reviews unchanged. Those are settled.

The most likely trouble is that **rev 3's own repairs are trusted rather than checked, and the NTSC chip ID ships as `$0000`.** The mechanism is already visible in the artifacts. `a6c5e47`'s commit message says it recorded the second erratum in the state file; the diff shows it did not. Design §6 still asserts `bits 14-1=0`. ADR D2's normative formula still computes `bits 14-1=0`. Under Manifest §11.1 the ADR outranks the design, so a Gate 3 implementer who resolves the contradiction by authority implements the falsified value, sees design §5.1's `$1000` assertion fail, and "corrects" the test to match the ADR. The release would then freeze having *re-introduced* the exact defect that failed its second Gate 2 — with three review reports on file saying it was fixed, because in the prose it was.

That is not acceptable as it stands, and it is very cheap to prevent: one term added to a formula, one table row rewritten, one paragraph in the state file, and a diff-level confirmation rather than a message-level one. Conditions 1-3 and 10 exist for exactly this, and I would ask that they be treated as blocking on the *freeze*, not merely noted at the verdict.

The second, milder trouble is worth taking knowingly. The NTSC constant rests on reading `{00,10,20,30}` as hexadecimal. If that reading is wrong, one literal on one non-reference profile changes, caught by a test that names it. Against that: the reading is what makes node00A2's "four possible settings" a coherent two-bit field, the alternative requires a four-bit scattered encoding no chip designer would choose, and the ADR discloses it as a reading in three places. That is a well-bounded, well-flagged, reversible risk on the correct side of §7.3 — precisely the shape an interpretation is supposed to have.

**Recommendation to Francesco: PASS WITH CONDITIONS — ten conditions, all documentary or one-clause, none requiring redesign, new evidence, or a scope change.** The blocker that failed attempt 2 is genuinely discharged and independently verified; what remains is churn residue and two reasons stated more strongly than their sources support. I would ask that conditions 1-3 and 10 be confirmed applied **by diff** before the release proceeds to Gate 3, given that this release has now twice produced a corrective that was written rather than executed. Final approval authority is yours — I present this as a recommendation, not a gate-pass.

**Files referenced (absolute paths):**
- `/home/francesco/projects/Aminds/docs/adr/0025-agnus-skeleton.md` (status line 3; D2 formula line 75; I-8 lines 77-90; I-6 lines 91-114)
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/agnus_skeleton_design.md` (line 22, line 24, lines 41-44, §5.1 lines 58-74, line 100)
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/research_agnus_ground_truth.md` (F-AG16…F-AG20, lines 180-214)
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/R0409_Agnus_Beam_And_Arbiter.md` (§2 gate history, lines 48-63)
- `/home/francesco/projects/Aminds/releases/R0409_Agnus_Beam_And_Arbiter/docs/gate2_review_attempt1.md`, `.../gate2_review_attempt2.md`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md` (errata block 96-110; Gate 0 line 113-121; H-1 row 172)
- `/home/francesco/projects/Aminds/Aminds_Strategic_Roadmap_v1.4.md` (§ Custom Chipset, component order 267-285; "already in hand" 288-294)
- `/home/francesco/projects/Aminds/src/machine/am_timing.c` (H-1 comment 5-30; `current_line_length` 31; `am_timing_line_length` 121)
- `/home/francesco/projects/Aminds/include/aminds/am_timing.h` (standard enum 46-49; `am_timing_t.standard` 109; long-fields note 87-89; public API 169)
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c` (frame wrap 401-410; `changed` block 436-458)
- `/home/francesco/projects/Aminds/include/aminds/am_machine.h` (profiles 84, 163), `/home/francesco/projects/Aminds/src/machine/am_machine.c`
- `/home/francesco/projects/Aminds/tests/machine/test_machine_cia.c` (wiring predicate 195-202), `test_machine_interrupts.c:79,457`, `test_memory_map.c:155,333,634`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/` — sweep executed over all 745 nodes; verified this session: **00A2, 0123, 0126, 02CD, 00A7** (the rev-3 additions), and triaged **00AD, 0056, 0057, 0075, 00E0, 00E1, 00F2, 010E, 017E, 0189, 0192, 0193, 01AC, 0285, 0287, 0289, 02D3, 025F, 0264, 0030, 02CC, 02D1, 02D2, 02D9, 02DE, 02DF, 02E0**