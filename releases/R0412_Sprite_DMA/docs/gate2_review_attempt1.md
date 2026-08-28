<!-- R0412 Gate 2, first attempt - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Three blockers, all specification: F-1 the slot closed form placed sprites 4-7 outside the frozen region; F-2 the state machine's transitions inconsistent in three reachable cases (zero-height, the null-sprite idiom, persistently-denied slot B); F-3 the field restart cited as sourced when inferred, and at line 0 it breaks node02D2's own list. Fifteen conditions C-1..C-15 including five Gate 0 record repairs under the new protocol's own checklists. Applied as rev 2. -->

I have completed the review. Every claim below was executed and its execution is shown.

---

# ADR-0028 — Gate 2 Architecture Review (attempt 1)

*R0412 (Sprite DMA), Gate 2. Run on Opus 5 (this subagent's frontmatter default). Effort: the user-level `~/.claude/settings.json` names `effortLevel: xhigh` and `model: claude-fable-5[1m]`; this repository's `.claude/settings.json` carries a `permissions` block and no model pin — both files read, not assumed. The Machine Timing design-phase override is CLOSED (`CLAUDE.md`); the active milestone is Custom Chipset, so the Gate Model Policy's ordinary rule-13 escalation governs and Opus is correct here. No fallback observed. Review only — **no repository file was modified**. Sources: the 745-node AHRM cache; the repository's own frozen code; arithmetic re-executed in `python3`. This is a recommendation to Francesco, not a gate-pass.*

## Verdict

**FAIL** — three blocking findings, all in the *specification of the state machine and its slot arithmetic*, plus five Gate 0 record repairs owed under the very protocol this record is the first to be written under.

The release's architectural **concept is sound and I verified it**: the fixed odd slots, "no arbiter change" (structurally true, not merely asserted), the one decode table paying its R0411 dividend, one write path for three writers, and the SRC-1 BPU-parameterized derivation — all four check out against the code and the sources. The failure is narrower and repairable without redesign: the slot formula as written places five of eight channels outside the frozen grid; the state machine's transition conditions do not produce the behavior the ADR states in three reachable cases; and the field-restart point is cited as sourced when no cited node states it, and is demonstrably incompatible with the manual's own worked example. Rev 2 should be a bounded revision of Decision 2 plus record repairs, not a new design.

---

## 1. What is genuinely new here

Stated precisely, because three of the four candidates turn out to be variations the project has already resolved:

1. **The first FIXED-grid DMA client.** R0395 froze the sixteen odd positions of `$18-$37` as `AM_SLOT_CLASS_SPRITE` *data*; nothing has ever consumed them. Bitplane DMA (R0410) is conditional and window-derived; the Copper (R0411) rides the even class. This is the first engine whose slots are named by the grid itself.
2. **The first intra-Agnus precedence.** `bpl_claimed` was born (ADR-0026 D3) as an *arbiter input*: chipset → bus. R0412 makes it a *chipset → chipset* signal — the first time one Agnus engine's decision inside a colour clock changes another Agnus engine's behaviour in the same colour clock. That makes `bpl_tick` before `spr_tick` load-bearing in a way `bpl_tick` before `cop_tick` already was, and it deserves the same explicit ordering decision R0411 wrote for its one ordering choice (§16.4 forbids relying on accidental ordering). The ADR states the placement but not the constraint.
3. **The first replicated per-channel state** (8 × 7 fields) and the first *per-channel* state machine driven by beam comparison.
4. **Not new:** the 48 registers (R0411's table, plus rows), the composing pointer pair (BPLxPT's exact shape, mask `$0007FFFE` verified), the W-only read placeholder, the NULL-storage bench posture, one-write-path-with-side-effects (R0411's Copper is already the second writer; the channel is the third).

---

## 2. The Gate 0 Research Protocol checklists, run mechanically

This record is the first under `docs/guides/GATE0_RESEARCH_PROTOCOL.md`, so I ran both checklists as artifacts, not prose.

| item | result |
|---|---|
| **A-i** sweep across the ENTIRE corpus, unfiltered | **PASS.** `grep -lai sprite` over all 745 nodes returns exactly **110**, matching the record. |
| **A-ii** every returned node listed with a disposition; no "not read" | **PASS on completeness, FAIL on one disposition.** The table has exactly 110 rows, 110 unique, and `comm` against the sweep shows **zero missing and zero extra**. 47 USED + 63 CONSULTED = 110. But node0088 is disposed "irrelevant here" while carrying *"NOTE: Fetching an extra word for scrolling will disable some sprites"* — see C-1. |
| **A-iii** completeness claims shown, not asserted | **PARTIAL.** The standing cache-closure claim is **true and I re-verified it**: 743 referenced node ids, 745 present, zero unresolved, the two unreferenced being root/TOC. But the record's *other* completeness claim — "The union of the register-name hits is contained in the 110" — is **false as written** (C-2). |
| **A-iv** page-count vs text-layer | **PASS (vacuous).** No new source entered the corpus this release. |
| **A-v** never "the sources do not state X" without what they state adjacent | **FAIL.** The reset-value claim lives only in the ADR, with no sweep and no adjacent statement (C-5). |
| **B-i** single-source claims state the independent evidence checked | **PASS.** F-SP10 checks the encodings against the manual's own worked vectors; I re-derived `$6D60,$7200` → VSTART 109 = 65+44, HSTART 192 = 128+64, VSTOP 114 = 109+5 against five descriptor pairs, and `$8080,$8D00` → 128..141 against thirteen. Both hold. |
| **B-ii** the winning source named on its own terms | **PASS**, with one omission (C-4: F-SP3 harmonises a real Appendix-A-vs-chapter-4 disagreement instead of naming it). |
| **B-iii** counts are not resolutions; abstentions are not votes | **PASS, and this is the record's best work.** SRC-1 is dissolved by parameterisation rather than by tally, and I verified the derivation numerically (§4 below). |
| **B-iv** a recorded outlier stays recorded | **PASS.** F-13's even-parity resolution is inherited, not re-litigated: the design puts sprites on odd slots and leaves the even class alone. |

---

## 3. Blocking findings

### F-1 — The slot-pair formula is arithmetically wrong in both artifacts. BLOCKING.

**What I checked.** The design's §3 closed form, the ADR D2 parenthetical, and the prose examples, against `am_chipset_slot_class`'s frozen region.

**What I found.** Design §3 reads *"Sprite n owns odd positions `$19+4n*2` and `$1B+4n*2`"*; ADR D2 reads *"sprite n owns the odd pair `$19+8n`?"*. Both are the same wrong expression, and both are contradicted by the prose beside them ("slots 2n and 2n+1 of the sixteen odd positions", "sprite 7 = $35/$37"). Executed:

```
odd positions $18-$37: 16 -> 0x19 0x1b 0x1d 0x1f 0x21 0x23 0x25 0x27 0x29 0x2b 0x2d 0x2f 0x31 0x33 0x35 0x37
ADR/design formula : {0:(0x19,0x1b) 1:(0x21,0x23) 2:(0x29,0x2b) 3:(0x31,0x33)
                      4:(0x39,0x3b) 5:(0x41,0x43) 6:(0x49,0x4b) 7:(0x51,0x53)}   == prose?  False
correct closed form  $19+4n / $1B+4n                                              == prose?  True
```

Sprites 4-7 land at `$39-$53` — outside `AM_SLOT_CLASS_SPRITE` entirely, inside the range the grid marks FREE and the bitplane window occupies. The error is *silent* against the arbiter (those positions are still odd, so "sprites deny nobody" would still hold) and silent against the parity tests; only arithmetic against the frozen region catches it. Under the Manifest's authority order (§11.1) an approved spec is what Gate 3 implements, so a wrong formula beside a right example is not a typo, it is the R0411 blocker's shape ("the slot parity REVERSED against the code's own even-free grid").

**Repair.** One spelling, in both documents: `slot A = $19 + 4n`, `slot B = $1B + 4n`, `n = 0..7`; delete the `$19+8n?` parenthetical rather than leave a corrected hypothesis on the page; and have the acceptance suite assert all sixteen positions against `am_chipset_slot_class` returning `AM_SLOT_CLASS_SPRITE`, so the formula can never again disagree with the frozen grid silently.

### F-2 — The state machine's stated behaviour does not follow from its stated conditions, in three reachable cases. BLOCKING.

**What I checked.** ADR D2's four state clauses and design §4, executed by hand against node00C8's own sequence, node00BD's termination sentence, and node00C2/node02D2's null-sprite posture.

**(a) The zero-height case cannot fire where the ADR says it fires.** ADR D2 states: *"Edge: VSTOP == VSTART → the **next line's** pair is fetched as CONTROL"*. The specified ACTIVE test is `vpos == VSTOP`. On the next line `vpos = VSTART+1 ≠ VSTOP = VSTART`, so the control branch cannot fire there. It fires on the *same* line — and only if the channel's own two slots have not already been consumed that line. Design §4's parenthetical ("the ACTIVE line below immediately takes the control branch") describes the same-line reading; the ADR describes the next-line reading. Two documents, two behaviours, one test.

**(b) The null-sprite idiom — the manual's own recommended posture — is unsafe.** node00C2 requires every unused channel to point at "a safe null sprite"; node02D2 parks seven channels on one all-zero longword. That is exactly VSTART = VSTOP = 0. Under the design as written (frame wrap sets FETCH_CONTROL at vpos 0/hpos 0; WAIT_VSTART is tested "each CCK, free"), the sequence is: control pair fetched at the channel's own slots on **line 0** → WAIT_VSTART → still line 0, so `vpos == VSTART == 0` matches immediately → ACTIVE, with the line's slots already spent → line 1 onward `vpos ≠ VSTOP = 0`, so the control branch never returns and **the channel streams two data words per line through chip RAM for the whole field**. What makes the all-zero pair safe on hardware is node00BD's own sentence — *"If the VSTART value ... is lower than the current beam position, this sprite will not be reused in this display field"* — and the design's line-0 restart is the one beam position at which VSTART 0 is *not* lower.

**(c) A persistently denied slot B never terminates.** The release's flagship case (lores, BPU 1, DDFSTRT `$30`) denies exactly `$37` — sprite 7's *second* slot — on every line. Under CC-20 ("no fetch, no pointer advance, **no state change**") combined with the positional binding (slot A = first word), the channel consumes one word per line instead of two, DATB never updates, the pair alignment shears permanently, and — because the ACTIVE → WAIT_VSTART transition is bound to slot B — **the channel never reaches its VSTOP transition and walks memory to the frame wrap**. That may well be a defensible rendering of "this will disable sprite 7", but it is the derivation's own consequence and it is nowhere stated; design test 7 asserts "$37 stolen (stall)" without saying what the channel then does for the remaining 300 lines.

**Repair.** Re-specify D2's transitions so one document says one thing, and decide explicitly:
- where the WAIT_VSTART comparison is evaluated (evaluating it **at the channel's own slot** rather than every CCK makes (b) safe by node00BD's own mechanism, costs 1/113 as much, and is the smaller change — but it is a decision, not a detail, and must be recorded as one);
- whether the ACTIVE → WAIT_VSTART transition is bound to slot B's *completion* or to the slot pair having *passed* (case (c));
- and state the zero-height case as a sequence of (line, slot, action), not as prose.

### F-3 — The field restart is cited as sourced, is not, and as chosen breaks the manual's own worked example. BLOCKING.

**What I checked.** ADR D2's "Frame wrap: every channel `spr_state := FETCH_CONTROL` (the field-based restart node00BE/00C0 **describes**)" against those two nodes verbatim, then the chosen restart line against node02D2's Copper list under R0411's frozen `cop_tick`.

**What I found.** node00BE step 4 says *"For each subsequent display field, during the vertical blanking interval, rewrite the sprite pointers"*; node00C0 says the same about pointers. **Neither describes a state-machine restart.** Calling an inference a description is the exact defect ADR-0023 D3 was corrected for at R0407 ("revision 1 wrongly called it a transcription"), and here it hides a decision with a large observable.

The observable: `cop_tick` reloads COP1LC at (vpos 0, hpos 0) and a MOVE completes at hpos `4k-2`. node02D2's list has no WAIT, and on line 0 the vertical window (DIWSTRT `$2C81` → lines 44..244) is shut, so no bitplane cell competes and the arithmetic is exact:

```
node02D2's own list, line 0 of every field
spr slotA   PTH/PTL at A  slotB   PTH/PTL at B   effect
  0  0x19        new/new   0x1b        new/new   ok
  1  0x1d        new/new   0x1f        new/new   ok
  2  0x21        new/new   0x23        new/new   ok
  3  0x25        new/OLD   0x27        new/new   control pair read from a wrong address
  4  0x29        OLD/OLD   0x2b        new/OLD   control pair read from a wrong address
  5  0x2d        OLD/OLD   0x2f        OLD/OLD   control pair read from a wrong address
  6  0x31        OLD/OLD   0x33        OLD/OLD   control pair read from a wrong address
  7  0x35        OLD/OLD   0x37        OLD/OLD   control pair read from a wrong address
```

Five of eight channels — in the AHRM's own `sprite_display.asm`, which the record cites as F-SP10 and which the design's test 6 intends to run as "the cross-engine test" — fetch their control pair from a stale or half-updated pointer on line 0 of *every* field. ADR D2's "a stale pointer re-reads whatever it points at, **faithfully**" is only faithful if the restart happens after software's own VB rewrite; at line 0 it happens before it, for the majority of channels, in the manual's own example. Note this is R0412's to decide, not R0411's: before this release no sprite fetch existed to race.

**Repair.** Number the restart as the convention it is (CC-21 or equivalent), with owner and trigger like every other row; choose a restart line at which the manual's own example loads before it fetches (any line > 0 suffices for node02D2's 18-MOVE list; the AHRM is silent on the hardware's actual line, and that silence is the trigger's content); and show the example working under the chosen value, the way R0411's mask was shown against node005B's listings. Record the rejected rival (restart at vpos 0) and *why* — the null-sprite collision of F-2(b) is the reason, and it is a good one.

---

## 4. What I verified as CORRECT (so rev 2 does not re-open it)

- **SRC-1's derivation.** Re-executed independently from `bpl_ddf_window`, `k_bpl_cell_plane_lores/hires` and the clamp, not from the record's paraphrase. At DDFSTRT `$30` lores the odd cells are `$31`=P4, `$33`=P2, `$35`=P3, `$37`=P1 — exactly as ADR D5 states. `$37` is claimed at **every** BPU ≥ 1 (so node0089's sentence is never false); BPU ≥ 2 adds `$33` (sprite 6's second slot); BPU ≥ 3 adds `$35`; BPU ≥ 4 gives both pairs of 6 and 7; BPU 5/6 add only even cells `$32`/`$36`, so no further sprite is touched. Hires `$30` BPU 1 → `$33`+`$37`; BPU ≥ 2 → all four. All of the design's test-7 numbers that are stated are right.
- **The clamp corollary.** `AM_CHIPSET_DDF_MIN` = `$18` is exactly the sprite region's start, so refresh (`$01-$07`), disk (`$09-$0D`) and audio (`$11-$17`) are structurally unreachable by any DDF program. True.
- **I-9's direction is genuinely corroborated, not circular.** Under the reverse assignment, DDFSTRT `$30` would disable sprites 0 and 1; node0089 says sprite 7. The sentence discriminates.
- **"No arbiter change" is structural, not asserted.** `cpu_slot_is_eligible` returns 0 on odd `hpos` *before* consulting any claim scalar, and `cop_tick` returns early on odd `hpos`. All sixteen sprite positions are odd, so a sprite claim cannot intersect either predicate; ESYNC accesses skip the eligibility loop entirely. Sprites deny nobody — CPU, Copper or E-cycle.
- **The decode dividend.** `am_memory.c` delegates to `am_chipset_custom_decode((masked & 0x1FE), …)` and routes by class; a WRITE-class offset read returns the window placeholder. 48 rows, zero memory edits, W-only reads correct with no new code. Selects 40..87 stay inside `uint8_t`.
- **Register map and encodings.** node0060 verbatim: `$120-$13E` sixteen pointer halves, `$140-$17E` stride-8 POS/CTL/DATA/DATB, all W, 48 total. node003F/0040/0041 confirm the bit fields, "writing this address disables sprite horizontal comparator circuit", "Writing to the A buffer enables (arms) the sprite", "must be initialized by the processor or Copper every vertical blank time".
- **Manual mode with SPREN off** (node00C7) is satisfied by construction, because the semantics live in the write path and the gate lives in the engine.
- **The whole-struct memcmp claim** is substantively right: every one of these files compares `&a->chipset` wholesale, so the new fields are covered automatically.

---

## 5. Conditions (to apply in rev 2, alongside the three blockers)

**C-1 — node0088's disposition.** It is dispositioned "CONSULTED, irrelevant here — horizontal scrolling intro" while carrying *"NOTE: Fetching an extra word for scrolling will disable **some sprites**"* — one of the two sentences the Gate 0 Research Protocol's **own B1 founding case** names as the abstentions that were miscounted at R0410. A node the protocol cites in the conflict cannot be "irrelevant here". Re-disposition as USED and add it to F-SP12's convergent set (it strengthens the derivation).

**C-2 — the containment claim is false as written.** Executed: five nodes matching the register-name patterns are *outside* the 110 (node0070, node0071, node0083, node0084 — the display window's own VSTART/VSTOP/HSTART — and node0285, an index), and nine "attach" nodes are outside it (peripherals, audio channel attachment, connectors, glossary). Substance unaffected; the *claim* is exactly the kind A-iii says must be shown. Replace with the executed diff and a one-line disposition for the fourteen.

**C-3 — "the 38 USED nodes" — the table has 47.** Counted by pattern: 47 USED, 63 CONSULTED, 110 total.

**C-4 — an unrecorded source disagreement.** F-SP3 attributes "bits 6-3 make zero" to node003F. node003F actually prints *"06-04 X Not used"* and **omits bit 3 entirely**; "6-3" comes from node00BB and node00CE. Appendix A and chapter 4 disagree, and bit 3 has no Appendix A row at all. Nothing behavioural depends on it (the model stores the raw word), which is exactly why it should be *recorded* rather than harmonised — the SRC-2 precedent (R0411: "node004A and node00AC print different boundaries, recorded not modelled").

**C-5 — the reset-value claim has no Gate 0 behind it.** ADR D1's "no reset-value source contradicts 0 — the CIA `$FFFF` precedent checked for: none here" appears nowhere in the record, and the sweep as executed *could not* have found such a source: it was keyed on "sprite" and the register names, and the node that would carry one is node0171 ("Reset and Early Startup Operation"), which never says "sprite". I read node0171: it is silent on custom-register reset state. The claim survives — but show the search, and satisfy A-v by naming what the sources *do* say adjacent: node00C2's *"An uninitialized sprite could cause spurious sprite video to appear"* (the hardware does **not** promise a safe reset state), and node0022's "(reset on power up)" as the manual's phrasing when it *does* state one. Then either fold the sprite registers explicitly under CC-13's already-decided reasoning (node0171 governs the whole chipset; the convention supplies the value) or give them their own row.

**C-6 — "the nine `machine_state_equal` memcmps" — there are ten** since R0411 added `test_copper.c`.

**C-7 — the casualty prediction names the wrong files.** The ADR names `test_copper`/`test_bitplane_dma`, neither of which sets SPREN. `tests/machine/test_agnus_skeleton.c` sets DMAEN|SPREN at three sites — line 691 (`$FFFF`), line 748 (`$83FF`), line 764 (`$FFFF`, bench) — which after this release arm eight channels on pointer 0. This is R0411's own casualty repeating in the same file (its COPEN writes hung it). Sprites cannot hang the bus, so the risk is state churn rather than a hang; name it anyway, and sweep for it at Gate 3 rather than discovering it.

**C-8 — state the ordering as a decision.** `bpl_tick` **must** precede `spr_tick` (the precedence is read from `bpl_claimed`, "current by tick order"); `cop_tick`'s position relative to `spr_tick` is free, because the two never intersect (even vs odd). Say both, the way R0411 said its one ordering decision — §16.4 forbids depending on accidental ordering even when the dependence happens to be benign.

**C-9 — "Transition test each CCK, free" is neither free nor a detail.** Eight comparisons every colour clock is ~35M/s on the reference target, against a tick whose bitplane path is built around a quiet-CCK early return; and the evaluation point is load-bearing for F-2(b). State the cost and the chosen point.

**C-10 — publish the full steal table.** I derived it; the release should carry it rather than three examples. Also correct design test 7's "DDFSTRT=$18: the whole region contested": at `$18` lores BPU 1 only the four *second* slots (`$1F,$27,$2F,$37`, sprites 1/3/5/7) are contested; the whole region falls only at lores BPU ≥ 4 or hires BPU ≥ 2. And BPU 3 (sprite 7 fully denied, sprite 6 half) is missing from the case list.

**C-11 — SRC-1's row cannot both close and carry a trigger.** ADR D5 says the row "closes with this derivation and hardware evidence as its residual trigger". Close SRC-1 *as a source conflict* — the two statements converge once parameterised, which is a genuine result — and migrate the residual to **I-9's** row, since every "which sprite" answer in the derivation rests on the assignment I-9 supplies. One row closed, one row inheriting; nothing left hovering.

**C-12 — deferrals need owners and triggers, not just names.** "Rows at freeze" lists I-9, CC-19, CC-20, SRC-1. It omits the F-SP11 list (each with its owning release), and omits `spr_armed` and HSTART as **stored-not-consumed** state — the I-6 precedent (LACE stored at R0410, trigger named, owner named) is the shape to copy.

**C-13 — write down the chip-column rule once.** ADR-0026 D1 kept BPLCON1/BPLCON2 out of the table *because F-BP1 marks them chip column D*. SPRxDATA/DATB are column D too, and are going in. The distinguishing rule is real and already implicit in the codebase — registers Agnus's DMA writes are modelled (BPLxDAT is the exact precedent, also column D), pure-Denise control registers are not (BPLCON1/2; CLXCON/CLXDAT stay deferred) — but a reader will ask, and node00CF's "holding registers for the data obtained by DMA cycles" is the sentence that answers. State it, and state §15.6 ownership plainly: the chipset owns all 56 new fields; Denise will be a *reader*, never a second owner.

**C-14 — say why 48 explicit rows.** ADR-0026's Alternative E rejected derived tables; the sprite range is dense and would decode arithmetically in four lines. Explicit rows are almost certainly right (greppable, consistent, smallest change), but after a 40 → 88 select growth the choice should be argued rather than assumed.

**C-15 — name the observability gap.** Sprite DMA has no bus-trace representation and cannot acquire one from `steal_wait`, because it never contends with the CPU. That is fine now and *not* fine at the blitter, which needs to know whether an odd slot was requested ("If a device does not request one of its allocated time slots, the slot is open for other uses", node012B). Record it as a deferral with the blitter release as owner, so the absent claim scalar is a decision rather than an omission.

---

## 6. Priority order (§7.3) and boundaries

**Historical Fidelity (1).** Where the design is right it is right for sourced reasons; where it fails (F-2, F-3) it fails *against* the sources — the null-sprite idiom and node02D2's own listing. That is the correct place for a Gate 2 to bite, and it is why the verdict is FAIL rather than conditions.
**Architectural Correctness (2).** The boundaries hold. **§14.2**: the map stays chipset-owned, memory keeps window and lanes; zero router edits verified. **§14.3 / §14.4**: untouched; no HAL surface (ADR-0008's HAL Gate 2 still fires at Paula). **§15.6**: one owner, the chipset — needs the sentence in C-13. **§16.2**: the new engine is independently testable and observable through the struct; `am_chipset.c` at ~1800 lines will pass 2100, which is a maintainability trend worth naming even though keeping the engine in place is the smallest correct change today. **§16.3**: the one cross-engine dependency is an explicit named scalar — but it must be *documented as an ordering constraint* (C-8) to stay non-hidden. **§18.3**: fixed-slot allocation on the frozen grid, arbiter untouched, verified structurally.
**Maintainability (3).** Served by the one table and the one write path. C-14 and the two-spellings risk in F-1 are the exceptions.
**Reproducibility (4).** Whole-struct memcmp covers the new fields; `am_chipset_init`'s memset keeps padding zero. No new nondeterminism. ✓
**Performance (5).** C-9 is the only item, and it is correctly ranked fifth — the objection is that the claim "free" is unevidenced (§7.2), not that the cost is unaffordable.
**Development Convenience (6).** Not the deciding factor anywhere I could find, including in the rejection of hardware pointer reload (Alternative C), which is the right call for the right reason.
**§17.6** classification table present and honest. **§24.3**: adequate once C-12 lands.

**Milestone scope (Roadmap).** In scope: Custom Chipset is open, and sprite DMA is Agnus-side fetch machinery continuing R0410/R0411. One documentation nit: the state file calls the sprites "component order position 4", but position 4 in its own enumerated order (CIA A → CIA B → Agnus → Copper → Paula → Blitter → Denise) is Paula.

## 7. Does this need an ADR? (§7.5)

**Yes, and ADR-0028 is the right vehicle** — this is new CPU-adjacent machine state (56 fields), a new engine, and the first intra-Agnus precedence relationship. "No new ADR" was never available here. What is owed is a **revision 1 → 2**, bounded to Decision 2 (the state machine and the restart), Decision 5's row disposition, and the Consequences block. Decisions 1, 3, 4 and the Alternatives survive intact, with Alternative B gaining the multi-line consequence F-2(c) exposes.

## 8. Does this send the release backward?

**To Gate 1, yes** — F-1, F-2, F-3 are specification defects, and F-3 requires a decision (the restart line) that Gate 1 must make and justify, not Gate 3 discover.
**To Gate 0, partially** — C-1 through C-5 are record repairs, and A-ii's own wording makes one of them (C-1) a finding "the record must resolve before Gate 2, not a status it may carry into it".
**Scope (Gate 0's cut) is not challenged**: Agnus-side only, Denise deferred with a named list, is the right boundary and I would not move it.

## 9. Process notes

- **Gate 3 model:** Opus, per rule 13, as the ADR states — correct, and rule 13's Gate-4 Fable escalation stays available for a primary-source finding.
- **Still owed before Francesco approves:** the independent, structured second review of the ADR, run blind, archived in the release's `docs/` (his standing requirement; R0398 precedent). This report is the Gate 2 review and does not substitute for it.
- **Authority:** I may propose and analyse only. This verdict is a recommendation for Francesco's approval, not a completed gate-pass.

---

**Archive this report at** `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/gate2_review_attempt1.md`.

Key paths referenced: `/home/francesco/projects/Aminds/docs/adr/0028-sprite-dma.md`, `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/sprite_dma_design.md`, `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/research_sprite_dma_ground_truth.md`, `/home/francesco/projects/Aminds/docs/guides/GATE0_RESEARCH_PROTOCOL.md`, `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_memory.c`, `/home/francesco/projects/Aminds/tests/machine/test_agnus_skeleton.c`, `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`.