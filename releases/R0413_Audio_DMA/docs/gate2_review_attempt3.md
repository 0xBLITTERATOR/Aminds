<!-- R0413 Gate 2, attempt 3 (scoped) - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. B-1/B-3/B-4 and all M/m items verified repaired (B-1 re-confirmed with the reviewer's own decoder). Two new blockers, both caught by MECHANICALLY EXECUTING the ADR's own table: B-5 D9's cadence is not derivable from D2 (the 101->010 arc prints no lencount - the table's literal reading yields an unsourced out-of-block read every first pass; the prose's per-arrival rule yields D9's intended behavior); B-6 the block-done instant contradicts the intreq2 pipeline (AUDxIR fires one word period AFTER the last word begins output - node0013 and node016B agree with the figure; node00F2's sentence describes the RESTART request). Applied as rev 4. -->

# R0413 — Audio DMA — Gate 2 Architecture Review (attempt 3, SCOPED re-verification)

**Model:** Opus 5, via the `gate-architecture-review` frontmatter default. The Machine Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24) and does not apply — R0413 is a Custom Chipset release. Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence, which is why this ran on Opus. Gate Model Policy rule 13 satisfied. **No fallback observed.**

**Verdict: FAIL.** Two blockers, both inside scope item 2. Everything else in scope is verified repaired.

**No repository file was modified** (`git status --porcelain` empty at entry and at exit).

---

## 1. Scope items verified repaired (executed, not read off)

| item | result |
|---|---|
| **B-1 — the 010→011 literal print** | **CONFIRMED, independently.** I decoded `fig5_8_audio_state.png` with my own PNG reader and my own crop coordinates (attempt 2's crops not used as evidence). Three renderings: raw undistorted crop x1040–1135/y620–700 at 8× (`raw_b1.png`) beside the identically-treated control x880–975/y490–570 (`raw_ctrl.png`) — the control shows an unmistakable long stroke between its two adjacent `AUDxON` words, the test shows clean paper in the identical geometry; a word-centred de-rotation at 49.3°/9× (`b1_word.png`); and a perpendicular ink profile over the word, which finds **no dense band above the glyphs (max darkfrac 0.26, no gap-then-band structure)** where a bar would give ≥0.8. My pipeline renders bars where they exist — `cluster_011_010.png` shows `‾AUDxON‾` and `‾AUDxIP‾` clearly barred under identical treatment. The figure prints **`AUDxIR if (AUDxAP & AUDxON)`**. D2's row and the record's F-AU5 now both carry the literal print, with **SRC-5** naming the divergence, the §6.4 winner, the trigger and the owner. Repaired. |
| **B-3** | Gone. `grep "/napnav"` over the ADR, design, record and Release Document returns **one** hit, inside the record's own retraction sentence. §5 item 7 reads `napnav·/ON`. |
| **B-4** | Gone. No `$11`, `$15`, `$17` or `slot_class` anywhere in the design or the ADR. §5 item 2 reads `$0D for ch0 … $13 for ch3`, asserted against the engine's own fetch CCKs, with the class-function mis-citation explicitly retired. |
| **M-1** | Landed. Design header and §3 defer to D2's table; the record's F-AU5 back-cites it per §11.1. (One clause survives — m-7.) |
| **M-2a / M-2b** | Landed. `(perfin)` on 010→011 marked DERIVED with its source; `pbufld1` on 011→010 marked derived from the glossary. I verified the 011→010 bracket myself at 2× (`arc_011_010_ctx.png`): the print is bare `pbufld`, and all three length actions are gated on `AUDxDAT`, exactly as transcribed. |
| **M-3** | Landed. D7 retracts "cop_tick never touches audio state" at the point of statement and states the register half of the §16.4 contract in the R0411/R0412 shape (write at N → seen at N+1). The bus ordering behind it is the same one attempt 2 verified. |
| **M-4** | Landed. D7 pins `AUDxIP` as read LIVE, once per channel per arc evaluation, and states the inter-channel order is free, with the disjointness reason. |
| **M-5** | Landed. `R0413_Audio_DMA.md:21-25` carries the withdrawal inline, at the point of statement. |
| **M-6** | Landed, and its precedent claim is **true**: no `?` survives in the design; the "spec written at the ADR's acceptance, per the R0411/R0412 precedent" claim checks out — `R0412_Sprite_DMA/specs/sprite_dma_implementation.md` opens by citing "ADR-0028 (Accepted…, rev 3 + notes pass)", i.e. it postdates Gate 2, and R0411's S-1..S-6 are cited at Gate 3. |
| **m-1 … m-4** | Landed (tilde number gone; $87FF cited at line 837; record corrected in place, A-i table now prints `AUD.{0,2}DAT` 7 inline; D4 names all three `pbufld1` sites). |
| **Coherence sweep** | Clean. `AUDxAP·/AUDxON` — 0 hits. "never touch(es) audio state" — 1 hit, inside D7's marked retraction. "3×" — 2 hits, one inside the Release Document's marked withdrawal, one on the 011→010 *cause* reading, which is a separate and undisputed statement. No rev-2 text survives unmarked. |

Also verified by direct reading of the figure, since the cadence depends on it: the **101→010 bracket contains exactly two lines — `[volcntrld, percntrld, pbufld1, AUDxDR if napnav]` — and no `lencount`** (`r101_010_bracket.png`, x870–1050/y405–480 at 5×). D2's transcription of that arc is faithful and complete. That fact is what the blockers below turn on.

---

## 2. Blockers

### B-5 — BLOCKER. D9's derived cadence is not derivable from D2's table. It is off by one word and one fetch on the first pass, and it reads outside the block.

D9 is the right decision — the re-raise on service in state 001 is a legitimate, correctly sourced model of node00F2's *"a request for the next data word has already gone out."* The **cadence attached to it is wrong**, and the cadence is what acceptance item 3 asserts.

I executed D2's table mechanically rather than arguing it: a CCK-level simulator implementing D2's arcs literally plus D9's re-raise rule, CC-22's same-CCK delivery, slot $0D, 227-CCK lines. Channel 0, LC = $1000, PER = 447, non-attach, `mem[$1000+2i] = Wi+1`, out-of-block words tagged W9xx.

**Variant A — D2's table exactly as printed:**

```
N=4  fetch addrs : $1000 $1002 $1004 $1006 $1008 | $1000 $1002 $1004 $1006 | $1000
     out buffer  : W2    W3    W4    W900*  W1!  | W2    W3    W4*    W1!  | W2
N=6  fetch addrs : $1000 … $100A $100C | $1000 … $100A | $1000
     out buffer  : W2 W3 W4 W5 W6 W900* W1! | W2 W3 W4 W5 W6* W1! | …
                   (* = LENFIN/restart boundary, ! = AUDxIR block-done)
```

**Variant B — the same, plus a `lencount` on 101→010:**

```
N=4  fetch addrs : $1000 $1002 $1004 $1006 | $1000 $1002 $1004 $1006 | $1000
     out buffer  : W2    W3    W4*    W1!  | W2    W3    W4*    W1!  | W2
```

D9 states four consequences. Under Variant A — the ADR's own binding table — **three of them are false**:

- *"pointer observables: A, A+2, …, A+2(N−1), then A again at the restart fetch"* → actually **A … A+2(N−1), A+2N, then A**. N+1 fetches on the first pass, the last one **outside the block**.
- *"the FIRST pass outputs words 2…N only"* → actually words 2…N **plus one out-of-block word**, which is loaded into the output buffer and played.
- *"lenfin lands at W(N−1)'s boundary"* → it lands one boundary later, on the out-of-block word.
- *"the discard consumes a length count"* → **true**, and the only one that is (D2's 001→101 row carries `lencount if /lenfin`; verified).

The root cause is arithmetic and internal to D9: *"N−1 decrements from N: one at the discard, one per boundary from W2's on."* The 101→010 arc — where W2 arrives — carries **no** `lencount` in D2's table (I verified this against the figure at 5×). Take "from W2's on" to mean that arc and D9 is asserting an action the table does not print; take it to mean the *following* 011→010 and the count reaches 1 one boundary later than D9's own stated landing point. Either way D2 and D9 contradict each other, by exactly one word per first pass.

D9's stated consequences are correct under **Variant B** — which is node00F2's prose (*"The length counter counts down once with each word that comes in"*) applied against the figure's arc. That is a **figure-versus-prose divergence of exactly SRC-5's shape**, and it must be decided and recorded the same way, not resolved silently inside a derivation. Note it is not a free choice: Variant A makes every DMA block read one word past its own end on the first pass — a real, observable, and (as far as the corpus goes) unsourced behaviour.

**Blast radius:** acceptance item 3 (asserts the false observables verbatim), item 4 (*"lencount per word"* is Variant B's rule stated against Variant A's table), item 5 (chaining: under Variant A the old block is read once more after the rewrite), and F-AU3/F-AU14a's "keep one step ahead" narrative.

**Repair.** Decide, as a numbered decision with a named source and winner, whether the length counter counts **arrivals** (node00F2's prose — add the 101→010 decrement, and record the figure's silence as a divergence with trigger and owner) or **only the arcs that print `lencount`** (the figure — and then state the out-of-block first-pass read as the derived, disclosed consequence). Then re-derive D9's cadence from whichever wins and restate item 3's expected values from that.

### B-6 — BLOCKER. The block-done interrupt instant is self-contradictory in D9 and unreachable from D2's table.

D9 states: *"block-done (intreq2 → AUDxIR) fires at the next boundary, as the last word starts output (F-AU14b)."* Those two clauses name different instants and cannot both hold.

The figure's mechanism is unambiguous and I verified its wording: `intreq2 if (lenfin·AUDxON·AUDxDAT)` on 011→010, `AUDxIR if intreq2-occurred·AUDxON·napnav` on the *next* 011→010, and the glossary's *"intreq2 — Prepare for interrupt request. Request comes out after the next 011→010 transition."* My simulation shows the consequence in both variants: **AUDxIR fires at the boundary where the *next* pass's first word starts output — one full word period (2 × PER CCK) after the last word started.** There is no decrement accounting that puts it "as the last word starts its output": that instant is where `lenfin`/the restart request land (Variant B), never where `AUDxIR` lands.

So **F-AU14b's resolution contradicts D2, which the ADR itself made normative at rev 3.** And F-AU14b decided node00F2 over node016B without weighing a third source the record already holds: **node0013** (dispositioned USED, and quoted in the record's own disposition line) says *"When the DMA data is finished (words outputted=length) **and the data in this register has been used**, an audio channel interrupt request is set."* That is the delayed instant — node0013 and node016B ("has been accessed") agree with the figure, against node00F2's sentence. Node00F2's own paragraph introduces the *DMA restart request* two sentences before "The request goes out just as the last word…", which is at least a plausible referent and is exactly where the restart does land under Variant B.

**Blast radius:** acceptance item 3 (*"block-done at the boundary where the last word starts output"*) and item 4 (*"AUDxIR as the last word BEGINS output (F-AU4's instant)"*) both assert an instant the specified machine cannot produce. Under the current text Gate 3 would implement D2, watch the test fail, and be pushed toward a hack — the precise failure mode §7.2 exists to prevent.

**Repair.** Re-open F-AU14b with node0013 in the tiebreak, decide the instant against D2's own intreq2 mechanism, record the loser as a numbered divergence with trigger and owner, and restate items 3 and 4 from the winner.

---

## 3. Moderate

- **M-7 — SRC-5 is missing from the ADR's rows-at-freeze roll-call.** D2 states its owner and trigger inline, correctly. But the Consequences bullet *"Rows at freeze, each with owner and trigger (F-18)"* lists CC-22, CC-23, SRC-4, the DAC bundle, ADKCON disk bits, ADKCON bit 11 and I-10 — **not SRC-5**. That list is what gets carried into `CUSTOM_CHIPSET_MILESTONE_STATE.md` at freeze (which currently holds no R0413 rows at all, as expected pre-freeze). A residual that exists only inside a table cell will not reach the live register. The same will apply to whatever rows B-5 and B-6 generate.
- **M-8 — the Release Document does not record attempt 2 at all.** `R0413_Audio_DMA.md`'s Gate history goes: Gate 2 attempt 1 FAIL → Gate 1 rework rev 2 → *"Gate 2, re-attempt: in progress."* Attempt 2's FAIL, its four blockers and the rev-3 rework are absent from the authority-rank-2 document. Correspondingly, ADR-0029's status line still reads **"Proposed, revision 2"** and names only revision 1's failure, while its body cites "attempt 2's B-1/M-3/M-4" and "rev 3"; the design header says "design for ADR-0029 **revision 2**". The provenance headers are one revision behind their own contents.
- **M-9 — m-4's repair did not reach the acceptance suite.** D4 now delivers attach volume at **all three** `pbufld1` sites (011→010, 101→010, 000→010). Acceptance item 8 still names only 011→010. This is structurally the same defect as B-3/B-4 — a correction that reached the ADR and stopped short of the line that becomes the test.
- **M-10 — D9's trigger condition is not pinned in time.** *"Serving a fetch while the machine is in state 001 re-raises `aud_dr`."* Under CC-22 the fetch, the arrival and the 001→101 transition all occur in the same CCK (my trace: all four events at t=13). Whether "in state 001" is evaluated pre- or post-transition decides whether the re-raise happens at all. One clause fixes it; leaving it out hands Gate 3 a coin-flip on the release's newest mechanism.
- **M-11 — SRC-5's chosen spelling has a loud observable that no acceptance item states.** With the literal print, in attach-period DMA mode (`AUDxAP·AUDxON`, napnav = 0), `AUDxIR` fires on **every** 010→011 transition — an INTREQ bit 7+x set once per period, not once per block. Item 8's ATPER0 case asserts only the `aud_per` delivery. If the literal print is what the model implements, the suite should assert what it produces; otherwise SRC-5's blast radius is recorded nowhere.

## 4. Minor

- **m-7** — design §3's parenthesis still says *"F-AU5's transcription is the specification"* one clause before *"ADR D2's table is normative"*. M-1's repair, 95% done.
- **m-8** — acceptance item 2 states the slot-identity assertion twice (lines 74–76 and 78–81), in slightly different words.
- **m-9** — attempt 2's **m-5 did not land**: the record's A-i section still shows the sixteen patterns and the 209 union with no note of attempt 1's figure-signal-name sweep. One line.
- **m-10** — the record's F-AU5 011→010 bracket now prints the corrected `AUDxIR if (napnav & /AUDxON)` twice in immediate succession (in-place correction plus the following emphasis). Honest, but redundant.

---

## 5. Priority order (§7.3) and boundaries — delta only

**Historical Fidelity.** B-1's repair is the model of how this should be done: the literal print transcribed, the divergence numbered, the winner reasoned from §6.4, an owner and a trigger attached. B-5 and B-6 are the same class of defect one level up — not a misread glyph, but a *derivation* that quietly imports the prose's rule into a table declared normative, and an interrupt instant carried over from a record finding that the table contradicts.

**Architectural Correctness.** D9 answers B-2's architectural question correctly: the Agnus-pipeline→state-machine coupling is now explicit, named, and sourced. The machine leaves state 101. What it does *after* that is stated wrongly.

**Reproducibility.** Improved again: every arc I checked is now traceable to ink or to a marked derivation, and the release's own numbers are now falsifiable — which is how B-5 and B-6 were found.

| boundary | touched | change since attempt 2 |
|---|---|---|
| §14.2 Layer Responsibility | yes | unchanged, correct. |
| §14.3 No Leakage | no | unchanged. |
| §14.4 HAL Boundaries | by disposition | unchanged, complete. |
| §15.6 State Ownership | yes | unchanged, resolved (13 fields ×4 + adkcon). |
| §16.2 Component Isolation | yes | unchanged, correct. |
| §16.3 No Hidden Coupling | yes, **now explicit** | the Agnus-pipeline coupling is modelled (D9) and the Copper→audio register coupling is stated (M-3 repaired). **Closed.** |
| §16.4 Communication Model | yes, **now complete** | both INTREQ directions, the register half, and `AUDxIP`'s live-read discipline are all stated. **Closed**, except M-10's intra-CCK ordering question. |

## 6. ADR question (§7.5)

**Unchanged: ADR-0029 is the right and sufficient ADR, and no second ADR is required.** D9 is correctly placed inside it. What B-5 and B-6 need is not a new ADR but two source decisions recorded in D9 and F-AU14b's shape — the same discipline SRC-5 has just demonstrated works.

**Gate 3 model:** ADR-0029's "Opus per rule 13" remains correct, and rule 13's third bullet (Fable for one subtle finding) is still **not** triggered: B-5 and B-6 were settled here by executing the ADR's own table, not by primary-source investigation.

## 7. Does anything go backward?

**Gate 0 — narrowly, for B-6 only.** node0013's sentence is already in the corpus and already dispositioned USED; F-AU14b needs re-weighing, not new fetching. m-9 is one line of housekeeping. The corpus remains source-complete and the 209/209 disposition remains untouched.

**Gate 1 — reopened.** B-5, B-6, M-7, M-9, M-10, M-11 are ADR/design/acceptance repairs. M-8 is a Release Document and header repair.

**A fourth Gate 2 attempt should be scoped tighter still:** re-derive D9's cadence and F-AU14b's instant against whichever source wins, and check items 3, 4, 5 and 8 against them. Nothing else in this release needs re-reading.

---

## 8. Verdict

**FAIL** — presented to Francesco as a recommendation. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

Revision 3 did everything attempt 2 asked, and did it well: B-1's transcription is literal and its divergence is properly recorded, B-3 and B-4 are gone from every acceptance item, and all six M-items and four of five m-items landed. It fails on the one thing attempt 2 could only ask for and not check — **the arithmetic**. D9 decided the right question and then wrote down a cadence that its own binding table does not produce, and an interrupt instant that no reading of that table produces. Both were about to become the acceptance suite's expected values. Both are one decision away from correct.

**Before Gate 2 can be re-attempted:**

1. **B-5** — decide whether the length counter counts arrivals (prose) or only the printed `lencount` arcs (figure); record the loser as a numbered divergence with trigger and owner; re-derive D9's cadence and restate acceptance item 3's observables from it.
2. **B-6** — re-open F-AU14b with node0013 in the tiebreak; state the block-done instant D2's `intreq2` mechanism actually produces; restate items 3 and 4.
3. **M-7** — add SRC-5 (and B-5/B-6's rows) to the ADR's rows-at-freeze roll-call.
4. **M-8** — record attempt 2's FAIL and the rev-3 rework in the Release Document; advance the ADR's and design's status lines to revision 3.
5. **M-9** — item 8 to name all three `pbufld1` delivery sites.
6. **M-10** — pin D9's state test to pre- or post-transition under CC-22.
7. **M-11** — state SRC-5's attach-period interrupt consequence in item 8, or say why it is not asserted.
8. **m-7 … m-10** — the four one-liners.

**Unchanged and still Francesco's, not this Gate's:** the Exec-Architecture v1.4 §25 principle ratification and the ADR-0008 re-pointing acknowledgment, both recorded as suspended at his instruction. ADR-0029 D8 continues to state the review half correctly and keep the ratification half separate.

---

## Files

- **Archive this review, unmodified, at:** `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/gate2_review_attempt3.md`
- Reviewed: `/home/francesco/projects/Aminds/docs/adr/0029-audio-dma.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/audio_dma_design.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/research_audio_dma_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/R0413_Audio_DMA.md`, `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`
- Evidence generated (scratchpad, not repository files), in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2c/`: `pngtool.py` + `derot.py` (independent PNG decoder, crop, de-rotation and ink-profile tooling — PIL is unavailable in this environment), `raw_b1.png` / `raw_ctrl.png` (B-1 test and control, undistorted, identical treatment), `b1_word.png`, `b1_derot.png`, `cluster_011_010.png`, `arc_010_011.png`, `arc_011_010_ctx.png`, `r101_010_ctx.png`, `r101_010_bracket.png` (the arc with no `lencount`), and `sim.py` / `simlib.py` (the mechanical execution of D2 + D9 that produced B-5's and B-6's traces)