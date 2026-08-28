I have completed the review. Full report follows.

---

<!-- R0414 Gate 2, attempt 1 — verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus 5), 2026-08-28. The central claim is CONFIRMED by independent re-measurement of node02D4 (own decoder, own calibration, own cell/delimiter/glyph extraction) and by mechanical re-derivation of every F-GC3 row; the counter-hypothesis is dead six ways. Eleven conditions: C-1 no Release Document exists (Manifest §5.2, §11.1 slot 2 empty); C-2 the spec does not name three demonstrations that must be re-based (proven by execution — I re-based all three and they pass unchanged); C-3 the "SWEPT" sweep missed a live artifact (CMakeLists.txt:1479-1484) because no bare `\$37` pattern was run; C-4 ADR-0025 D6 is falsified and absent from the Amends list; C-5 "AMENDS (never edits)" contradicts this project's twice-stated convention that an amendment is written in the amended document; C-6 the calibration argument that answers "why trust an admittedly adjusted chart" is nowhere in the record, and two descriptions of the figure in the record are factually wrong; C-7 the evidence must live in R0414's own folder. -->

# R0414 — The Grid Anchor Corrective — Gate 2 Architecture Review (attempt 1)

**Model and effort, stated as read, not assumed (rule 14, §7.2).** This review ran on **Opus 5**, the `gate-architecture-review` frontmatter default. The Machine Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24) and does not apply — the active milestone is Custom Chipset. `/home/francesco/projects/Aminds/.claude/settings.json` carries **no model pin** (verified: a `permissions` block and nothing else). `/home/francesco/.claude/settings.json` reads `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — a session-level default the subagent frontmatter overrides for this invocation. No fallback was observed. (Aside, not a finding of this release: `CLAUDE.md`'s closed Machine Timing section asserts the user settings "already force `effortLevel: max` globally"; they currently read `xhigh`.)

**Verdict: PASS WITH CONDITIONS (eleven).** A recommendation for Francesco's approval, not a gate-pass. The corrective's substance is right and I verified it independently rather than inheriting it. The conditions are about the record, the specification, and the amendment mechanics — not about the anchors. Two of them (C-1, C-2) send the release **backward** to Gate 0 and Gate 1 respectively before Gate 3 may open.

---

## 0. What is genuinely new

Gate 0's escalation finding is not re-litigated. What is architecturally new here is narrow and worth naming precisely, because it is not what the ADR's title suggests:

1. **A ratified ADR is being amended on the strength of a primary-source reading that reverses a value three frozen releases were built on.** No prior release has done this. ADR-0018/0019/0020/0021/0023 amended ratified predecessors, but always because a *later decision superseded an earlier one* — never because the earlier decision was found to have transcribed a source it had never opened.
2. **A new structural invariant appears that did not exist before:** the DDF clamp ($18, F-BP9) no longer coincides with the sprite region's start. Sprite 0 ($15, $17) now sits **below** the clamp, so **no DDF program can ever deny sprite 0** — the model gains a structurally undeniable fixed-grid client for the first time. This is the model form of the figure's own caption ("wipe out **most** of the sprites … leaves the audio and disk DMA untouched"). ADR-0030 mentions "sprite 0 untouched" inside the steal arithmetic; it does not state the invariant. See C-8.
3. **Two odd slots ($35, $37) become FREE** — the first odd positions in the whole grid owned by nobody. Everything odd was previously claimed.

Everything else — the parity rule, the counts' arithmetic, the in-order assignments, R0410's fetch pattern, the engines' shapes — is unchanged, and I confirmed that (§4).

---

## 1. The central duty: the figure, re-read from scratch

I did not take the R0413 dossier's reading on trust. I decoded `node02D4.gif` with a decoder I wrote myself, calibrated the axis myself, and extracted cells, region delimiters and printed glyphs by pixel scan.

**Decode.** `GIF87a`, 2400×400, **non-interlaced** (local flags `0x00`), 2-colour GCT `[(0,0,0),(160,160,160)]`. My decoder and the release's `gif2png.py` produce **byte-identical** output (960,000 pixels; 101,409 ink). The release's decoder does not handle the interlace flag; that is harmless *here* because this image is not interlaced, but the archived decoder should say so (C-11).

**Calibration, derived independently.** Tick marks extracted as 2-px columns spanning y=150..158:

| label | tick x | 39 + 20·CCK |
|---|---|---|
| $0 | 39 | 39 ✓ |
| $8 | 199 | 199 ✓ |
| $10 | 359 | 359 ✓ |
| $18 | 519 | 519 ✓ |
| $20 | 679 | 679 ✓ |
| **$28** | **859** | **839 ✗ (+1 CCK)** |
| $30 | 999 | 999 ✓ |
| $38 | 1159 | 1159 ✓ |
| $40 / $48 / $50 / $58 | 1319 / 1479 / 1639 / 1799 | ✓ ✓ ✓ ✓ |

Plus two independent confirmations the dossier does not use:

- The unlabelled leader line at **x=1419** is exactly **$45** under the same map — and the figure's own caption reads *"if data fetch start is $38, data will not be available for display until clock number $45."* The scale is therefore confirmed **beyond $28**, not only up to $27.
- The figure carries **its own scale bar**: the "280 ns" bracket runs between vertical rules at x=79-80 and x=99-100 — **20 px** — and 280 ns is one Amiga colour clock. Twenty pixels per CCK is the figure's own statement, not my fit.

**So the single anomaly is one misdrawn tick at $28**, isolated, contradicted by seven other ticks, one leader, and the scale bar. The cell lattice is *perfectly uniform* at 40 px (2 CCK) from x=19 to x≈1800 — I extracted every cell edge at y=179 and y=219 — so no local stretch exists that could justify the $28 tick. This matters, and the record says something different: R0413's dossier states the calibration is "clean through $27" with "the figure's own 'adjusted chart' footnote applying beyond ~$28". That is wrong twice — the footnote says nothing about $28, and the calibration is clean the whole way. It understates the evidence for exactly the sprite pairs (5, 6, 7) that most need it (C-6).

**The regions, measured.** Region-delimiter bars (y=243..266) sit at x = **19, 179, 299, 459, 1079** → CCK **−1, 7, 13, 21, 52**:

| region arrow | span (CCK) | cells inside |
|---|---|---|
| MEMORY REFRESH DMA TIME | −1 … 7 | four full-height hatched cells at **−1, $01, $03, $05** |
| DISK DMA TIME | 7 … 13 | **$07, $09, $0B** |
| AUDIO DMA TIME | 13 … 21 | **$0D, $0F, $11, $13** |
| SPRITE DMA TIME | 21 … 52 | **$15 … $33**, sixteen cells, arrowhead terminating at $34 |

**The printed numbers, measured and read at 4×.** Glyph centres in the y=226..237 band: 308.5, 349, 388.5, 428.5 → cells $0D, $0F, $11, $13, reading **0 1 2 3**; then 468.5, 549, 628.5, 708.5, 788, 868.5, 948.5, 1028.5 → cells **$15, $19, $1D, $21, $25, $29, $2D, $31**, reading **0 1 2 3 4 5 6 7**. That is *sprite n at $15 + 4n* transcribed, one number per pair, printed under the pair's A slot. **No glyph exists under $35 or $37.**

One precision the record owes (C-10): the figure's legend attributes "decimal numbers **below** the illustration" to *high-resolution cycles*, and there is indeed a second number row below the bar (−2, −1, 1…7, 38…41). The channel/sprite numbers are in a *different* row, inside the bar between the cell bottoms and the bottom rule. The identification is unambiguous (four numbers under four audio cells; eight under eight sprite pairs; the legend's own "2 words / channel"), but a record that upgrades I-9 and I-10 from *interpretation* to *transcription* on the strength of these glyphs must say which row it read and why the legend's sentence does not govern it.

**The three captions, verified verbatim at 3×:**

- $18: *"Hardware stop installed here. Data fetch cannot begin any sooner than cycle $18. This allows the user to wipe out most of the sprites if desired (by defining an extra-wide display) but leaves the audio and disk DMA untouched."* Its arrow descends to x=520 = the $18 tick.
- Wide display: *"Some sprites are unusable if the display starts early due to an extra word(s) associated with a wide display and or horizontal scrolling. In this case, the bit-plane DMA steals the cycles normally allocated to the sprites, as illustrated above."*
- Copper: *"‡ These operations only take slots if the associated operation is being performed. Note: Copper Data Move instruction require 4 slots. Copper Data Wait instruction require 6 slots."* (R0411 corroborated in passing, as F-GC2 claims.)
- And the "#" footnote, verbatim: *"This cycle 0 appears to exclude one of the memory refresh cycles. This is not the case. Actual system hardware demands certain specific values for data fetch start and display start. Therefore this timing chart has been 'adjusted' to match those requirements."*

**Two corrections to the record's description of the refresh block.** ADR-0030 D2 and F-GC1 both say the chart "draws [the fourth refresh] out of frame". It does not. The bar's left edge is x=19 and the fourth refresh cell is drawn **fully, in frame, at CCK −1** (x 19..40, same 22-px width as its three siblings), immediately left of the $0 tick. That is what the footnote apologises for. The distinction is not cosmetic: "out of frame" implies the figure is silent, whereas the figure is *specific and disclaimed*, which is what makes CC-24's "unplaced" the right call rather than a shrug.

---

## 2. The counter-hypothesis, taken seriously

Can the frozen anchors ($09-$0D disk, $11-$17 audio, $19-$37 sprite) be reconciled with this figure under **any** alternative reading? No, and for six independent reasons:

1. **Not by any uniform shift.** The frozen grid is off by **−2 for disk but −4 for audio and sprites**. It is not a translation of the figure at all: it inserts a one-slot gap at $0F that the figure's delimiters (disk ends at 13, audio begins at 13) exclude. No calibration error, however large, produces a non-uniform map.
2. **Not by "cells sit right of their tick."** That reading puts every cell on an **even** CCK, contradicting the parity rule the model, R0410/0411/0412 and node012B's own text all hold ("The 68000 uses only the even-numbered memory access cycles").
3. **Not by an off-by-one axis reading.** Shifting the origin by ±1 CCK breaks parity; shifting by ±2 contradicts seven ticks, the $45 leader, and the 280-ns scale bar.
4. **Not via the "adjusted chart" footnote — and here is the argument the record is missing.** The chart's admitted adjustment cannot have shifted the drawn cells relative to the true cycle numbers, because the figure pins itself twice on **hardware-even** values: DDFSTRT's leftmost limit $18 is drawn at a cell boundary that is even under this calibration, and the standard fetch start $38 likewise ("Data fetch start can only be specified at even clocks"). Under a ±1 shift both would become odd, which the hardware forbids. The drawn axis therefore **is** the true axis, and the only casualty of the adjustment is the fourth refresh cell landing at −1. This is the load-bearing argument of the entire corrective and it appears in neither ADR-0030 nor either research record.
5. **The $18 caption discriminates directly.** Under the frozen map a $18 window reaches all eight sprites and "most" would be false. Under the figure's map sprite 0 is untouchable and "most" is exactly 7 of 8.
6. **The figure's own "−2" wide-display fetch block covers $34-$37**, drawn as bitplane DMA (640-mode black) in the steal illustration. Those cells cannot simultaneously be sprite 7's pair. This is a *positive* exclusion the record does not use, and it also positively excludes $35/$37 from being the unplaced fourth refresh slot — a useful narrowing of CC-24 that costs nothing to state.

**The frozen anchors are unreconcilable. The corrective's reading is right.**

---

## 3. F-GC3, re-derived mechanically

I re-implemented the frozen rules from `/home/francesco/projects/Aminds/src/machine/am_chipset.c` — `k_bpl_cell_plane_lores = {0,4,6,2,0,3,5,1}`, `k_bpl_cell_plane_hires = {4,2,3,1}`, `bpl_ddf_window`'s mask/clamp/unit arithmetic — and ran it against the new pair map for BPU 1..6 in both modes at DDFSTRT $30 and $18.

**Every row of F-GC3 reproduces exactly.** Lores $30: BPU1 no sprite slot ($37 free), BPU2 → 7B ($33), BPU3 → unchanged ($35 free), BPU4 → 7 full ($31); sprite 6 ($2D/$2F) untouched **at every depth including BPU 5 and 6**, whose planes land on even cells $32/$36. Lores $18: BPU1 → 2B, 4B, 6B ($1F, $27, $2F); BPU2 → B slots of 1-7; BPU3 → 2, 4, 6 full; BPU4 → 1-7 full with sprite 0 untouched. Hires $30: BPU1 → 7B, BPU≥2 → 7 full. Hires $18: BPU1 → B slots of 1-7, BPU≥2 → 1-7 full. Sprite 0 is untouched in every row of every case, at every depth, because the clamp guarantees `start ≥ $18 > $17`.

Two consequences the ADR should carry and does not:

- **node0089 becomes exact but not unqualified.** ADR-0028 D5 says plane 1's cell "$37 hits sprite 7 at EVERY depth (node0089's sentence, true unqualified)". Under the corrected map the sentence is **vacuous at BPU 1** and exact from BPU≥2. F-GC3 says this correctly; ADR-0030 D3 says "exact and exhaustive" without the qualifier. Small, but this is the release that exists because a qualifier was dropped once already.
- **The twelve-row steal table changes shape, not just values.** Lores $30 BPU 2 and BPU 3 now assert the *same* set ({$33}), and lores $30 BPU 1 asserts the empty set. Two rows become duplicates and one becomes a negative assertion. "Recompute to F-GC3" does not tell Gate 3 that.

---

## 4. The structural claim, verified by execution rather than by argument

The "no CPU- or Copper-visible change" claim is true, and I checked it two ways.

**Statically.** `am_chipset_slot_class` has **no production consumer at all** — the only callers in the repository are the two test suites. The bus (`am_bus.c:87`, `:334`) and the Copper (`am_chipset.c:1853`) consult `AM_SLOT_CPU_ELIGIBLE` (pure parity) and `bpl_claimed`, never the class. Every slot that moves is odd: $07 (REFRESH→DISK), $0D (DISK→AUDIO), $15/$17 (AUDIO→SPRITE), $35/$37 (SPRITE→FREE), plus the two gained by disk and audio. No even position changes class.

**Empirically.** I copied `CMakeLists.txt`, `src/`, `include/`, `tests/`, `tools/` to a scratch tree (no repository file was touched), built fourteen machine-level suites at baseline, applied only S-1 and S-3 (the grid function's bounds and the two `spr_slot_owner` constants), rebuilt and diffed every suite's stdout:

```
test_agnus_skeleton     IDENTICAL      test_machine_timed_bus      IDENTICAL
test_bitplane_dma       IDENTICAL      test_machine_interrupts     IDENTICAL
test_bus_trace          IDENTICAL      test_esync_access           IDENTICAL
test_copper             IDENTICAL      test_machine_cia            IDENTICAL
test_memory_map         IDENTICAL      test_timing_master_clock    IDENTICAL
test_machine_boundary_poll IDENTICAL   test_cpu_timing_access_count IDENTICAL
test_chipset_slot_grid  DIFFERS        test_sprite_dma             DIFFERS
```

Twelve suites byte-identical, including the Copper, the bitplane engine, the bus trace and 1,512 CPU access-count checks. S-5's expectation is substantiated in advance.

**Then I sized the repair.** With *only* the suite's two macros re-anchored ($19→$15, $1B→$17), `test_sprite_dma` drops from 20 failures to exactly **20 assertions**, of which: 1 wording ("$18-$37 exhaustive"), 12 steal rows, 1 planes-5/6 corollary, and **6 that are not row data at all** — the flagship half-theft (3), the fully-denied channel (1), the disclosed corner (2). Those six are demonstrations that pick a (channel, DDF, BPU) coordinate at which a phenomenon exists, and under the corrected map three of those coordinates no longer exhibit the phenomenon:

- flagship half-theft: lores $30 **BPU 1** now steals nothing;
- fully-denied channel: **sprite 0** at lores $18 BPU 4 is now structurally undeniable;
- disclosed corner: lores $30 **BPU 1** no longer denies sprite 7's control fetch.

**I re-based all three and every one of the six assertions passes with its expected numbers unchanged** — flagship → BPU 2 (still `spr_pt[7] == STRUCT1 + 16`, still "8 of the structure's 14 words"); fully-denied → channel 1 (still `STRUCT1 + 4`, still quiet); disclosed corner → BPU 2 (still `STRUCT1 + 408`, still 203 lines / 203 words). Residual failures after that: exactly 14 — the wording, the twelve rows, the corollary. This is the precise Gate 3 target, and it is not in the specification (C-2).

---

## 5. `GATE0_RESEARCH_PROTOCOL.md`, run mechanically against the record

| check | result |
|---|---|
| **A-i** search of the deciding mechanisms' names across the full corpus | **FAIL.** R0414 decides on refresh, disk, audio and sprite **slot placement**. Its record shows no sweep of its own; it inherits R0413's, whose sixteen patterns are audio/disk register names. I ran the missing sweep (`time slot`, `refresh`, `four refresh`, `hardware stop`, `cannot begin any sooner`) over the 745-node cache. It returns **node0042** — Appendix A's strobe summary — which states, in text: *"There are four refresh time slots, and any not used for strobes will leave a null (FF) address on the destination address bus,"* plus *"One of the first three strobe addresses … during the **first** refresh time slot. The fourth strobe … during the **second** refresh time slot of every other line."* This is the only text-layer corroboration of CC-24 in the entire corpus, it is uncited, and R0413's own disposition table marks it "CONSULTED, irrelevant **here**" — true for audio, false for this release. That is precisely the A3 mechanism (relevance inherited from a different subject) reappearing inside the release that exists to record its fifth occurrence. |
| **A-ii** every returned node dispositioned | **PASS by reference, for the figure only.** Evidence-by-reference is legitimate under A-iii's spirit — the crops, the decoder and the sweep are *artifacts*, not assertions, and I re-executed against them. It is not legitimate as a substitute for A-i, above. |
| **A-iii** completeness claims shown, not asserted | **PASS.** "All 19 image-only nodes fetched" is checkable and I checked it: 19 `.pic` nodes in cache, exactly one of which (6-9) is a slot-allocation chart. No other figure bears on the anchors. |
| **A-iv** page count vs text layer | **PASS, and this release *is* A-iv's vindication.** No text node in the corpus contains the $18 caption; the evidence exists only as an image. |
| **A-v** no bare "the sources do not state X" | **PASS with a gap.** CC-24 says the fourth refresh is unplaced without stating what the sources *do* say adjacent to it — which is node0042. Repaired by C-4's sibling condition. |
| **B-i** single-source claims name the independent evidence | **PASS.** The reading is cross-checked against node0089 (a $30 window becomes exactly-and-only sprite 7) and against the model's own frozen fetch pattern. Good practice, correctly recorded. |
| **B-ii / B-iii** why the winner wins; counts are not resolutions | **PASS.** The figure beats axis-label proximity because one is a reading and the other was never a source. Stated plainly. |
| **B-iv** a recorded outlier stays recorded | **PASS.** F-13's parity resolution is untouched and the corrected grid is still all-odd. |

---

## 6. Architectural boundaries, named and checked

- **§7.3 Priority order.** Correctly applied and, unusually, the order actually decides something here: Historical Fidelity (1) forces the correction; Development Convenience (6) — the cost of rewriting two suites and amending a ratified ADR — is properly not the deciding factor. Alternative (A) ("keep the frozen anchors as a disclosed deviation") is rejected on exactly this ground. I concur.
- **§14.2 Layer Responsibility.** Untouched. The grid is chipset-layer data; the sprite formula is engine-local; nothing moves between layers.
- **§14.3 No Leakage.** Untouched, and slightly improved: `am_chipset.h`'s region comments stop asserting a convention (H-M8) that the header had no business owning.
- **§14.4 HAL boundaries.** Not touched at all. No platform, no HAL, no host code is in the blast radius.
- **§15.6 State Ownership.** No new state, no ownership change, no field added or removed. `am_chipset_slot_class` is a pure function of `cck`.
- **§16.2 Component Isolation.** Confirmed by the empirical diff: twelve suites unchanged. The only cross-component coupling exercised is the pre-existing `bpl_claimed` → `spr_tick` denial, whose *values* change and whose *shape* does not.
- **§16.3 No Hidden Coupling.** This is the one boundary worth a remark. ADR-0030 Alternative (B) is rejected with "one table, one truth". That is generous: there are **two** spellings of the map — the grid function and `spr_slot_owner`'s closed form — joined only by a test assertion. F-GC4 is right that this guard is blind to a common-mode error, and the ADR should say so where it claims the opposite. I am **not** recommending a shared anchor constant: it would not have caught this error either (both spellings would have shared the wrong constant), and §6.5 argues against it inside a corrective. But the ADR's own sentence should be accurate.
- **§18.3 Agnus Bus Arbitration and DMA Slot Model.** The Manifest requires the architecture to model "DMA slot allocation … display and audio DMA requirements" deterministically. The corrective moves the model closer to the historical allocation and changes nothing about the arbitration mechanism. Compliant.
- **Roadmap scope.** Inside Custom Chipset (Roadmap §9), OCS/A500 only, no ECS/AGA surface touched. Compliant.

---

## 7. Does this need an ADR, and is ADR-0030 it?

**Yes, it needs one, and "no new ADR" would have been indefensible here.** Three independent grounds: (i) it amends a ratified decision (ADR-0028 D2/D5), and this project has never done that without an ADR; (ii) it retires a numbered convention (H-M8) and creates a new one (CC-24); (iii) it changes a value three frozen releases were built on, so a future reader meeting `$15 + 4n` in the code needs a document that explains why the frozen releases say `$19 + 4n`. ADR-0030 satisfies §7.5's five required elements — problem, alternatives actually considered (A/B/C, all real), chosen solution, consequences, future implications.

Where it falls short of §7.5's *independence* requirement ("understandable independently from the original author") is evidence: at 6.2 KB it is the most consequential ADR of the milestone and the shortest, and the reasoning that makes its central value defensible — the calibration, the even-parity argument against the "adjusted chart" objection, the three converging measurements — lives nowhere in it, and only partially and partly-wrongly in another release's research record. C-6 and C-7 address this.

---

## 8. Findings

**F-1 — BLOCKER (Gate 0). There is no Release Document.** `/home/francesco/projects/Aminds/releases/R0414_Grid_Anchor_Corrective/` contains `docs/` and `specs/` and nothing else. Every other release in 416 folders has one. Manifest §5.2 requires it ("A release must contain: release definition document; …"); §11.1 places it **second** in the authority order, above the specifications this Gate is reviewing — so the authority chain currently has a hole at the level where scope, exclusions and constraints are fixed (§5.3). Concretely missing with it: the Gate 0 dependency analysis and the Gate Model Policy decision that rule 10 requires be recorded there; the statement that R0414 integrates and freezes **before** the lower-numbered R0413 (permissible — R0413 has integrated nothing — but a deliberate departure from ID order that must be written down under rule 4); and the "what will not be implemented" clause, which here should say explicitly that R0410's bitplane pattern and R0411's Copper parity are **not** reopened. **Repair:** write `R0414_Grid_Anchor_Corrective.md` in the house shape before Gate 3 opens.

**F-2 — BLOCKER (Gate 1). The specification does not name three demonstrations that must be re-based, and Gate 3 would have to design them.** S-4 says "group-7 steal rows → F-GC3". Group 7 also contains three demonstrations whose *coordinates*, not whose values, are invalidated (§4). The spec's own rule is "Where this names a value, do not re-derive it" — leaving three (channel, DDF, BPU) choices plus their expected pointer arithmetic to Gate 3 is precisely the shape of failure this release exists to correct. **Repair, verified by execution and offered as the value the spec should name:** flagship half-theft → lores $30 **BPU 2** ($33 = sprite 7 slot B only; `spr_pt[7] == STRUCT1 + 16` unchanged); fully-denied channel → **sprite 1** at lores $18 BPU 4 (`spr_pt[1] == STRUCT1 + 4` unchanged); disclosed corner → **BPU 2** (`spr_pt[7] == STRUCT1 + 408`, 203 lines / 203 words unchanged). All six assertions pass with those three edits and no other change. The spec should also state that the twelve-row table's shape changes (lores $30 BPU 2 and BPU 3 become identical; BPU 1 becomes an empty/negative row).

**F-3 — MAJOR. The sweep that was offered as the cure for A3 has a hole, and it cost a live artifact.** `grid_erratum_sweep.txt` runs 27 patterns; **not one of them is a bare `\$37`, `\$35`, `\$19` or `\$0D`** — only bounded forms (`\$19-\$37`, `\$35/\$37`, `0x37u`). `/home/francesco/projects/Aminds/CMakeLists.txt:1479-1484` therefore never appeared, and it says:

> `# ... the flagship half-denied one (lores $30, BPU 1, $37 only) whose one-word` / `# shear is priced exactly: 8 of the structure's 14 words.`

That is false under the corrective, in a live, non-frozen, normative file that describes the very suite being rewritten. It is not in ADR-0030's Consequences, not in the S-1…S-6 list, and not in the dossier's 33-file disposition. **Repair:** re-run the sweep with bare single-anchor patterns, re-disposition, and add `CMakeLists.txt` to the blast radius. I ran that sweep across all live artifacts (`src/`, `include/`, `tests/`, `tools/`, `docs/adr/`, `docs/guides/`, `CMakeLists.txt`, the state file, R0413's and R0414's folders) and `CMakeLists.txt` is the **only** further live artifact affected — but the record's "33 files, SWEPT not enumerated" claim must be corrected, because its being *shown* is the whole point.

**F-4 — MAJOR. ADR-0025 D6 is falsified and is not in the Amends list.** It reads: *"What is CHECKED: refresh/audio/sprite positions (count-plus-parity per R0395's record). What is CONVENTION: the disk region's exact positions ($09/$0B/$0D — H-M8, still open)."* Both halves fail. The disk positions are $07/$09/$0B and H-M8 retires; and the first half was **wrong when written**, not merely superseded — count-plus-parity settled counts, never anchors, which is F-GC5's own thesis. The dossier dispositions ADR-0025 as "frozen-historical … true when written". That is the correct treatment for a citation of a then-open hypothesis; it is not the correct treatment for a claim that positions were *checked* when they were not. **Repair:** name ADR-0025 D6 in ADR-0030's amends, alongside ADR-0028.

**F-5 — MAJOR. "AMENDS (never edits)" contradicts this project's own twice-stated convention.** D4 says frozen artifacts are never touched and "this ADR's erratum section is the pointer". For frozen *release* artifacts (§11.2) that is right. For **ADRs** it is backwards. ADR-0013's own note states it: *"This is recorded in ADR-0013 rather than only in ADR-0020 because this project's convention is that an amendment is written in the amended document, and because a ratified decision naming a deleted symbol would otherwise read as false."* ADR-0020's header repeats it. The mechanism is visible in ADR-0007 (`Status: Accepted — AMENDED by ADR-0018`), ADR-0009 (a block quote at the amended paragraph), ADR-0018 (same). ADR-0028 D2 currently reads `$19 + 4n … sprite 7 at ($35,$37)` and ADR-0028 D5 currently reads `plane 1's cell $37 hits sprite 7 at EVERY depth` and `the hardware clamp $18 is exactly the sprite region's start` — three false sentences in a RATIFIED document that, under D4 as written, would carry no marker at all. **Repair:** annotate ADR-0028 (status line + notes at **D2 and D5**, D5 named explicitly rather than folded into "steal-table consequences") and ADR-0025 D6, in the established block-quote form. This is annotation, not rewriting, and it is what the convention requires.

**F-6 — MAJOR. The argument that makes the reading defensible is not written down, and two descriptions of the figure are wrong.** (a) The "adjusted chart" objection — *why trust the drawn positions of a chart the manual itself says was shifted?* — is answered only by the even-parity pinning of $18 and $38 (§2.4). It appears nowhere. (b) R0413's dossier says the calibration is clean "through $27" with the adjustment applying beyond; it is clean through $58, with one misdrawn tick at $28, and saying otherwise weakens exactly the sprite pairs 5-7. (c) ADR-0030 D2 and F-GC1 say the fourth refresh is drawn "out of frame"; it is drawn in frame at CCK −1. **Repair:** carry the calibration argument, the tick table, the 280-ns scale bar and the $45 leader into R0414's own research record, and fix (b) and (c).

**F-7 — MAJOR. R0414's evidence lives in another, unfrozen release's folder.** Everything decisive — the crops, the decoder, the sweep — is under `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/evidence/`. R0413 is paused mid-Gate-2 and its scope may yet change. Manifest §5.2 requires *each* release to carry its validation evidence, and §11.2 makes frozen release documentation the source of truth. A corrective whose entire justification is one image reading must archive that reading in its own folder. **Repair:** copy `fig6_9_*.png`, `gif2png.py`, the sweep and fresh crops of the four measurements (delimiters, the digit row, the $28 tick, the 280-ns bracket) into `releases/R0414_Grid_Anchor_Corrective/docs/evidence/`, and keep the R0413 pointer as provenance.

**F-8 — MODERATE. CC-24 is under-sourced and under-triggered.** It rests on the figure's footnote alone. node0042 states four refresh time slots in text, gives them an ordinal structure, and names what rides them (STREQU/STRHOR/STRLONG/STRVBL strobes, with STRLONG on the *second* slot of long lines). Two improvements follow at no cost: cite it, and give CC-24 a real trigger — **modelling the Agnus strobe registers** (an inevitability of the Denise/beam work), not only "a source placing it, or the blitter-era slot-request work". The figure additionally *excludes* $35/$37 from being the fourth refresh, because the "−2" wide-display fetch block covers $34-$37 and is drawn as bitplane DMA. Say so: an unplaced slot with two positions positively excluded is a better disclosure than an unplaced slot.

**F-9 — MODERATE. Two live-register items need rewriting, not just re-pointing.** SRC-1's row (`CUSTOM_CHIPSET_MILESTONE_STATE.md:260`) states a derivation that is now false ("node0089's 'sprite 7' true at EVERY depth (plane 1's cell is $37), BPU≥2 adds sprite 6"); D4 says SRC-1's residual "discharges", which does not repair the sentence. The milestone narrative at line 25 ("the odd $19-$37 pairs") and lines 172-179 are prose, not rows, and D4's "R0412's rows re-point" does not reach them.

**F-10 — MINOR. Two classifications need their epistemic label.** `$35/$37 FREE` is an *inference* from where the SPRITE arrow terminates (plus the "−2" corroboration), not a transcription — this project labels that distinction everywhere else. And the channel/sprite numbers should be recorded as read from the *in-bar* row, distinguished from the below-bar hires-cycle row the legend describes (§1).

**F-11 — MINOR. Three small precision items.** (i) The archived `gif2png.py` silently ignores the GIF interlace flag; harmless for this image, but the archived decoder should assert on it, since it is now the project's standard tool. (ii) The suite's count assertion moves 27 → 26 and its message ("the counts Figure 6-9 states") stops being true — the figure states four refresh cells; the model now names three. Say *why* in the message, or the next reader files an erratum against the erratum. (iii) node0089's exactness is "from BPU≥2, vacuous at BPU 1" — F-GC3 has the qualifier, ADR-0030 D3 drops it.

**On the Gate 3 model decision (asked explicitly).** The non-escalation is **sound as reasoned**: rule 13's trigger is "genuinely new architecture or new CPU state", and this release introduces neither — no new state, no new component, no new relationship. Rule 11's default therefore applies. But it is sound *conditionally on F-2 being repaired*: if the specification names the three re-based coordinates and the recomputed rows, Gate 3 is a transcription and Sonnet is right; if it does not, Gate 3 would be making design choices about what the suite demonstrates, on the default model, in a release whose subject is a value nobody checked — and R0412's own Gate 2 attempt 1 failed on a question in this exact neighbourhood (F-2(c), the persistently denied slot B). Make the spec complete and the decision holds. Separately, this Gate 2 running on the escalation subagent while rule 13's trigger is unmet is a deviation in the safe direction, correctly motivated in ADR-0030's Consequences ("amends a ratified ADR"), and should be recorded as such in the Release Document that F-1 asks for.

---

## 9. Conditions

**Before Gate 3 opens (the release steps backward for these two):**

1. **C-1 (F-1).** Write `releases/R0414_Grid_Anchor_Corrective/R0414_Grid_Anchor_Corrective.md`: scope, explicit non-scope (R0410's pattern and R0411's parity are not reopened), the Gate 0 dependency analysis, the Gate Model Policy decision under rule 10, the freeze-before-R0413 ordering note, and the Gate history.
2. **C-2 (F-2).** Extend S-4 to name the three re-based demonstrations with their coordinates and expected values, and to state the twelve-row table's changed shape. The three coordinates verified in this review may be adopted as named values.

**Before freeze:**

3. **C-3 (F-3).** Re-run the blast-radius sweep with bare single-anchor patterns; add `CMakeLists.txt:1479-1484` to S-1…S-6 and to ADR-0030's Consequences; correct the file count.
4. **C-4 (F-4).** Add ADR-0025 D6 to the amends, naming both falsified halves.
5. **C-5 (F-5).** Replace D4's "never edits" with the project's actual convention: frozen *release* artifacts are never touched (§11.2); *ADRs* receive an in-place `AMENDED by ADR-0030` annotation. Apply it to ADR-0028 (status line, D2 **and D5**) and ADR-0025 (D6).
6. **C-6 (F-6).** Carry the calibration argument into R0414's own research record — the tick table, the 280-ns scale bar, the $45 leader, and above all the even-parity argument that answers the "adjusted chart" objection. Correct "clean through $27" and "out of frame".
7. **C-7 (F-7).** Archive the evidence under `releases/R0414_Grid_Anchor_Corrective/docs/evidence/`.
8. **C-8 (§0.2).** State the new invariant in ADR-0030 and in the amended ADR-0028 D5 corollary: *the $18 clamp sits inside the sprite region, so refresh, disk, audio **and sprite 0** are structurally beyond any DDF program's reach* — the model form of the caption's "most of the sprites".
9. **C-9 (F-8).** Cite node0042 for CC-24, give CC-24 the strobe-modelling trigger, and record that the figure positively excludes $35/$37 from being the fourth refresh.
10. **C-10 (F-9, F-10).** Rewrite SRC-1's row text (not merely discharge it); include the state file's narrative lines 25 and 172-179; label `$35/$37 FREE` as an inference and name which number row the channel/sprite digits were read from.
11. **C-11 (F-11, §16.3).** The three precision items, plus: correct ADR-0030 Alternative (B)'s "one table, one truth" to acknowledge the two spellings joined by a test — which is F-GC4's own finding and should not be contradicted two paragraphs away.

---

## 10. Verdict

**PASS WITH CONDITIONS (eleven).** The corrected anchors are right: I re-derived the calibration, measured the cells, delimiters and printed numbers myself, verified the three captions verbatim, killed the counter-hypothesis six ways, reproduced every row of F-GC3 mechanically from the frozen fetch rules, and demonstrated by build-and-diff that twelve unrelated suites are byte-identical under the change. Historical Fidelity is served and nothing architectural is disturbed.

What is not yet right is the record around the decision: a release document that does not exist, a specification that leaves three design choices to Gate 3, a sweep whose one gap swallowed a live file, an amendment mechanism that contradicts this project's own written convention, and — most important for a corrective whose lesson is "cite the figure as read" — an ADR that does not carry the argument for why its own reading of an admittedly adjusted chart can be trusted.

This is a recommendation for Francesco's approval, not a completed gate-pass. Final authority over architecture and release approval is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

**Archive path:** `releases/R0414_Grid_Anchor_Corrective/docs/gate2_review_attempt1.md`

---

Absolute paths of the artifacts this review is about and the ones it touched (read-only; no repository file was modified):

- `/home/francesco/projects/Aminds/docs/adr/0030-grid-anchor-corrective.md`
- `/home/francesco/projects/Aminds/releases/R0414_Grid_Anchor_Corrective/specs/grid_anchor_corrective.md`
- `/home/francesco/projects/Aminds/releases/R0414_Grid_Anchor_Corrective/docs/research_grid_anchor_corrective.md`
- `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/research_audio_dma_ground_truth.md` (ERRATUM CANDIDATE + sweep sections)
- `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/evidence/` (`fig6_9_full.png`, `fig6_9_zoneA.png`, `fig6_9_zoneB.png`, `gif2png.py`, `grid_erratum_sweep.txt`)
- `/home/francesco/projects/Aminds/docs/adr/0025-agnus-skeleton.md` (D6 — falsified, F-4), `/home/francesco/projects/Aminds/docs/adr/0028-sprite-dma.md` (D2, D5 — amends, F-5)
- `/home/francesco/projects/Aminds/CMakeLists.txt` lines 1479-1484 (the missed live artifact, F-3)
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`, `/home/francesco/projects/Aminds/tests/machine/test_chipset_slot_grid.c`, `/home/francesco/projects/Aminds/tests/machine/test_sprite_dma.c`
- My working artifacts (scratch, not repository): `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2rev/` — independent decoder `mydec.py`, crop tool `crop.py`, steal re-derivation `steal.py`, the measurement crops, and the patched build tree with the baseline/after suite outputs.