<!-- R0413 Gate 2, attempt 2 - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Four blockers: B-1 the 010->011 attach interrupt carries a negation the figure does not print (proven three ways); B-2 the specified machine cannot leave state 101 - the second data word's request is undecided (node00F2's own pipeline sentence names it); B-3/B-4 attempt-1 repairs surviving un-applied in the two acceptance items that become the tests. Plus M-1..M-6, m-1..m-6. F-1/F-2/F-4/F-7/F-8/F-11..F-15 all verified genuinely repaired. Applied as rev 3. -->

# R0413 — Audio DMA — Gate 2 Architecture Review (attempt 2)

**Model:** Opus 5, via the `gate-architecture-review` frontmatter default. The Machine Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24) and does not apply — R0413 is a Custom Chipset milestone release. `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin** (verified by reading it). The user-level `~/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"`; the subagent frontmatter takes precedence over the session model, which is why this ran on Opus. Gate Model Policy rule 13 is satisfied. **No fallback was observed.**

**Verdict: FAIL.** A recommendation to Francesco, not a gate-pass. Four blockers. Two are survivals of attempt 1's own blockers into the lines that become the acceptance suite; two are new, found in the places attempt 1 did not reach.

**No repository file was modified by this review** (`git status --porcelain` empty at exit).

---

## 0. What is genuinely new — unchanged, not re-litigated

Attempt 1's §0 stands: a third engine class (per-channel state machines clocked at CCK, driven by internal counters, consuming a fixed odd slot), the first engine that both writes and reads `intreq`, and a register-to-register dataflow between two instances of one component. Attempt 1's §3 "verified correct" list and R0414's ratified grid anchors are treated as settled.

---

## 1. What I verified as genuinely repaired

Executed, not read off the documents. These are real and should not be reopened.

| repair | evidence |
|---|---|
| **F-1 in ADR-0029 D2** | Proven three independent ways. Contrast-stretched de-rotation at −31°/12× (`f1_bar_cmp.png`) shows the bar unmistakably over line 2's `AUDxON` and clean paper over `napnav`. Raw undistorted crop x882–960/y500–568 at 9× (`raw_011_010_audxon.png`) shows the same. Numerical column scan: over `napnav` a clean gap at v 16.5–21 (min 209–240, darkfrac **0.00**); over `AUDxON` continuous ink v 10.5–24 with no gap at all. The table's `AUDxIR if (napnav·/AUDxON)` is correct. |
| **F-2's literal exit** | `exit_ctx.png` (x330–480/y625–790, 6×) shows the grand negation bar opening above `(AUDxON` and the inner bar over `AUDxIP`. The operator glyph at (430–434, 738–742) is the same size and shape as the continue arc's at (830–834, 666–670), and both are visibly larger than the reference `·` after `perfin` at (374–378, 679–682). `perfin·/(AUDxON + /AUDxIP)` with the De Morgan step is honest. |
| **F-7 ADR-0008** | D8's disposition (trigger not fired, re-pointed to the bare-metal audio-output release, paired with SRC-4) matches `CUSTOM_CHIPSET_MILESTONE_STATE.md:176-182, 309`. The §25 ratification is correctly kept separate and suspended. |
| **F-8 (a)(b)(c)** | All three verified verbatim: node00E5 steps a–d and node00E4's "immediately after"; node016B's "has been accessed" vs node00F2's "just as the last word … starts its output"; node00DD's "counts down to 0" vs the glossary's "perfin — Period counter finished (value = 1)", tiebroken by node00DE's own `3,579,545 / 28,867 = 124`. Winners named, bridges stated. |
| **F-11** | The sq2-0 codes are arithmetically right (000/001/010/011/101 = 0/1/2/3/5), 4/6/7 genuinely unreachable, IDLE=0 coherent with CC-23 and with the all-reset-0 convention the memset relies on. |
| **F-12 / Alternative E** | The figure's NOTE reads *"Except for this case, dmasen is true only when LENFIN=1. Also, AUDxDSR=AUDxDR·dmasen"*, with its dashed leader landing on the 000→001 bracket (`arc_000_001.png`). Alternative E's rejection is exact. |
| **F-13** | node0012 verbatim: bit 11 = `UARTBRK` "Forces a UART break (clears TXD)". Serial, not disk. 14-13/12/10/9/8 are all disk. Correct. |
| **F-14** | `AM_CHIPSET_BPL_PT_MASK ((uint32_t)0x0007FFFEu)` at `include/aminds/am_chipset.h:464`, already reused by the Copper (`am_chipset.c:1115`) and sprites (`:2201`). Reuse is precedent, not novelty. |
| **F-15** | `tests/machine/test_agnus_skeleton.c:837` writes `0x8000u \| 0x07FFu` = **$87FF**; line **848** is `bus_read16(&m, REG_INTREQR) == VERTB_BIT` — an exact equality that will break. `test_sprite_dma.c:2012` writes `0xFFFFu` and its `quiet` predicate covers only `spr_*`, so it survives while its comment stops being true. Both claims correct. |
| **F-AU13** | All 19 `Hard_Pics` nodes are fetched (`ahrm_pics/` holds 20 files). I decoded node02DA independently: it is Figure 5-3, the eight-point sine with 127/−127 marked, exactly as the record describes. Not fabricated. |
| **Gate 0 protocol** | I re-ran all sixteen A-i patterns over the 745 nodes: **all sixteen reproduce**, `AUD.{0,2}DAT` = 7, union = **209**. I extracted the disposition table and diffed it: `comm -23` empty, `comm -13` empty — **exact 209/209**. node0042 is the STREQU/STRHOR strobe node, matched on the "Paula" chip column; its disposition is correct. |
| **D6 / DDF** | `AM_CHIPSET_DDF_MIN 0x0018` (`am_chipset.c:1292`), clamped **upward** at `:1410-1411`. $13 < $18 holds structurally. |
| **D7 vs ADR-0023 D3** | D3's own words are *"Derived eagerly at two deterministic points: inside `am_chipset_tick` (after the CIA streams and Decision 5's edge sampling) and at the end of any INTENA/INTREQ write."* Placing `aud_tick` before the `{...}` block that ends in `if (changed) derive_ipl(chipset);` (`am_chipset.c:2364`) adds an input, not a point. **"Survives unamended" is correct**, and the `changed` mechanism — generalised by R0409 from one input to three — takes a fourth cleanly. This is the right decision and the right reason. |
| **D7's IN direction** | Verified end to end. `enter_one_cck` (`am_bus.c:38-46`) runs `am_chipset_tick` *before* the grant, and the nominal-cycle branch comments "the caller performs its own transfer immediately, at this CCK". `cop_tick` runs *after* the derive block. So both a Copper `MOVE` into INTREQ and a CPU write land after `aud_tick`'s read point: **N+1 is correct**. |
| **Grid anchors** | `$0D+2x` throughout ADR-0029 and the research record; `am_chipset.c:100` reads `$0D $0F $11 $13, channels 0-3 - the printed numbers`. One survival only — see B-4. |
| **Scope** | Roadmap "Custom Chipset" lists Paula explicitly. Within the active milestone. |

---

## 2. Blockers

### B-1 — BLOCKER. The 010→011 arc carries a negation the figure does not print

ADR-0029 D2, row `010→011`, last action: **`AUDxIR if (AUDxAP·/AUDxON)`**. The research record's F-AU5 says the same.

The figure prints **`AUDxIR if (AUDxAP & AUDxON)`** — `AUDxON` is **not** overlined.

Proven three ways, all in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2b/`:

1. **De-rotated read** (`br_lower.png`, −52.5°, 16×, contrast-stretched): `& AUDxON)` with clean paper in the whole inter-line gap.
2. **Raw undistorted crop** (`raw_010_011_audxon.png`, x1050–1128 / y628–696, 9×, stretched) beside the identically-treated control (`raw_011_010_audxon.png`, the 011→010 pair). The control shows a long straight stroke between the two `AUDxON` words; the test shows nothing there.
3. **Numerical scan.** Over the 010→011 lower `AUDxON`, the band v 6.5–10.0 has min brightness **198–240** and `darkfrac = 0.00` across the full word — four v-units of pure paper. The barred control has *no* gap at all. A drift-proof per-column ink-run scan found no second band above the glyphs anywhere in u 24–62.

I also confirmed the same cluster's upper line reads `AUDxIR if intreq2 occurred & AUDxON & AUDxAP`, un-negated (`br_bar.png`, `br_full.png`).

**Why this is a blocker and not a correction to wave through.** The structural analogy with 011→010 (`napnav`/`/AUDxON` = the manual-mode per-word interrupt) argues *for* the negation, and node00F2's prose describes the DMA-mode interrupt as the `intreq2` block-done one. So the ADR's reading may well be what the hardware does. **That is exactly why it must not be written as a transcription.** This is F-2's lesson repeating in the one arc attempt 1 never checked: the answer may be right, the stated provenance is false, and a future reader who opens the figure will find the record wrong about its own source.

**Repair.** Transcribe the arc literally as `AUDxIR if (AUDxAP · AUDxON)`. Open a numbered B-ii divergence: the literal print against (i) the 011→010 arc's own symmetry and (ii) node00F2's "In attach period, a set of requests occurs on the 010→011 transition" plus "Interrupts are generated on every word transition (011→010)". Name the winner and say why. If the decision is to model `/AUDxON`, that is a *departure from the figure*, and §7.2 requires it to be written down as one.

### B-2 — BLOCKER. The specified machine cannot leave state 101

The figure raises `AUDxDR` on exactly four arcs: 000→001, 101→010 (`if napnav`), 011→010 (`if AUDxON·napnav`), 010→011 (`if AUDxAP·AUDxON`). I verified the 001→101 bracket directly (`arc_001_101_full.png`, x595–790 / y400–450, 7×): it reads `[AUDxIR, lencount if /lenfin]` and contains **no `AUDxDR`**.

ADR-0029 D3 specifies: *"a pending `aud_dr` is SERVED at the channel's own slot … then `am_memory_storage_read16(aud_ptr)` → the AUDxDAT-arrival event, `aud_ptr += 2` masked, **flags cleared**."*

Trace it. 000→001 raises one `aud_dr`. At the channel's slot, word 1 is fetched and `aud_dr` is cleared. The arrival drives 001→101 (the pipelining discard). State 101 waits on `(AUDxON · AUDxDAT)` — a second arrival. **Nothing has requested a second word.** The channel sits in 101 forever and DMA mode never reaches the main loop.

The source names the missing piece: *"Because of pipelining in Agnus, the first data word must be thrown away. State 101 is entered as soon as this word arrives; **a request for the next data word has already gone out**"* (node00F2). That behaviour lives in Agnus, outside the state machine, and the model must decide how to represent it — a second request implied by the first, a request line held rather than pulsed, or an explicit pre-fetch rule.

The design's own §5 item 3 circles this and declines to land it: *"block of length N costs N+1 fetches on the first pass? — NO: derive the exact cadence from the machine in the spec, assert what it derives"*. There is no spec (see M-6), so the derivation is nowhere.

**Repair.** Decide the second request as a numbered ADR decision, sourced to node00F2's sentence, and state the resulting first-pass fetch cadence explicitly so acceptance item 3 has something to assert. This is architecture, not implementation: it is the one place where Agnus's pipeline crosses into Paula's state machine, and it is the release's second genuinely new component relationship.

### B-3 — BLOCKER. F-1's inversion survives in the line that becomes the test

`releases/R0413_Audio_DMA/docs/audio_dma_design.md:102`, acceptance item 7:

> per-WORD interrupts (011→010 with **/napnav**·/ON per the arcs)

This is the identical line attempt 1's F-1 named as the propagation site. Line 50 was corrected; line 102 was not. The suite would still be written to assert the inverted condition — the precise failure F-1 was raised to prevent, and the one that would then be frozen as a passing test.

**Repair.** `napnav·/ON`. And sweep every other acceptance item against ADR D2's table rather than against the prose around it.

### B-4 — BLOCKER. The pre-R0414 grid anchors survive in acceptance item 2

`audio_dma_design.md:74-75`:

> fetch at the channel's OWN slot (asserted: **$11 for ch0 … $17 for ch3**, against `am_chipset_slot_class`)

Against the ratified grid ($0D+2x, `am_chipset.c:100`), $11 is **channel 2's** slot, $13 is channel 3's, and **$17 is not an audio slot at all** — it is sprite 0's second word (`AM_CHIPSET_SPR_SLOT_FIRST 0x0015u`). This is the R0411 lesson: a corrected anchor that survives in one artifact will be the one that reaches code.

Attempt 1's parenthetical also survives: this cannot be asserted "against `am_chipset_slot_class`", whose signature is `am_chipset_slot_class(uint16_t cck, am_slot_class_t *out_class)` — it returns the class and never the channel.

**Repair.** `$0D` for ch0 … `$13` for ch3; assert the channel identity against the engine's own fetch, not against the class function.

---

## 3. Major and moderate

**M-1 — MAJOR. F-6 is half-repaired; three spellings still disagree about which is normative.** ADR D2 says *"this table, not the research record, is the normative spelling; the record cites it"*. But `audio_dma_design.md:37` still says *"the record is normative"*, and the record cites no ADR table anywhere (`grep ADR-0029` returns one hit, in the Gate 1 hand-off, not a citation of D2). All three of F-6's objections stand: authority (a Gate 0 artifact outside §11.1's chain), fitness (B-1 shows the record still carries an inversion), and the stated goal — one spelling — is still not achieved. **Repair:** delete design:37's clause; add the back-citation to the record's F-AU5 header.

**M-2 — MODERATE. Two entries in the "binding, verified by two independent reads" table are not reads.** (a) The `010→011` cause `(perfin)` is **not printed on the figure** — I traced the whole arc from 010 to 011 (`mid_region.png`, `right_arc_top.png`) and there is no parenthesised cause on it. It is a sound derivation from node00F2's *"Transitions such as 010->011->010 occur whenever the period counter counts down to one"*, but the table's preamble presents everything in it as transcription. (b) The 011→010 arc prints **`pbufld`** bare, not `pbufld1` (`pbufld_011_010.png`, 12×); `pbufld1` is a correct inference from the glossary's pbufld2 definition, but again an inference. **Repair:** mark derived cells as derived. The table is now project law; it should distinguish ink from reasoning on its face.

**M-3 — MODERATE. D7's §16.4 contract is stated for INTREQ only, and one of its supporting clauses is false.** D7 asserts *"`spr_tick`/`cop_tick` never touch audio state."* `cop_tick` reaches `am_chipset_custom_write_offset` at `am_chipset.c:1734`, so a Copper `MOVE` writes AUDxLC/LEN/PER/VOL, **AUDxDAT** — which D5 makes the machine's own entry event — DMACON and ADKCON. R0411 and R0412 each stated the register-write half of their contract in the source ("a Copper MOVE to a fetch register at colour clock N is first seen by the engine at N+1"; "…at their next slot"). R0413 states only the INTREQ half. **Repair:** correct the clause and add the register half, in the same shape the two prior engines used.

**M-4 — MODERATE. `AUDxIP`'s sampling discipline is undecided.** This is the first engine that reads the latch it writes, and the arcs use `AUDxIP` as a cause (`011→010`, `011→000`, `000→010`) while raising `AUDxIR` as an action on the same transitions. Whether `AUDxIP` is sampled once at `aud_tick` entry or read live per channel per arc is not stated anywhere. Nothing in the four channels' current arc set makes them race (each touches only bit 7+x), which is exactly why the answer is cheap — and why leaving it out is No Magic debt on a mechanism the ADR itself calls the release's most novel coupling. **Repair:** one sentence in D7, plus the statement that the four channels' order among themselves is free and why.

**M-5 — MODERATE. The Release Document still asserts the withdrawn F-2 story at the point of statement.** `R0413_Audio_DMA.md:20-21`: *"the one print ambiguity (the 011→000 exit) resolved at 3× magnification on complementarity + prose"*. Attempt 1's F-2 named this exact line for deletion. The withdrawal appears only in the Gate 2 entry further down. The Release Document is authority rank 2 under §11.1; a false provenance in it needs a retraction marker where it is made, not eight lines later.

**M-6 — MODERATE. An unanswered authoring question mark, and no `specs/`.** `audio_dma_design.md:81` carries a live question mark into an artifact meant to be approved and to be "understandable independently from the original author" — the same class F-18 flagged in ADR D1 and which the ADR itself has now cleaned. It also points at "the spec", and `releases/R0413_Audio_DMA/specs/` is **empty**, where R0410, R0411, R0412 and R0414 each carry an implementation spec. The dangling pointer is where B-2 lives.

---

## 4. Minor

- **m-1** — `65,536 counts` and `~65,535 CCK` for one quantity in one ADR sentence (`0029:174-175`). Under F-AU14c's own convention (the value 1 counted as a tick) the interval is 65,536; the tilde number should go, or be reconciled in words.
- **m-2** — The DMACON $87FF write is at `test_agnus_skeleton.c:837`; 836 opens the `CHECK`. Cite the write.
- **m-3** — The record leaves superseded text inline and corrects it afterwards, twice: F-AU5's bracket still literally contains `AUDxIR if (/napnav & /AUDxON)]` before the correction, and the A-i table still prints `AUD.{0,2}DAT` **5** with the fix at the bottom. Both are honest retractions, but a document that states a number twice will eventually be quoted from the wrong half.
- **m-4** — D4 names only 011→010 among the three `pbufld1` sites; 101→010 and 000→010 also load the buffer, so attach-volume also delivers there.
- **m-5** — The record's A-i section still shows only the sixteen original patterns; attempt 1's figure-signal-name sweep (which found no additions) is not recorded. Union unaffected; one line would close it.
- **m-6** — *Incidental, and R0414's rather than R0413's, but live in a file Gate 3 will edit:* `src/machine/am_chipset.c:1932-1939` still says the sprite assignment *"is interpretation I-9, not a reading … Figure 6-9's resolution never showed the individual indices"*, while line 79 of the same file says "sprite pairs 0-7 printed under the sprite cells" and the milestone register records I-9 as **discharged, a transcription**. Worth a one-line correction in some release; ADR-0029 does not depend on it.

---

## 5. Priority order (§7.3) and boundaries

**Historical Fidelity** — still where the release is weakest, but for a different reason than at attempt 1. The two repairs that were *made* (F-1, F-2) are now excellent and independently reproducible. What remains is one un-audited arc carrying a silent negation (B-1) and two derived cells presented as transcription (M-2). The direction of travel is right; the audit was not carried to the last arc.

**Architectural Correctness** — F-4 is genuinely answered and answered well: D7's placement is the right one of the three lawful options attempt 1 named, it keeps ADR-0023 D3 true by construction rather than by argument, and I verified the N+1 claim against the bus rather than against the prose. Against that, B-2 is a correctness hole of a kind attempt 1 did not reach: the machine, as specified, does not run.

**Maintainability** — M-1: the binding table moved to the right place, but the two documents that were supposed to defer to it did not both get the message.

**Reproducibility** — well served and now precisely served: the casualty is named to the line and verified there, the LEN=0 wrap is derived in advance, `machine_state_equal` covers the new state for free.

**Performance / Development Convenience** — not engaged; nothing is traded for either.

| boundary | touched | assessment |
|---|---|---|
| §14.2 Layer Responsibility | yes | engine in the chipset layer, storage read direct, as R0410–R0412. No layer bypassed. |
| §14.3 No Leakage | no | DAC path deliberately stopped at `aud_outbuf`. |
| §14.4 HAL Boundaries | yes, by disposition | ADR-0008's trigger has not fired; D8 records it and re-points it, paired with SRC-4. **Correct and now complete.** |
| §15.6 State Ownership | yes | 13 fields ×4 + `adkcon`; the ADR and design now agree on 13 and on the encoding. Resolved. |
| §16.2 Component Isolation | yes | independently observable through slots, counters, INTREQ and the attach stores; no new interface. |
| §16.3 No Hidden Coupling | yes, **partly handled** | the INTREQ↔engine coupling is now explicit and correctly ordered (D7). The Copper→audio *register* coupling is denied where it exists (M-3), and the Agnus-pipeline→state-machine coupling is unmodelled (B-2). |
| §16.4 Communication Model | yes, **partly handled** | both directions stated for INTREQ, verified correct. Register writes unstated; intra-tick `AUDxIP` sampling unstated (M-4). |

---

## 6. Does this need a new ADR? (§7.5)

**Yes, and ADR-0029 is the right ADR.** The §7.5 bar was cleared at attempt 1 and nothing has narrowed the scope. Revision 2 has closed four of the five decisions attempt 1 said were missing — the derivation route (D7), the attach instant (D4), the state encoding (D1), the thirteenth field (D1/Alt E) — and closed them well.

**No second ADR is required.** ADR-0023 Decision 3 needs no amendment; I verified that against D3's own wording and against the code, and D7's claim is right.

**One decision is still missing, and it is an ADR decision, not an implementation detail:** how the second data word is requested (B-2). It is the point where Agnus's pipeline meets Paula's state machine — a component relationship no prior release has established — and it belongs in ADR-0029 as a numbered decision with node00F2's sentence as its source.

**Gate 3 model:** ADR-0029's "Opus per rule 13" remains correct. Rule 13's third bullet (Fable for one subtle finding) is **not** triggered — B-1 and B-2 are both settled here by direct reading of the figure and the code.

---

## 7. Does anything go backward?

**Gate 0 — reopened, narrowly.** B-1 is a transcription repair plus a B-ii divergence entry. M-2 is a provenance annotation. m-3 and m-5 are record housekeeping. Nothing here needs new primary-source *fetching*: the corpus is source-complete, the sweep reproduces exactly, and the disposition table is a perfect 209/209 — the strongest Gate 0 evidence base this milestone has produced.

**Gate 1 — reopened.** B-2 (a new numbered ADR decision), B-3, B-4, M-1, M-3, M-4, M-6 are ADR/design/acceptance repairs. M-5 is a Release Document repair.

**Gate 2 can be re-attempted as soon as those land.** The re-attempt should be scoped: re-verify B-1's arc, B-2's decision against node00F2, and that B-3/B-4 are gone from *every* acceptance item — not a third full review.

---

## 8. Verdict

**FAIL** — presented to Francesco as a recommendation. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

This is a much better document than revision 1. The two blockers that were *repaired* are repaired properly and I could reproduce both proofs independently; the F-4 answer is the right one and survives execution against the actual code and bus; the ADR-0008 disposition, the encoding, the mask, the casualty and the three B-ii resolutions are all correct and correctly sourced; the Gate 0 record is the cleanest in the milestone. It fails on two things a revision pass is structurally prone to: **the corrections did not reach every copy** (B-3 and B-4 sit in the two acceptance items that would become the tests, both carrying the exact defect the revision was written to remove), and **the audit stopped at the arcs the previous review had named** (B-1 is in the one arc attempt 1 never checked; B-2 is in the one gap the design itself flagged with a question mark and then walked past).

**Before Gate 2 can be re-attempted:**

1. **B-1** — transcribe `010→011`'s last action literally as `AUDxIR if (AUDxAP · AUDxON)`; open the B-ii divergence against the arc's own symmetry and node00F2; name the winner. Fix the record's F-AU5 identically.
2. **B-2** — decide, as a numbered ADR decision sourced to node00F2's "a request for the next data word has already gone out", how word 2 is requested; state the resulting first-pass fetch cadence so acceptance item 3 can assert it.
3. **B-3** — `audio_dma_design.md:102` → `napnav·/ON`; re-check every acceptance item against ADR D2's table.
4. **B-4** — `audio_dma_design.md:74-75` → `$0D` … `$13`; drop the `am_chipset_slot_class` mis-citation.
5. **M-1** — delete "the record is normative" from design:37; add the back-citation to the record.
6. **M-2** — mark `(perfin)` on 010→011 and `pbufld1` on 011→010 as derived, with their sources.
7. **M-3** — correct "cop_tick never touches audio state"; add the register-write half of the §16.4 contract.
8. **M-4** — pin `AUDxIP`'s sampling discipline and the inter-channel order.
9. **M-5** — mark the Release Document's Gate 0 line as withdrawn where it is made.
10. **M-6, m-1…m-5** — the question mark, the spec (or an explicit statement that the ADR table is the spec), and the housekeeping.

**Two items reach Francesco with this review, and they are his, not this Gate's:** the **Exec-Architecture v1.4 §25 principle ratification** (milestone register line 309: due no later than ADR-0008's Gate 2 at Paula) and the **ADR-0008 re-pointing acknowledgment** — both currently recorded as *suspended at his instruction*. This review discharges neither; it only confirms that ADR-0029 D8 states the review half correctly and keeps the ratification half separate, which is right.

---

## Files

- **Archive this review, unmodified, at:** `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/gate2_review_attempt2.md`
- Reviewed: `/home/francesco/projects/Aminds/docs/adr/0029-audio-dma.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/audio_dma_design.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/research_audio_dma_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/R0413_Audio_DMA.md`
- Evidence generated (not repository files), in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2b/`: `raw_010_011_audxon.png` and `raw_011_010_audxon.png` (the B-1 test and its control, side by side, undistorted), `br_lower.png`, `br_full.png`, `br_bar.png` (B-1 de-rotated), `f1_line1.png`, `f1_bar_cmp.png` (F-1 confirmed), `exit_ctx.png` (F-2 confirmed), `arc_001_101_full.png` (B-2), `mid_region.png`, `right_arc_top.png` (M-2), `pbufld_011_010.png` (M-2b), `node02DA_idx.png` (F-AU13), `union2.txt` / `record2.txt` (the 209/209 A-ii diff)