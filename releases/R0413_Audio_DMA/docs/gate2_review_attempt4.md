Everything is verified. Here is the complete Architecture Review for archiving.

---

```
<!-- R0413 Gate 2, attempt 4 (scoped) - verdict PASS WITH CONDITIONS. Reviewer:
gate-architecture-review subagent (fresh context, Opus), 2026-08-28. B-5 and B-6
verified repaired BY INDEPENDENT EXECUTION: a second, from-scratch CCK simulator
of D2+D9+SRC-6 reproduces D9's re-derived cadence exactly for every N>=3 and every
period tested, and cross-checks event-for-event against attempt 3's simulator; B-6's
re-attribution is textually defensible and in fact stronger than the ADR argues.
Six new findings, none reopening a decision: B-7 the RETRACTED block-done sentence
still stands unmarked inside D2's own normative block; M-12 SRC-6 is absent from
D2's 101->010 row (SRC-5's house style, one row above, not applied); M-13 SRC-6's
decrement lacks its /lenfin gate; M-14 the cadence is claimed for N>=2 and is false
at N=2 (executed); M-15 the design's engine section never states D9; m-11..m-16.
Two conditions blocking before Gate 3 (B-7, M-12); the rest due with the same
revision. -->
```

# R0413 — Audio DMA — Gate 2 Architecture Review (attempt 4, SCOPED re-verification)

**Model:** Opus 5, via this subagent's frontmatter default. Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model, which is why this ran on Opus. The Machine Timing design-phase override is CLOSED (2026-08-24) and R0413 is a Custom Chipset release, so the Gate Model Policy's ordinary rule-13 escalation governs. **No fallback observed.**

**Verdict: PASS WITH CONDITIONS.** Both scoped blockers are genuinely repaired and I verified them by executing the machine myself, not by reading revision 4's account of itself. Six new findings; two of them must land before Gate 3 opens.

**No repository file was modified** (`git status --porcelain` empty at entry and at exit).

---

## 1. What was executed

I wrote a second, independent CCK-level simulator of ADR-0029 rev 4 from the ADR's text alone — D2's arc table, D9's re-raise with M-10's pin, SRC-6's added decrement, CC-22's same-CCK delivery, F-AU14c's terminal count at value 1, slot $0D, 227-CCK lines, non-attach (`napnav = 1`) — **before** reading attempt 3's tooling. It is at `.../scratchpad/g2d/sim4.py`. I then ran attempt 3's `simlib.py` under its SRC-6 variant and compared.

The two implementations, written independently and differing in internal structure (mine latches `dmasen` at the request-raising arc, theirs sets it in the lenfin branch; mine evaluates the period counter one CCK earlier), **agree on every fetch address, every output word, every event and every interval.** Their boundary CCKs run one lower than mine (1133 vs 1134) from that period-counter ordering difference; the spacing, the sequence and the arithmetic are identical.

---

## 2. B-5 — the re-derived cadence. **VERIFIED REPAIRED.**

My own trace, N = 4, PER = 447, LC = $1000:

```
fetches      t=13   $1000 W1 RESTART      boundaries   t=240   101->010 W2  lenfin=F
             t=240  $1002 W2                           t=1134  011->010 W3  lenfin=F
             t=467  $1004 W3                           t=2028  011->010 W4  lenfin=T intreq2 set
             t=1148 $1006 W4                           t=2922  011->010 W1  AUDxIR (block-done)
             t=2056 $1000 W1 RESTART                   t=3816  011->010 W2
             t=2964 $1002 W2                           ...
AUDxIR: t=13 (latch, 001->101);  t=2922 = 2028 + 894 = lenfin + 2*PER
```

Checked mechanically for N = 3, 4, 5, 6, 8, 16 at PER = 447 and for N = 4 at PER = 124, 227, 447, 1000. Every one of D9's four clauses holds:

| D9's clause | executed result |
|---|---|
| first pass fetches exactly N words A…A+2(N−1), then A at the restart | **true** — and the restart flags fall on exactly fetch 0 (the discard's pointer copy) and fetch N |
| W1 discarded, consuming a length count | **true** |
| first pass outputs words 2…N (N−1 words) | **true** |
| lenfin + the restart request at W(N)'s boundary, as the last word starts output | **true** — the request is *raised* there and *served* at the next slot |
| AUDxIR one word period later, at the boundary where the last word has been used | **true** — exactly 2 × PER CCK later, in every case |
| every later pass outputs all N | **true** for N ≥ 3 |

I also re-ran the counterfactuals, to confirm SRC-6 is load-bearing rather than decorative. **Without** SRC-6 (attempt 3's Variant A, the figure's literal arc silence) the out-of-block read returns for every N: fetch addresses run A…A+2N and the first pass outputs `W2…WN` **plus one word past the block**. Attempt 3's diagnosis was correct and SRC-6 is the repair that removes the unsourced observable. The arithmetic blocker is closed.

## 3. B-6 — the block-done instant. **VERIFIED REPAIRED, and the reconciliation is textually defensible.**

The mechanism is D2-derivable and my simulator produces it without being told to: `intreq2` is set at the lenfin 011→010, `AUDxIR` fires at the next 011→010, one full word period later, at the boundary where W(N) has been fully output. The glossary is decisive and unambiguous — *"intreq2 — Prepare for interrupt request. Request comes out after the next 011→010 transition in normal operation."*

On the re-attribution, I read node00F2's sentence in its full paragraph (cache, tags stripped). The paragraph, verbatim:

> "The length counter counts down once with each word that comes in. When it finishes, a DMA restart request goes to Agnus along with the regular DMA request. This tells Agnus to reset the pointer to the beginning of the table of data. Also, the length counter is reloaded and an interrupt request goes out **soon after** the length counter finishes (counts to one). The request goes out just as the last word of the waveform starts its output."

The ADR's re-attribution is defensible, and the paragraph carries a stronger argument for it than the ADR actually makes. Under the corrected cadence, "the length counter finishes (counts to one)" **is** the instant the last word starts its output. So the fourth sentence says the interrupt goes out *soon after* that instant, and the fifth says "The request" goes out *at* that instant. Read as one referent, the paragraph contradicts itself. It therefore has exactly two non-contradictory readings: "The request" is the **DMA restart request** of sentence two (the ADR's reading — and that request does fire precisely there, which my trace confirms at t=2028/t=2056), or it is **intreq2**, the figure's own "prepare for interrupt request", which is also set precisely there and whose actual output the glossary defers by one 011→010. **Both readings put AUDxIR one word period after the last word begins output.** The conclusion is robust under every reading of the paragraph that is not self-contradictory, which is why "no divergence row needed" is justifiable here in a way it was not for SRC-5 and SRC-6.

The corroborating sources check out as quoted. node0013 verbatim: *"When the DMA data is finished (words outputted=length) and the data in this register has been used, an audio channel interrupt request is set."* node016B verbatim: *"this interrupt occurs when the last word in an audio data stream has been accessed."* One caveat, recorded as m-13 below: the ADR leans on node0013's *"has been used"* clause, which is the weaker of node0013's two conditions — "used" is equally available as a name for `pbufld1`, the load into the output buffer, which happens at the *earlier* boundary. What actually carries node0013 is its first condition, *"words outputted = length"*, which cannot be satisfied while the last word has merely started.

## 4. The rest of the scope

| item | result |
|---|---|
| **item 3** (design §5.3) | Asserts the corrected observables, all six clauses, and they match my execution. Two defects attach to it, not to its arithmetic: M-14 (the N ≥ 2 range) and m-15 (it cites a scratchpad simulation as its evidence). |
| **item 4** (design §5.4) | Corrected. "lencount per ARRIVAL (SRC-6)" and "AUDxIR at the boundary AFTER the last word's — the intreq2 pipeline's own instant (B-6)" are both what the machine produces. |
| **item 5** (chaining) | **Executed.** I ran a chaining variant with program-writable LC/LEN, rewriting LC := $2000 / LEN := 6 immediately after the latch interrupt: the old block completes its pass (outputs A2, A3, A4 from $1000), the **next restart fetch at t=2056 reads $2000**, and the new length takes effect at the same lenfin boundary that requested it. Item 5's assertion is exactly right, including "the old block completes its pass first". |
| **item 8** (attach) | M-9 and M-11 both landed: all three `pbufld1` sites named, and SRC-5's per-word attach-period interrupt asserted as an observable. I checked the gate algebra against the glossary's own `napnav = /AUDxAV·/AUDxAP + AUDxAV`: in attach-period mode napnav = 0, so requests move to 010→011 (node00F2 agrees) and the literal print fires AUDxIR every 010→011 — item 8's statement is correct. Observation, not a finding: in that same mode the *block-done* AUDxIR also moves to 010→011 (half a word period after intreq2, not a full one), because the 011→010 delivery is napnav-gated. Item 8 does not assert it; a Gate 3 author should know it exists. |
| **M-7** | Landed. The rows-at-freeze roll-call now carries **SRC-5 and SRC-6**, each with trigger and owner, and records B-6's question as dissolved. `CUSTOM_CHIPSET_MILESTONE_STATE.md` still holds no R0413 rows, as expected pre-freeze. |
| **M-8** | Landed. The Release Document records attempt 2 (four blockers, applied as rev 3) and attempt 3 (B-5/B-6, applied as rev 4); ADR status line reads "Proposed, revision 4"; design header reads "revision 4". |
| **M-10** | Landed, and it is the *correct* pin: "in state 001" evaluated at the moment of service, before any arrival-driven transition of the same CCK. My simulator implements exactly that and produces the cadence; the post-transition reading leaves the machine stuck in 101 — attempt 2's B-2 all over again. |
| **m-7** | Landed; the record-is-the-spec clause is gone. One cosmetic residue, m-14. |
| **coherence sweep** | Two survivals found — see B-7 and m-12. `"W(N−1)"`: 0 hits. `"lenfin lands at W(N-1)"`: 0 hits. `"outputs words 2…N plus"`: 0 hits. `"out-of-block"`: 1 hit, inside the Release Document's own attempt-3 history entry, where it belongs. |

---

## 5. New findings (numbered from where attempt 3 stopped)

### B-7 — BLOCKER-grade. The retracted block-done sentence is still standing, unmarked, inside D2's own normative block.

`docs/adr/0029-audio-dma.md:83-86`, immediately below the binding arc table and inside Decision 2:

```
   Block-done timing (F-AU14b): AUDxIR goes out as the LAST word
   STARTS output (node00F2 over node016B's gloss). Terminal count
   (F-AU14c): perfin at VALUE 1, the value itself counted — ...
```

D9 says of exactly this sentence: *"Rev 2's F-AU14b resolution (which read the sentence as AUDxIR's instant) is RETRACTED."* The retraction is in D9; the retracted claim is still asserted in D2 — and D2 is the decision the ADR itself declares to be **the normative spelling**. Two decisions in one ADR now name opposite instants for the release's most-contested observable, with nothing at the point of statement to say which is live. This is the same shape as attempt 2's B-3/B-4 (a correction that reached one document and stopped short of the binding line), one level up: it stopped short of the *normative table*. The F-AU14c half of the paragraph is still correct and must survive; only the F-AU14b sentence needs to go or be marked, per this release's own convention (attempt 2's M-5, "retraction marked at the point of statement").

### M-12 — SRC-6 is absent from D2's 101→010 row.

The row reads, unchanged from rev 3:

```
| 101→010 | (AUDxON·AUDxDAT) | [volcntrld, percntrld, pbufld1, AUDxDR if napnav] |
```

SRC-6 exists only in D9's prose. One row above, SRC-5's divergence is recorded **inside the table cell**, in exactly the shape this needs. An implementer who takes D2 at its word — "this table … is the normative spelling" — and implements the printed actions builds Variant A, the machine attempt 3 blocked on, complete with the out-of-block read. The ADR is not strictly self-contradictory here (D2 transcribes the figure faithfully; D9 states the deliberate divergence), which is why this is M and not B; but the release's newest rule should not be discoverable only by reading past the table that is declared binding. Repair: one clause in the row, SRC-5's shape.

### M-13 — SRC-6's decrement is stated without its gate.

D9 says the model "adds the 101→010 arrival's decrement" and nothing more. The sibling rows all print `lencount if /lenfin` and gate on `AUDxDAT`. I executed both spellings: gated, the cadence is as D9 states; **ungated, LEN = 2 drives the length counter to 0, `lenfin` (value = 1) never fires, and the channel runs 65,536 counts with no block-done interrupt at all.** The gate matters in exactly one case, and it is a case D9's own claim range includes. One clause.

### M-14 — the cadence is claimed for "LEN = N ≥ 2" and is false at N = 2. Executed.

At N = 2 the length counter reaches 1 at the discard, so **lenfin lands on the 101→010 arc** — which prints neither `lencntrld` nor `intreq2`. My trace (N = 2, PER = 447):

```
fetches: t=13 $1000 W1 RESTART | t=240 $1002 W2 | t=467 $1000 W1 RESTART | t=1148 $1000 W1 RESTART | t=2056 $1002 W2
bounds:  t=240 101->010 W2 lenfin=T | t=1134 011->010 W1 lenfin=T intreq2 set | t=2028 011->010 W1 AUDxIR | t=2922 011->010 W2 lenfin=T
```

Three of D9's clauses survive at N = 2 (the fetch addresses, the discard, "first pass outputs words 2…N"); three do not: **AUDxIR arrives two word periods after W(N) starts output, not one**; there are **two consecutive restart fetches**, both reading A; and the first pass after lenfin outputs **W1 twice** rather than all N. It settles into the correct 2-word cadence from t = 2922 on. No spelling of SRC-6 rescues it — this is a property of the figure's own table, not of the divergence. Neither named test vector uses LEN = 2 (sinewave.asm is LEN = 4; node00DA's table is 16 words), so nothing currently breaks; but item 3 states the cadence without naming N, and a Gate 3 author who picks LEN = 2 for a compact vector would write a test the specified machine cannot pass. Repair: narrow the claim to N ≥ 3 and derive the N = 2 case explicitly, in the shape F-17 already uses for LEN = 0 — *"derived here so Gate 3 does not discover it"*.

### M-15 — the design's engine section never states D9.

`audio_dma_design.md` §3's "Fetch service" bullet gives the slot, the restart-first rule, the read and the pointer advance, and stops. The re-raise and its ordering pin appear nowhere in §3; the design's only mention of D9 is in acceptance item 3, as a source for the expected values. §3 delegates *arcs* to D2 explicitly and correctly, but D9's re-raise is not an arc — it is a service rule, and the fetch-service bullet is its natural home. Read alone, §3 specifies a machine that cannot leave state 101. Repair: one bullet, or an explicit delegation to D9 in the shape §3 already uses for D2.

### Minor

- **m-11** — `dmasen`'s set-point outside 000→001 is stated nowhere directly. D1 says it is "a field NOT derived from lenfin" and Alternative E repeats it; only the figure's NOTE inside D2's 000→001 row and D9's `AUDxDR·dmasen` at the lenfin boundary imply it. I executed the alternative: with `dmasen` forced only at 000→001, **no block ever restarts** — the pointer runs A, A+2, A+4 … forever, at every N. The whole restart limb rests on a rule the ADR never states as a rule, and node00F2 sources it plainly (*"When it finishes, a DMA restart request goes to Agnus along with the regular DMA request"*). One clause in D1: set at 000→001 and whenever `lenfin` holds at a request-raising arc, cleared at service.
- **m-12** — the research record contradicts itself. `research_audio_dma_ground_truth.md:280` (F-AU4) still prints *"fires as the last word of the block starts output, node00F2"*, while F-AU14(b) at line 414 carries the rev-4 resolution **and its retraction**, correctly. Same one-line repair as B-7, in the lower-authority document.
- **m-13** — D9 cites node0013's *"the data in this register has been used"* as the agreeing wording; the clause that actually carries node0013 is *"words outputted = length"* (see §3 above). Half a sentence.
- **m-14** — §3's m-7 repair states the same thing twice: *"ADR-0029 D2's table is the specification … ADR D2's table is normative"*. Honest, redundant.
- **m-15** — item 3 cites "the attempt-3 reviewer's own simulation" as its evidence. That simulation lives in a scratchpad, is not a repository artifact and cannot be re-run from the release; under §7.3's Reproducibility the citation should point at the derivation (D2 + D9 + SRC-6) or at an archived review, not at a vanished file. This review's own execution is archivable and can serve.
- **m-16** — D9's lenfin-boundary bracket reads `[lencntrld, intreq2, AUDxDR·dmasen → the RESTART request, ptr := A]`. `ptr := A` does **not** fire at that boundary; it fires when the slot is served, one line later (D3's own wording, and my trace: boundary t=2028, pointer reset t=2056). Items 4 and 5 already say it correctly ("ptr := lc **at the restart fetch**"); only D9's bracket is loose, and it is the bracket a pointer-observable test would be written from.

---

## 6. Priority order (§7.3) and boundaries — delta only

**Historical Fidelity.** SRC-6 is the right call and it is now recorded in the project's own established shape: named source, named winner, three grounds, trigger, owner, and a roll-call row. The B-6 reconciliation is better than the ADR claims for it — the figure and glossary decide the instant mechanically, and every non-self-contradictory reading of the prose agrees. What still fails this ranking is B-7: a *retracted* historical reading standing unmarked inside the normative table is the same class of defect as an unsourced one, because a reader cannot tell them apart.

**Architectural Correctness.** Unchanged and sound. D9 is correctly placed inside ADR-0029; the state machine, the service rule and the interrupt pipeline are one coherent mechanism, and it executes.

**Reproducibility.** The strongest it has been. Every claim in this attempt was falsifiable and was falsified or confirmed by execution; two independently written simulators agree. The residue is m-15 — the release's own documents should cite reproducible derivations, not scratchpads.

| boundary | touched | change since attempt 3 |
|---|---|---|
| §14.2 Layer Responsibility | yes | unchanged, correct. |
| §14.3 No Leakage | no | unchanged. |
| §14.4 HAL Boundaries | by disposition | unchanged, complete (D8; ADR-0008's trigger re-pointed, acknowledgment suspended at Francesco's instruction). |
| §15.6 State Ownership | yes | unchanged (13 fields × 4 + adkcon). SRC-6 changes no field, only one action on one arc. |
| §16.2 Component Isolation | yes | unchanged, correct. |
| §16.3 No Hidden Coupling | yes | **closed** — the Agnus-pipeline coupling is modelled (D9) and pinned in time (M-10). |
| §16.4 Communication Model | yes | **closed** — both INTREQ directions, the register half and AUDxIP's live-read discipline all stated; M-10's intra-CCK question, open at attempt 3, is now answered. |

## 7. The ADR question (§7.5)

**ADR-0029 remains the right and sufficient ADR, and no second ADR is required — as a conclusion, not a default.** The test I applied: does anything in revision 4 create a new component, a new boundary, a new owner of state, or a new relationship between engines? SRC-6 does not — it adds one action to one arc of a state machine this ADR already decides, and it is recorded as what it is, a figure-versus-prose source divergence, in the same numbered form as SRC-5. B-6's re-resolution changes no mechanism at all; it corrects a reading of an instant the figure already specified. Both belong inside ADR-0029, which is where revision 4 put them. Nothing here reaches ADR-0023 (D3 still survives unamended), ADR-0028 or R0414's grid.

**Gate 3 model:** ADR-0029's "Opus per rule 13" stands (a third engine class). Rule 13's third bullet — Fable for one subtle finding needing primary-source investigation — is again **not** triggered. B-6 was the nearest candidate, and it was settled by reading a cached AHRM paragraph in full and by mechanical execution, not by new investigation.

## 8. Does anything go backward?

**Gate 0 — no.** No new fetching. node0013 and node00F2 were already in the corpus and already dispositioned; the 209/209 disposition is untouched. m-12 is one line of record housekeeping.

**Gate 1 — a text-only condition pass.** B-7, M-12…M-15 and m-11…m-16 are all editorial repairs to the ADR, the design and the record. **None reopens a decision, none changes a design, none changes a named test vector.** That is the difference between this attempt and the previous three, and it is why the verdict is not FAIL.

---

## 9. Verdict

**PASS WITH CONDITIONS** — presented to Francesco as a recommendation. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3). This Gate cannot and does not pass the release forward on its own.

Revision 4 answered both of attempt 3's blockers correctly, and I confirmed the answers the only way that counts for arithmetic: by building the machine again from the ADR's own text and running it. The cadence is right, the interrupt instant is right, the reconciliation is honest, and every scoped M and m item landed.

**Two conditions, blocking before Gate 3 opens:**

1. **B-7** — remove or mark-at-the-point-of-statement the retracted "AUDxIR goes out as the LAST word STARTS output" sentence in D2 (`0029-audio-dma.md:83-84`), keeping F-AU14c's terminal-count half intact.
2. **M-12** — record SRC-6 in D2's 101→010 row, in SRC-5's own shape, so the normative table states the machine the model implements.

**Four conditions due with the same revision:**

3. **M-13** — state SRC-6's decrement with its `/lenfin` (and `AUDxDAT`) gate.
4. **M-14** — narrow the cadence claim to N ≥ 3 and derive the N = 2 case explicitly, in F-17's style.
5. **M-15** — carry D9's re-raise and its ordering pin into the design's §3, or delegate to D9 there as §3 already delegates arcs to D2.
6. **m-11 … m-16** — the six one-liners: `dmasen`'s set-point; the record's F-AU4; node0013's load-bearing clause; §3's duplicated sentence; item 3's scratchpad citation; D9's `ptr := A` bracket.

**Unchanged and still Francesco's, not this Gate's:** the Exec-Architecture v1.4 §25 principle ratification and the ADR-0008 re-pointing acknowledgment, both recorded as suspended at his instruction. D8 continues to state the review half correctly and keep the ratification half separate.

## Files

- **Archive this review, unmodified, at:** `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/gate2_review_attempt4.md`
- Reviewed: `/home/francesco/projects/Aminds/docs/adr/0029-audio-dma.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/audio_dma_design.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/research_audio_dma_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/R0413_Audio_DMA.md`, `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`
- Evidence generated (scratchpad, not repository files): `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2d/sim4.py` (the independent simulator), `.../g2d/drive.py` (traces), `.../g2d/check.py` (the four claims plus the three counterfactual variants), `.../g2d/chain.py` (item 5's chaining execution); cross-checked against attempt 3's `.../g2c/simlib.py`. Primary text read from the AHRM cache at `.../scratchpad/ahrm_full/` (node0013, node016B, node00F2, tags stripped).

---

**Summary for the parent session:** verdict **PASS WITH CONDITIONS**, not a gate-pass — Francesco approves. B-5 and B-6 are genuinely repaired (confirmed by an independently written simulator that agrees event-for-event with the predecessor's). Six new findings, all editorial: two block Gate 3 (**B-7** — the retracted block-done sentence still stands inside D2's normative block; **M-12** — SRC-6 is missing from D2's 101→010 row, so the binding table still specifies Variant A), four are due with the same revision (**M-13** SRC-6's missing `/lenfin` gate, **M-14** the cadence is false at the N = 2 it claims, **M-15** the design's §3 never states D9, **m-11…m-16**). No decision is reopened; no test vector changes. Archive path: `releases/R0413_Audio_DMA/docs/gate2_review_attempt4.md`.