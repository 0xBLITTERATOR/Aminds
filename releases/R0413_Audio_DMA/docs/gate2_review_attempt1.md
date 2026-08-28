<!-- R0413 Gate 2, first attempt - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Four blockers: F-1 a napnav inversion in the F-AU5 transcription (proven at 16x); F-2 the exit-arc provenance false (the figure literally prints perfin*NOT(AUDxON + NOT AUDxIP) - same answer, honest transcription owed); F-3 Gate 0 reopened - 19 image-only nodes, Figure 6-9 never read, I-10 resting on an unsourced comment, circular with I-9; F-4 the interrupt derivation/tick ordering undecided against ADR-0023 D3. Plus F-5..F-18. The F-3 repair (fetching and reading Figure 6-9) then uncovered the GRID ANCHOR ERRATUM recorded in the research record - larger than this review's own findings. -->

# R0413 — Audio DMA — Gate 2 Architecture Review (attempt 1)

**Model:** Opus (`gate-architecture-review` frontmatter default). The Machine Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24) and does not apply; `/home/francesco/projects/Aminds/.claude/settings.json` carries no model pin. Gate Model Policy rule 13 is satisfied: escalated release → Gate 2 and Gate 3 on Opus. No fallback was observed.

**Verdict: FAIL.** Recommendation to Francesco, not a gate-pass. Four blocker-grade findings; one of them (F-3) cannot be repaired inside Gate 2 and sends the release back to Gate 0.

---

## 0. What is genuinely new

Confirmed, not re-litigated. R0413 introduces a **third engine class**: four per-channel state machines clocked at CCK that *raise requests* and consume a fixed odd slot each, with internal period/length counters. Prior engines are window-derived (bitplane, R0410), instruction-driven (Copper, R0411) or beam-positional (sprites, R0412). Three surfaces have no precedent in the repository:

1. **An engine whose transitions are driven by an internal free-running counter**, not by beam position or by a fetched instruction.
2. **An engine that both writes and READS `intreq`** — `AUDxIR` out, `AUDxIP` in. No prior engine reads the interrupt latch. This is the first bidirectional coupling between Paula's interrupt block and a DMA engine.
3. **A register-to-register dataflow between two instances of the same component** (attach: channel *x*'s fetched word lands in channel *x+1*'s period/volume back-up latch).

(1) and (3) are handled adequately by the draft. (2) is not — see F-4.

---

## 1. Mechanical run of `GATE0_RESEARCH_PROTOCOL.md`

Executed against the record, not read off it.

| check | result |
|---|---|
| **A-i** search shown across the full corpus | **PASS with qualification.** I re-ran all sixteen sweep patterns over the 745 nodes: fifteen counts reproduce exactly; `AUD.{0,2}DAT` is **7**, not the record's 5 (the extra two are node0011 and node01AC, both already dispositioned — the union is unaffected). I additionally swept every Figure 5-8 signal name the release decides on and the record did *not* search (`napnav`, `pbufld`, `penhi`, `percntrld|lencntrld|volcntrld`, `dmasen`, `intreq2`, `AUD.{0,2}AV\|AUD.{0,2}AP`, `AUD.{0,2}IR\|DR\|DSR`, `ATPER\|ATVOL`, `USE0V1…`, `DMAF_AUD`, `attach`, `modulat`, `back-up`, `state machine`): every one resolves inside the 209-node union or to demonstrable false positives (`AUD.{0,2}EN` → node028C/028D "Intended **Aud**i**en**ce"; `back-up` → node011D "backup buffer", blitter chapter). No Family-A miss from the *text* sweep. |
| **A-ii** every returned node dispositioned | **PASS for text; FAIL for images.** I extracted the record's 209 table rows and diffed them against the computed union: `comm -23` empty, `comm -13` empty — an exact match, zero drift. That is the strongest disposition table this milestone has produced. It is also, by construction, blind to the five image-only nodes of the audio chapter — see F-3. |
| **A-iii** completeness claim shown, not asserted | **PARTIAL.** The 745-node closure is *inherited* from R0412's blind review, not re-shown. That would be acceptable were the claim true; it is not true for figures (F-3). |
| **A-iv** page count vs text layer; imageless pages named and read | **FAIL.** A-iv fired for **one** figure. The audio chapter contains **five** image-only `.pic` nodes — node02D7 (Fig 5-1), node02D8 (Fig 5-2), node02DA (Fig 5-3), node02DB (Fig 5-4), node02DC (Fig 5-8). Only node02DC was fetched. The other four appear nowhere in the record. |
| **A-v** no bare "the sources do not state X" | **PASS.** ADR Alternative D states the adjacent evidence (the "about 14 clock cycles" sentence) before claiming silence on per-state CCK placement. |
| **B-i** single-source claims name the independent evidence | **FAIL.** I-10 — see F-3/second half. |
| **B-ii** disagreements name *why* the winner wins | **FAIL.** Three live divergences unresolved — see F-8. SRC-4 is handled correctly. |
| **B-iii** a count is not a resolution | **PASS.** The record explicitly says "two independent anchors, no counting." |
| **B-iv** a recorded outlier stays recorded | **PASS.** F-13's parity resolution is respected (audio rides the odd class); I-10 is correctly flagged as I-9's analogue. |

---

## 2. Findings

### F-1 — BLOCKER. F-AU5 inverts `napnav` on the 011→010 action list

The record transcribes `AUDxIR if (/napnav & /AUDxON)`. The figure prints **`AUDxIR if napnav & /AUDxON`** — `napnav` is *not* overlined.

Execution: I decoded `fig5_8_audio_state.png` with a stdlib PNG reader, cropped x 846–896 / y 526–582 and scaled 16×. The bar over line 2's `AUDxON` is unmistakable and clearly separated from line 1; the space above line 2's `napnav` is clean background. The two other uses of `napnav` on the same arc pair — `AUDxDR if (AUDxON & napnav)` and `AUDxIR if intreq2 occurred & AUDxON & napnav` — are un-negated in both the figure and the record, so the record is also internally inconsistent.

Why it matters: the glossary defines `napnav` = `/AUDxAV·/AUDxAP + AUDxAV` — "**Condition for normal DMA and interrupt requests**". In ordinary manual mode (no attach) `napnav` is TRUE. Under the record's `/napnav`, the everyday interrupt-driven word interrupt would **never fire**, contradicting node00F2's own prose ("Interrupts are generated on every word transition (011->010)") and contradicting the complementary 010→011 arc `AUDxIR if (AUDxAP & /AUDxON)`.

The design propagates the error verbatim: `audio_dma_design.md:88` — "per-WORD interrupts (011→010 with /napnav·/ON per the arcs)". Acceptance suite item 7 would be written to assert the inverted condition.

**Repair:** correct F-AU5 to `AUDxIR if (napnav · /AUDxON)`; correct the design's §5 item 7; re-verify the remaining bracket contents arc by arc at ≥10× against the image before any of them becomes binding.

### F-2 — BLOCKER. The exit-arc answer is right; its stated evidence is false

The record resolves 011→000 as `perfin · /AUDxON · AUDxIP` and justifies it thus: *"the exit label's apparent second overline-plus ('+ /AUDxIP') is the ARC LINE passing above the rotated text; the reading is fixed by COMPLEMENTARITY … and by the node's own prose … two independent anchors."*

That story is wrong, and the correct reading is better than the story.

Execution: I de-rotated the label about (345, 628) at 46° and rendered it at 7× (`derot_full46.png`), then split it at 14× (`lab_left.png`, `lab_right.png`), and dumped raw pixels at x 418–446 / y 726–752. The figure literally prints

```
( perfin · ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
           ( AUDxON  +  ‾AUDxIP‾ ) )
```

— a **grand negation bar spanning `AUDxON + AUDxIP`**, plus a second, shorter bar over `AUDxIP` alone. The operator is a `+`, not a `·`: I rendered the 011→010 *continue* label the same way (`cont_68.png`, de-rotated at −68°) and it reads `(perfin · (AUDxON + ‾AUDxIP‾))` with a glyph-identical `+` and no bar over `AUDxON`. The draftsman wrote the exit as the *literal complement of the continue cause*:

`perfin · /(AUDxON + /AUDxIP)` = `perfin · /AUDxON · AUDxIP` — De Morgan, no ambiguity, no artifact.

So there was never a print ambiguity to resolve. The record invented one, explained away the `+` and the inner bar as scan noise, and misidentified the outer negation bar — the load-bearing mark — as "the arc line". A future reader checking the figure will find `+ /AUDxIP` exactly where the record says it isn't, and will conclude the record misread the source.

Under B-i/B-ii the resolution must name the *actual* authority. Here the strongest anchor available — the direct reading — agrees, and was discarded.

**Repair:** replace F-AU5's exit-arc entry with the literal transcription plus the one-line De Morgan step. Delete the artifact claim. Delete the "print ambiguity resolved at 3× magnification" language from ADR-0029's status block, `R0413_Audio_DMA.md` Gate 0 line, and the commit message's claim.

### F-3 — BLOCKER. Figure 6-9 has never been read, and I-10 rests on the project's own unsourced comment

Two halves of one repair.

**(a) The corpus is text-complete, not source-complete.** `grep -l 'Hard_Pics' *.html` returns **19** nodes whose entire content is an un-fetched GIF. Exactly one — node02DC, this release's — has ever been fetched. The milestone state file's standing claim that "the three completeness errata can no longer recur against this source" is false for every figure in the manual. The set includes **node02D4 = Figure 6-9, DMA Time Slot Allocation** — the figure the fixed grid (R0395), the F-13 parity resolution, I-9 and now I-10 all rest on. `GATE0_RESEARCH_PROTOCOL.md`'s own Family-B founding text cites "the manual's own Figure 6-9" as what settled F-13; the figure itself was never opened. This is A2 (survey by text layer) at corpus scale.

**(b) I-10 has no source.** The record grounds "channels 0-3 in order" in "R0395". R0395's own specification says the opposite of what is being borrowed: `specs/fixed_slot_grid_semantics.md` S-4 — "Counts plus the parity rule determine refresh, audio and sprite outright" (the *region*) — and S-5 — "The hypothesis is discharged **without the figure being read again**." node012B says only "4 cycles for audio DMA (2 bytes per channel)". The per-channel assignment exists nowhere but in the frozen comment `include/aminds/am_chipset.h:824` — `/* $10-$17, four slots, channels 0-3 in order */`, an editorial addition with no citation. R0412's I-9 then cited *that comment* as corroboration ("audio's own 'channels 0-3 in order'"), and R0413 now cites I-9's shape back. The corroboration is circular, and the loop closes on an unsourced comment.

This is directly load-bearing: `audio_dma_design.md:71` makes the assignment an acceptance assertion ("$11 for ch0 … $17 for ch3"). (Aside: it cannot be asserted "against `am_chipset_slot_class`" — that function returns the class, never the channel.)

**Repair — Gate 0 re-entry, not a Gate 2 edit.** Fetch `node02D4.gif` (Figure 6-9) and the audio chapter's four unfetched figures (node02D7, node02D8, node02DA, node02DB); read Figure 6-9 at magnification at the `$11–$17` region. Then either promote I-10 to a transcription, or record explicitly that Figure 6-9 was read and does *not* label the channels — which is precisely the trigger I-9's own register row already names ("a legible Figure 6-9 re-read at the region"), and which would discharge it for both releases at once. Add the four audio-chapter figures as dispositioned rows. Record the corpus-level gap (19 image-only nodes, 1 fetched) as a milestone row with owner and trigger. I attempted the fetch myself; this environment has no network (`curl` → HTTP 000), so it belongs to the invoking session.

### F-4 — BLOCKER. The interrupt derivation and the tick ordering are not decided

ADR-0029 D2: *"`aud_tick`, in `am_chipset_tick` after `spr_tick`; ordering relative to bpl/cop/spr FREE … stated per §16.4."* Design §3: *"AUDxIR → the existing INTREQ set path (**derive tail reused**)."*

There is no derive tail at that placement. `src/machine/am_chipset.c` has exactly two derivation points, and the first is *before* the engines:

- line **2349** — `derive_ipl(chipset);` inside the CIA/VERTB block;
- line **853** — the tail of `am_chipset_custom_write` (the route a Copper MOVE into INTREQ takes);
- engines follow at **2371** `bpl_tick`, **2389** `cop_tick`, **2417** `spr_tick`.

The code's own comment at 2353–2362 states the invariant R0413 is about to break: bpl_tick "sits LAST because it is INDEPENDENT of everything above it … **it touches no interrupt input**, so no derivation ordering can be disturbed by where it goes, and ADR-0023 Decision 3's 'exactly two derivation points' stays true with nothing to check." Audio is the first engine that *is* an interrupt input. Placed after `spr_tick` with the VERTB-style direct `intreq |=`, it reaches neither derivation point and the presented IPL is one colour clock stale — an undisclosed timing compression on the interrupt path.

Three lawful choices exist and the ADR picks none: (a) run `aud_tick` *before* the derive block and feed `changed` — architecturally available, since audio's slots ($11–$17) are below `AM_CHIPSET_DDF_MIN` ($18) and it never needs `bpl_claimed`; (b) route AUDxIR through `am_chipset_custom_write` (the Copper's route), which keeps ADR-0023 D3 true but makes the new statement "hardware sources may use the program write path"; (c) add a third derivation point and amend ADR-0023 D3 explicitly.

The "ordering is FREE" claim is separately unsupported. It is argued from slot disjointness, but the shared state is `intreq`, not the slot. `cop_tick` can MOVE into INTREQ on an even CCK; `AUDxIR` fires on `perfin`, which is period-driven and lands on *any* CCK, even included. Order therefore decides the resulting register value. The reverse direction is also new and unstated: `AUDxIP` is **read** from the live INTREQ each CCK, so a CPU or Copper INTREQ write changes an audio channel's next transition. §16.4 asks for both halves of an ordering to be stated; R0410, R0411 and R0412 each did so in the source. R0413 does not.

**Repair:** make the placement a numbered decision with its reason; state the ordering contract in both directions in the §16.4 shape the three prior engines used; state explicitly whether ADR-0023 D3 survives unamended and why.

### F-5 — BLOCKER. The attach delivery instant is specified wrong

node00E7, verbatim: *"The data words from the modulator channel are written into the corresponding registers of the modulated channel **each time the period register of the modulator channel times out**."* The figure agrees and localises it: `pbufld1` on 011→010, `pbufld2` "only during 010→011 with attach period"; node00F2 — "In attach volume, requests occur … on the 011->010 transition. In attach period, a set of requests occurs on the 010->011 transition."

The record's F-AU8 gets this right. ADR D2 and the design do not:

- ADR D2: "a modulator channel's **arriving** data word is DELIVERED to the NEXT channel's volume latch / period latch";
- design §3: "the modulator's **arriving word** → channel x+1's `aud_vol` store … both: alternate volume/period **per arrival**".

In DMA mode arrival happens at the audio slot ($11+2x); `pbufld` happens at the period-timeout transition, up to a full period later — hundreds of CCK at the manual's own 447. Since the ADR states this dataflow is "decided HERE" and binds the future Denise-era audio work, the wrong instant would propagate.

Two supporting confirmations, both sound and worth keeping: the delivery target is right — the glossary's `percntrld` is "Reload period counter from back-up latch typically written by processor with AUDxPER (**can also be written by attach mode**)", so writing `aud_per`/`aud_vol` (the back-up latches) via the decode table's own stores is exactly correct; and the alternation, channel-3 semantics and word formats match node0012's NOTE and Table 5-4/5-5 exactly.

**Repair:** specify delivery at `pbufld1` (011→010) for attach volume and `pbufld2` (010→011) for attach period, quoting node00E7's sentence. Note that "register-observable" means observable in model state, not to the emulated program — AUDxVOL/AUDxPER are W-only.

### F-6 — MAJOR. Delegating the normative arc spelling to the research record is a specification gap

`audio_dma_design.md:31` — "F-AU5's transcription is the specification … the record is normative". Three objections, in ascending weight:

1. **Authority.** Manifest §11.1 orders Manifest → Release Document → Approved Specifications → Acceptance Tests → Implementation. A Gate 0 research record is none of these. R0412 did not do this: the git log records "ADR-0028 Accepted subject to ratification; **binding Gate 3 spec S-1..S-6**". The precedent is a numbered spec, not a delegation.
2. **Fitness.** F-1 shows the record contains at least one demonstrable inversion and F-2 a false provenance. It is not fit to be normative unverified.
3. **The stated goal is not achieved.** There are already three spellings that disagree: the record's arc list, ADR D2's prose paraphrase ("continue = perfin · (AUDxON + /AUDxIP); exit to idle = perfin · /AUDxON · AUDxIP"), and the design's own §3 paraphrase. "One spelling" is the reason given for the delegation, and the delegation did not produce one.

**Repair:** lift the verified arc table into ADR-0029 (or a numbered spec section) as the single binding text; have the record cite it, not the reverse.

### F-7 — MAJOR. This Gate 2 owes ADR-0008's HAL disposition, and the artifacts schedule only half of it

`CUSTOM_CHIPSET_MILESTONE_STATE.md:205-209` records **two** obligations at Paula: *"**ADR-0008's HAL-interface Gate 2 fires at Paula**, and the multi-core principle (Exec Architecture v1.4 §25) is due for ratification no later than that Gate."* ADR-0029, the release document and the record all carry only the second, and label it "the ADR-0008 Exec-Architecture principle ratification" — fusing a review obligation that is *this Gate's* with a ratification that is *Francesco's*.

I discharge the first here, since it is mine: **ADR-0008's trigger has not fired at R0413.** Its Future Implications name "the first Release that gives a real emulation-core component … an actual reason to call a platform service". R0413 gives audio no output device; the DAC path is stored-not-consumed (`aud_outbuf`, `aud_vol`) and no HAL entry point is called. The deferred abstract HAL interface therefore stays deferred, correctly, and Manifest §14.4 is not yet engaged. The trigger must be **re-pointed, not silently carried**: it now belongs to the release that gives audio a physical output — the same release SRC-4's stereo-side conflict is deferred to. Recording that pairing is worth more than either row alone.

**Repair:** ADR-0029 gains an explicit ADR-0008 paragraph with that disposition and the re-pointed trigger; the milestone register gains the row with owner and trigger; the ratification hand-off to Francesco is stated separately, as his.

### F-8 — MODERATE. Three source divergences unresolved (B-ii)

Each is real, each is one sentence to fix, and none is named anywhere in the record.

**(a) The latch interrupt's instant.** node00E5's sequence puts the interrupt at step *c*, **before** step *d* ("Start retrieving audio data"); node00E4 says "immediately after the audio DMA channel has read the location and length registers". The figure puts `AUDxIR` on **001→101** — one fetch *later*, when the first word arrives. ADR D2 identifies the two without comment. They do reconcile — under `dmasen`, `AUDxDSR = AUDxDR · dmasen` means the back-up location copy happens *at* that first (restart) fetch, so "immediately after the copy" and "on the first arrival" are the same instant told two ways — but the reconciliation must be on the record, not inferred by the reader. Name the figure as the winner (a state diagram over a programming narrative) and state the bridge.

**(b) The block-done instant.** node016B: "when the last word in an audio data stream **has been accessed**". node00F2: "The request goes out just as the last word of the waveform **starts its output**." The record takes node00F2's and cites node016B in the same breath without noting they differ. Name it: the timing section beats the register-summary gloss.

**(c) The terminal count.** node00DD: "each time the register **counts down to 0**, another sample is retrieved." The glossary: "perfin — Period counter finished (**value = 1**)." The design chose `perfin` at 1 without naming the divergence. The tiebreak is the manual's own arithmetic in node00DE: 3,579,545 / 28,867 = **124** ticks per sample at the stated minimum period 124, so the effective interval must be exactly PER colour clocks — which `perfin`-at-1 delivers only if the value 1 is itself counted as one tick. State that, because it is an off-by-one on a cycle-accurate mechanism and it is what makes the 447 vector pass or fail.

### F-9 — MODERATE. CC-22 may be disclosing a compression that does not exist

node00F2: *"DMA requests and restart requests are transferred to Agnus once each horizontal line, and the data comes back about 14 clock cycles later."* The record and ADR read the 14 clocks as a skew *after* the slot, and disclose the model's same-CCK delivery as compressed.

There is a second reading the record never states. The audio slots are hpos $11–$17 = 17–23. A per-line request transfer near the top of the line plus ~14 colour clocks lands **on the audio slots**. On that reading the sentence describes request-transfer → slot latency, the model's "serve at the slot, deliver the same CCK" is *exact*, and nothing is compressed. Over-disclosure is safe; mis-describing the source is not, and CC-22 currently asserts a simplification the source may not support.

**Repair:** state both readings and why the conservative row is kept anyway; sharpen the row's observable and its trigger accordingly. The pairing with H-M7's 3-CCK pin (ADR "Future implications") is good and should stay.

### F-10 — MODERATE. The main-loop disable path is misdescribed, and item 6 will fail as written

`audio_dma_design.md:88` — "mid-block disable → the machine's own exit paths (001/101 on /ON; **the main loop completes its word**); re-enable restarts from the top". The main loop does **not** exit on `/AUDxON` alone: the arc requires `perfin · /AUDxON · AUDxIP`. With AUDxIP clear the machine stays in the loop indefinitely and re-enable does *not* restart. Acceptance item 6 asserts the restart unconditionally and would fail on any machine whose interrupt was never left pending.

The F-AU9 claim itself is defensible and, once stated properly, elegant: the exit can only occur at 011→010, i.e. at a **word** boundary = two sampling periods — which is precisely node00E1's "less than two sampling periods … it may stay on and thus continue". That is the derivation, and it should be written down, together with its dependency on AUDxIP.

### F-11 — MODERATE. The state enum's encoding is undecided, and Alternative B depends on it

ADR D1 writes `IDLE/DMA_START(001)/FIRST_DISCARD(101)/OUT_HI(010)/OUT_LO(011)` — but never says whether the enum's *values* are the figure's `sq2-0` codes (0,1,5,2,3) or a sequential 0..4 with the codes as annotation. It matters both ways: if the enum is `sq2-0`, representing 100/110/111 costs nothing and Alternative B's rejection ("adds dead states the enum would have to name") collapses; if it is sequential, `aud_state` stops being the hardware's own state register, which is a fidelity cost that must be named under §7.3's first priority. CC-23 pins only IDLE = 0.

**Repair:** decide the encoding explicitly. Under Historical Fidelity the figure's own `sq2-0` codes are the stronger choice, and they make the three unused states *unreachable* rather than *unrepresented* — a cleaner statement than the current one.

### F-12 — MINOR. ADR and design disagree on the state field list

The design's §1 table carries **13** fields per channel; ADR D1 enumerates **12** and omits `aud_dmasen` — which ADR D2's own fetch text then uses ("With `dmasen` (restart) pending: `aud_ptr := aud_lc` FIRST"). The Consequences blast radius ("12 fields ×4 + adkcon") is wrong on the design's own shape. §15.6 requires every state element to have an enumerated owner, and the determinism argument rests on the memcmp covering exactly the enumerated set. Either add `aud_dmasen` to D1 and correct the count to 13, or decide to derive it from `lenfin` per the figure's NOTE ("Except for this case, dmasen is true only when LENFIN=1") — a legitimate alternative, but a decision, not an omission.

### F-13 — MINOR. ADKCON's non-audio bits are mis-owned

ADR D1 and F-AU2 assign "bits 8-14" to "the disk release". node0012's table (verified in full) and node0060's own title — "Audio, **disk, UART** control" — put bit **11 = UARTBRK** with the serial release, not the disk release. Per the residual-ownership convention, a row whose owner is wrong for one bit is a row that will not fire. Split it: 14-13, 12, 10, 9, 8 → disk; 11 → serial UART.

### F-14 — MINOR. The location mask is unnamed

ADR D1 / design §1 say "18-bit mask". Read literally that is $3FFFF, which is wrong. The project's frozen convention is `AM_CHIPSET_BPL_PT_MASK = 0x0007FFFE`, documented at `include/aminds/am_chipset.h:456` as "bits 18:1, bit 0 forced 0". Name the constant and reuse it for both `aud_lc` composition and `aud_ptr += 2` — Smallest Correct Change, and it prevents a second spelling of one number.

### F-15 — MINOR. The casualty prediction is right in kind, incomplete in extent, and unlocated

The prediction ("test_agnus_skeleton's $FFFF/$83FF DMACON writes now also set AUDxEN … the sweep must check the interrupt suites too") is correct and well-reasoned, including the observation that no line-0 suppression exists for audio. Two gaps:

- **The specific assertion is nameable now.** `tests/machine/test_agnus_skeleton.c:836` writes `DMACON := $8000|$07FF` (AUD3-0 set), then elapses a full frame; line **848** asserts `bus_read16(&m, REG_INTREQR) == VERTB_BIT` **exactly**. With aud_len/aud_per/aud_lc all zero, each channel runs 000→001 (request) → fetch at its slot from address 0 → 001→101 with `[AUDxIR]`, latching INTREQ bits 7-10. That assertion breaks. (`paula_level(&m) == 0u` at line 748 survives: INTENA's individual bits are clear. Line 1041's `INTREQR == 0x0000` is on a fresh machine with DMACON 0 and is safe.)
- **A second live site is unnamed.** `tests/machine/test_sprite_dma.c:2000` writes `DMACON := 0xFFFF` and drives to hpos $40 on line 0 — R0412's own casualty regression guard. Its `quiet` predicate covers only `spr_*`, so it still passes; but its comment ("no pointer moves, no register is written, **no memory is read into anything**") stops being true of the machine, and the guard's stated shape ("the shape of the two live DMACON sites in test_agnus_skeleton") is no longer the whole set.

I confirmed by sweep that these are the **only** two sites: no other test in the tree writes a DMACON value with bits 3-0 set.

### F-16 — MINOR. Two distinct worked examples are fused

`audio_dma_design.md:81-84` pairs "the 447-period worked example — node00DF's own number" with "the manual's 16-word sine table (node00DA) end-to-end". They are different examples. node00DF's 447 produces 1 kHz from **eight samples / four words**, and node02D9's `sinewave.asm` — the correct end-to-end Gate 3 vector — is exactly that: `AUD0LEN #4`, `AUD0VOL #64` ($40, bit 6 = force max), `AUD0PER #447`, eight bytes of data, `DMACON = SETCLR|AUD0|MASTER`. node00DA's table is 16 words / 32 samples; at 447 it yields 250 Hz, not 1 kHz. Keep them as two vectors.

### F-17 — MINOR. LEN = 0 and PER = 0 are unspecified, and are exactly what the sweep exercises

The casualty machines have every audio register at zero. Per the figure, `lenfin`/`perfin` fire at value **1**, so a counter loaded with 0 wraps to $FFFF and runs 65,536 counts. That makes the casualty tame (each channel takes ~65,535 CCK per sample after two fetches) — but it is a derived behaviour, not an obvious one, and No Magic wants it written down before Gate 3 discovers it.

### F-18 — MINOR. Housekeeping the register conventions require

- Sweep table: `AUD.{0,2}DAT` is 7, not 5 (union unaffected).
- Residual rows without owner **and** concrete trigger: **I-10**, **CC-23**, the DAC-path stored-not-consumed bundle, and the ADKCON non-audio bits. CC-22 and SRC-4 are correctly formed; the others must match them.
- ADR D1 carries an authoring artifact into a document meant to be ratified and "understandable independently from the original author" (§7.5): *"the 65-level encoding is Denise-. no: DAC-side, stored"*. Also "(the disk release's — row)". Clean both.
- Numbering is otherwise correct and in sequence: CC-21 → **CC-22/CC-23**, I-9 → **I-10**, SRC-3 → **SRC-4**.

---

## 3. What the draft gets right (verified, and worth not re-opening)

- **Register map.** node0060 and node0012 confirm base $0A0+16x, all six per channel W-only, LCH/LCL in the **A** column and LEN/PER/VOL/DAT in **P**, ADKCON $09E W / ADKCONR $010 R, 18-bit location "not a pointer register", AUDxPER "minimum period is 124 color clocks", AUDxVOL bit 6 forces max over 64 levels = the 65-level encoding. 24 + 2 = **26 selects**, correct.
- **The grid.** `am_chipset_slot_class` returns `AM_SLOT_CLASS_AUDIO` for odd CCK in $11–$17 and `FREE` for every even CCK. The structural no-denial argument holds exactly as for sprites: the CPU/Copper/Blitter class is even, audio is odd, so audio denies nobody. node012B's "If a device does not request one of its allocated time slots, the slot is open for other uses" does not disturb it — no Blitter exists.
- **The DDF corollary.** `AM_CHIPSET_DDF_MIN = 0x0018` and `bpl_ddf_window` clamps `start` **upward** only, so no bitplane cell can ever reach $11–$17. The claim that R0412's corollary protects audio "by the same arithmetic" is exact.
- **Interrupt wiring.** node016B confirms AUD3–AUD0 = bits 10–7, level 4, "audio block done" (automatic) / "data register ready" (manual). `k_intreq_bit_level[7..10] = 4` has existed since R0407. No INTENA/INTREQ change is needed — correct.
- **No bus / trace / arbiter change.** Verified: every engine reads via `am_memory_storage_read16` directly (overlay-blind), never through the bus, so no trace or arbiter surface is touched. Consistent with R0410–R0412.
- **`machine_state_equal`.** Eleven test files carry it; the chipset memcmp covers new fields for free, as at R0412.
- **The arc transcription, where I checked it.** 000 self `[percntrld]`; 000→001 `(AUDxON)` `[lencntrld, AUDxDR, dmasen, percntrld]` with the dashed NOTE leader; 001→000 `(/AUDxON)`; 001→101 `(AUDxON · AUDxDAT)` `[AUDxIR, lencount if /lenfin]`; 101→010 `(AUDxON · AUDxDAT)` `[volcntrld, percntrld, pbufld1, AUDxDR if napnav]`; 010 self `[percount]`/`[penhi]`; 000→010 `(AUDxDAT · /AUDxON · /AUDxIP)`; the 011→010 lencntrld/lencount/intreq2 triple with its `/lenfin` bar; `AUDxIR if intreq2 occurred & AUDxON & napnav`. All correct. F-1 is the one inversion.
- **The pipelining discard**, the direct-mode entry as an arc of the same machine rather than a special path, and the rejection of Alternative A (a "block player") are all well argued and match node00F2's own presentation.
- **SRC-4** is recorded correctly and correctly not modelled.

---

## 4. Priority order (§7.3) and boundaries

**Historical Fidelity** — the release's ambition (transcribe the source's own machine) is right, and Alternative A's rejection is the right call. But fidelity is what F-1, F-2, F-5 and F-8 damage: an inverted signal, a fabricated print artifact, a delivery instant a full period early, and three unweighed divergences. Fidelity is the first priority and it is where the draft is weakest.

**Architectural Correctness** — F-4 is the fault: a new interrupt producer/consumer inside the engine chain, with the derivation point and the ordering both unstated and an existing ADR's invariant left un-checked.

**Maintainability** — F-6: putting the binding spelling in a Gate 0 artifact, outside §11.1's chain, is a maintainability decision that also costs correctness.

**Reproducibility** — well served. `machine_state_equal` covers the new state for free; the casualty prediction exists and is directionally right; determinism is an explicit suite.

**Performance / Development Convenience** — not engaged. Nothing in the draft trades fidelity for either. Good.

**Boundaries touched, explicitly:**

| boundary | touched | assessment |
|---|---|---|
| §14.2 Layer Responsibility | yes — engine lives in the chipset layer, reads storage directly | consistent with R0410–R0412; no layer bypassed |
| §14.3 No Leakage | no | no platform detail enters the model; the DAC path is deliberately stopped at `aud_outbuf` |
| §14.4 HAL Boundaries | **yes, by omission** | ADR-0008's trigger has NOT fired; the disposition is owed and missing (F-7) |
| §15.6 State Ownership | yes — 12/13 new fields ×4 plus `adkcon` in `am_chipset_t` | owner correct (chipset owns DMA state); enumeration inconsistent (F-12) |
| §16.2 Component Isolation | yes | audio is independently testable and observable through slots, counters, INTREQ and the attach stores; no new interface |
| §16.3 No Hidden Coupling | **yes, and inadequately handled** | first engine that reads `intreq`; the INTREQ→state-machine dependency and the Copper/CPU↔audio interaction on `intreq` are not made explicit (F-4) |
| §16.4 Communication Model | **yes, and inadequately handled** | the ordering contract is asserted "FREE" on an argument that does not cover the shared register (F-4) |

---

## 5. Does this need a new ADR? (§7.5)

**Yes — the release cannot proceed without one, and ADR-0029 is the right ADR, not a wrong one.** A third engine class, four new state machines, twelve-to-thirteen new state fields per channel, a new register-to-register dataflow between component instances, and the first engine that both reads and writes the interrupt latch: each of those alone clears §7.5's bar. Rejecting the ADR would be indefensible.

What ADR-0029 is missing is not a decision it made wrongly but decisions it did not make: the tick placement and derivation route (F-4), the attach delivery instant (F-5), the state encoding (F-11), the dmasen field (F-12), and the ADR-0008 disposition (F-7). Its five alternatives are genuine and well-argued; Alternative D's refusal to invent a 14-clock model is exactly right under §6.4, subject to F-9's second reading being stated.

No **second** ADR is required. **ADR-0023 Decision 3** must be re-affirmed or amended in writing by whichever route F-4 chooses — that is a paragraph in ADR-0029, not a new record.

---

## 6. Does anything change Gate 0 or Gate 1?

**Gate 0 — reopened.** F-3 requires primary-source work this review cannot do: fetch Figure 6-9 (node02D4) and the audio chapter's four unfetched figures, read Figure 6-9 at the `$11–$17` region, and re-disposition. F-1 and F-2 require the arc transcription to be re-verified against the image arc by arc. F-8 requires three B-ii resolutions. F-18's sweep count and residual rows are Gate 0 repairs.

**Gate 1 — reopened.** F-4, F-5, F-6, F-7, F-11, F-12, F-13, F-14 are ADR/design repairs. F-10, F-15, F-16, F-17 are acceptance-suite repairs.

**Gate 3 model:** ADR-0029's "Opus per rule 13" is correct and needs no change. Rule 13's third bullet (Fable for a single subtle finding) is **not** triggered: F-1 and F-2 are resolved here by direct image reading, and F-3's repair is a fetch-and-read, not an investigation.

---

## 7. Verdict

**FAIL** — recommended to Francesco for his approval, not a completed gate-pass. Final authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

The release's architecture is fundamentally sound: the engine class is correctly identified, the grid and DDF arguments are exact, the interrupt backbone reuse is right, the register map is verified clean, and the disposition table is the most rigorous this milestone has produced. This is not a FAIL of conception. It is a FAIL of the transcription that the design then made normative, plus one undecided architectural question and one unread primary source.

**Before Gate 2 can be re-attempted, all of the following must change:**

1. **F-1** — correct `AUDxIR if (napnav · /AUDxON)` in F-AU5 and in the design; re-verify every remaining bracket at ≥10× against the image.
2. **F-2** — transcribe the exit arc literally as `perfin · /(AUDxON + /AUDxIP)` with the De Morgan step; withdraw the "arc line artifact" claim from record, ADR, release document and commit message.
3. **F-3** — fetch and read Figure 6-9 (node02D4); disposition node02D7/02D8/02DA/02DB; resolve or explicitly re-record I-10 (and, with it, I-9's corroboration); record the 19-image-only-nodes corpus gap as a row with owner and trigger.
4. **F-4** — decide the `aud_tick` placement and the AUDxIR derivation route as a numbered decision; state the ordering contract in both directions per §16.4; state whether ADR-0023 D3 survives unamended.
5. **F-5** — specify attach delivery at `pbufld1` (011→010) / `pbufld2` (010→011), per node00E7 and node00F2.
6. **F-6** — move the binding arc table into ADR-0029 or a numbered spec (the R0412 S-1..S-6 shape); the record cites it, not the reverse.
7. **F-7** — carry ADR-0008's disposition explicitly (trigger not fired; re-pointed to the bare-metal audio-output release, paired with SRC-4), separately from Francesco's ratification hand-off.
8. **F-8** — resolve the three divergences with named authority.
9. **F-9, F-10, F-11, F-12** — state the second CC-22 reading; correct the main-loop exit condition and item 6; decide the state encoding; reconcile the field list.
10. **F-13 through F-18** — the minor repairs as specified, including naming the two casualty sites and the pointer-mask constant.

**Two items must reach Francesco with this review, and they are not the same item:** (a) his **ADR-0028 successor decision is not owed** — ADR-0028 was ratified 2026-08-28 and no ratification is currently outstanding; (b) the **Exec-Architecture principle ratification** (Exec Architecture v1.4 §25), which the milestone register schedules "no later than ADR-0008's Gate 2 at Paula", **is** owed and is his alone. This review discharges the *review* half of that schedule mark (F-7) and does not touch the ratification half.

**No repository file was modified by this review.**

This document should be archived, unmodified, at:

`/home/francesco/projects/Aminds/releases/R0413_Audio_DMA/docs/gate2_review_attempt1.md`

Supporting evidence generated during the review (not repository files): `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2audio/` — `derot_full46.png` (exit label de-rotated, 7×), `lab_left.png` / `lab_right.png` (14×), `cont_68.png` (continue label de-rotated), `napnav_bar.png` (16×, the F-1 proof), `union.txt` / `record.txt` (the A-ii diff).