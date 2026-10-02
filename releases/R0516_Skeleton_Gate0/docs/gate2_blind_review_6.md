# ADR-0063 / 0064 / 0065 revision 6 + Erratum E2 (proposed) — blind Gate 2, attempt 6 (2026-10-02): FAIL

Reviewer: a sixth subagent (Opus), given the Manifest, the proposed
Erratum E2, the decision note Francesco chose A from, the five earlier
reports with dispositions, the revision-6 drafts, the Reference's grant
loop, monitor and Blitter engine, the chipset ADRs, the Oracle's specs and
the Roadmap. **Its first sentence: "The pair mechanism itself is sound and
should not be revised again."** It traced the pair against `am_bus.c`
291–330 and 559–700 and `blt_tick` 7445–7520, found every input of the
pair produced earlier in the walk, and found no cycle in Copper → pair →
Denise. Seven blocking findings in three places — the erratum's
completeness (W1), the Copper's view of blitter-finished (W2), and the
error model ε (W3–W7) — eight conditions, nine minors.

## The author's reading, and the disposition (2026-10-02)

The structural change was right: the arbitration between the 68000 and
the Blitter is now exact and no reviewer disputes it. What remains is the
**Oracle's tolerance**. With the Copper, Paula's DMA requests and the disk
still outside the pair, the CPU observes four things one line late
(ADR-0065 D5's T_cop, T_copwait, T_fetch, T_latency); the resulting
displacement of its program time **accumulates** across the title unless
a wait absorbs it, and five reviews have shown that stating which waits
do so exactly is not decidable; with no reset the bound grows to fields
and the Frames rule near CPU events becomes empty (W3, W4); the
disk's and audio's latency has worst cases of hundreds of lines, not one
(W6); and a lag in CPU progress is not a lag in beam lines (W5). None of
this is a wording defect. The same blind spots can be **eliminated** by
moving the Copper, the audio DMA requests, the disk DMA and the
fixed-owner slot classes into the same process as the pair — the
Reference's bus loop kept whole, with Denise, Paula's output and the
peripherals as the line-granular independent processes — which makes ε
zero on everything but `CLXDAT` (two lines late through Denise's lag).
That is a second narrowing of v2.0's independence, and it is Francesco's
to make; the measured occurrence counts that inform it are being taken
from the Reference now (`decision_bus_process.md`, beside this file).

| finding | disposition |
|---|---|
| **W1** E2 leaves §13.5 (two sentences), §15.6, §17.3 (three places), §17.6 (first item, the Copper WAIT, the disk clause, `DSKLEN`, Paula's reload, the closing sentence), §18.3's last sentence, §20.3, §20.4, §34.6, the Timing Fidelity Doctrine and three Roadmap lines contradicting it | accepted — the replacement texts are adopted verbatim into E2's next revision, under whichever reading Francesco chooses next (several become simpler under the bus process) |
| **W2** the Copper's BFD `WAIT`/`SKIP` must see its own `BLTSIZE` of the line; a CPU-started blit earlier in the line passes it early by the blit's length; `SKIP` omitted | accepted — under the pair-only reading: published `BBUSY` OR the Copper's own `BLTSIZE`, `SKIP` added, the early pass disclosed with a term; under the bus process the Copper sees the Blitter exactly and the finding is moot |
| **W3** ε counted per stage while nothing resets it; the Progress bound multiplies one stage's ε by a multi-stage span | accepted — not an upper bound as written |
| **W4** by the ADR's own estimate B exceeds a field on most demo stages; the Frames rule near events becomes empty; T_cop counts writes with no effect; Reference-only counting unsound for timing-conditional terms | accepted — the vacuity is real and is the reason the bus process is put to Francesco |
| **W5** lines of CPU progress are not beam lines (open-slot rate varies 2–3×); Copper-started blits under nasty off not exact once B > 0 | accepted |
| **W6** `DSKLEN` one barrier late can miss a sync (≈ 272 lines to the next sector, a revolution on single-sync formats); an `AUDxLC/LEN` write in the reload's line plays the old buffer one more loop | accepted — the "≤ 1 line" worst case is withdrawn; both vanish under the bus process |
| **W7** "the register-write and interrupt-entry log `tools/refexport` keeps" — no such log exists (§6.4, Francesco's 2026-09-06 ruling) | accepted and **corrected at once** in ADR-0065 D5: "a log to be added to `tools/refexport` at Gate 1" |
| N1–N8, minors | accepted and carried: the pair's private line-end state and per-clock stepping (N1); the Copper's slot turned into a cell by a CPU write (N2); `COPCON`, `SKIP`, the extra polls (N3); the exporter log's contents (N4); CIA positions and R-SK4's additions (N5); the shared log's source ranks (N6); the Gate 0 document restated under E2 (N7); the Roadmap edits (N8); the tie-break's new meaning for coinciding CPU and Paula events, `CLXDAT`'s semantic (not temporal) effect, `SERDAT`/TBE, §4.4's wording |

---

## The report, verbatim
VERDICT: FAIL

The pair mechanism itself is sound and should not be revised again. It is ADR-0063 D1 (3), D3 and D5, and ADR-0064 D3–D4, with ADR-0065 D1–D4. Inside the line the 68000 and the Blitter run the Reference's grant loop and monitor (checked against `am_bus.c` 291–330 and 559–700, and `blt_tick` 7445–7520). Every input the pair needs is produced earlier in the plan walk: the Copper's claims, the audio and disk takes, the cell classes, and the position of a blit the Copper starts. `blt_finish` runs inside `blt_step` at a slot the Blitter has obtained (am_chipset.c 7193, 7276–7348), so no CPU event and no Blitter event ever share a position. The schedule Copper → pair → Denise has no cycle.

The FAIL has three sources:
- **ADR-0065 D5 (ε).** As written the bound is either not an upper bound (it is counted per stage while nothing resets it) or empty (the ADR's own frequency estimate makes it larger than a field).
- **Erratum E2.** It leaves at least eight Manifest sentences contradicting it.
- **ADR-0063 D1 (2).** One gap in the Copper's view of the blitter-finished state.

To re-attempt Gate 2, only D5, D6, D1 (2) and E2 need to change.

ERRATUM E2: Needs changes before it goes to Francesco. The sentences it amends are right. What it leaves untouched contradicts it. Replacement text:

- **§13.5 ¶1.** Replace *"the Copper before the CPU, both before Denise, which consumes the line one line behind — and the Blitter starts only at a barrier — plus the one cross-core wait §17.3 names, on a blit's output; no other wait exists."* with *"the Copper before the 68000–Blitter pair, both before Denise, which consumes the line one line behind; no cross-core wait exists inside a line (§17.3, Erratum E2)."*
- **§13.5 ¶3.** Replace *"the CPU, the Copper, the Blitter and the DMA budget are **separate processes**"* with *"the Copper, the 68000–Blitter pair (one process, Erratum E2) and the DMA budget are **separate processes**"*.
- **§15.6, last sentence.** Replace *"…plus its own buffered writes, and — for the CPU on a blit's output — the one wait §17.3 names."* with *"…plus its own buffered writes; the 68000 and the Blitter, one process (Erratum E2), share one buffer in slot order, each reading the other's writes as they are made, and no wait exists."*
- **§17.3, "What a component may observe", item (c).** Delete the example *"a blit's length from its size and the budget"*.
- **§17.3, "Interrupts within the line".** Replace *"the Blitter's its estimated completion"* with *"the Blitter's its completion slot inside the 68000–Blitter process"*.
- **§17.3, "At the barrier".** Replace *"and a CPU write after the blit's completion position wins, as on the hardware"* with *"each Blitter word at its own slot, in the slot order the 68000–Blitter process produced, as on the hardware"*.
- **§17.6, first disclosed items.**
  - Replace *"its writes and its reads of the beam are estimated from its own budget, so a CPU-driven effect may land displaced horizontally within its line or by one row at a line boundary"* with *"its writes and beam reads are displaced only through the in-line blind spots listed below, whose accumulated effect is bounded by the error model the Oracle uses (§17.8)"*.
  - Replace *"the per-slot interleaving of CPU and DMA (a per-line budget instead, with…"* with *"a slot plan fixed per line from published state and the Copper's writes, inside which the 68000–Blitter pair interleaves slot by slot (with…"*.
- **§17.6, the Copper WAIT disclosure.** Replace it with *"a Copper `WAIT` or `SKIP` with BFD clear resolving against the blitter state published at the barrier plus the Copper's own `BLTSIZE` writes of the line — so it resolves at the next line's start when the completion falls in its own line (a Copper-driven blit chain runs at most one blit per line), and does not wait for a blit the CPU started earlier in the same line"*.
- **§17.6, the disk visibility clause.** Replace *"the Blitter and the Copper not seeing the disk DMA's same-line chip-RAM writes"* with *"the 68000–Blitter pair and the Copper not seeing the disk DMA's same-line chip-RAM writes, nor the disk DMA theirs"*.
- **§17.6, add after the `DSKBYTR` clause.** *"a `DSKLEN` start taking effect at the next barrier, so that a sync word passing in the rest of the write's line is missed and the transfer starts at the next sync;"*
- **§17.6, the Paula clause.** Append *"…and a channel reload in the line of the write using the old pointer and length for one more loop"*.
- **§17.6, closing sentence (M4).** Replace E2's version with *"Each is bounded by the Oracle (§17.8). Outside the cases listed, the beam, the fixed display and audio DMA, the Blitter–CPU arbitration and the Copper's positions are exact, every Copper write honoured at the position the Copper makes it; the Copper's and the Blitter's chip-RAM reads see the barrier's image plus their own process's writes."* E2's own list already contains Copper and audio-DMA departures, so the unqualified version contradicts it.
- **§18.3, last sentence.** Replace *"their interleaving is not modelled"* with *"their interleaving is modelled inside the 68000–Blitter pair against a plan fixed per line, not across components"*.
- **§20.3.** Replace *"and does not interleave with DMA per cycle … charged per line, not per slot"* with *"each chip access granted the open slot the pair's rule gives it (§18.3), against a slot plan fixed per line that does not follow the CPU's own display-control writes within the line (§17.6)"*.
- **§20.4.** Replace *"which charges DMA stealing … as a per-line total rather than as individual bus cycles"* with *"under which DMA stealing, chipset priority and unavailable cycles are the slots the line's plan closes, the 68000's accesses granted slot by slot inside the open ones"*.
- **§34.6.** Replace *"the 68000's per-line budget and the Blitter's estimated completion are approximate"* with *"the 68000–Blitter pair's positions are approximate only through §17.6's in-line blind spots"*.
- **Timing Fidelity Doctrine (line 307).** Replace *"by closed-form estimate within the line"* with *"by the schedule and the pair's slot-exact walk within the line"*.
- **Roadmap edits.** E2 must also edit the diagram (line 232) and the table (line 258), which repeat "Copper, Denise, Blitter, Paula, CPU". It must restate line 303's *"not the 68000 at ≤ 10.5"*: the pair now carries the 68000 plus the Blitter's 11–16 % and competes with Denise's 27.3 for the critical path (§7.3 Performance).

PRIOR FINDINGS:

| finding | status | evidence |
|---|---|---|
| M1 trace contents | PARTIALLY MET | ADR-0065 D5 now describes `am_bus_trace_attach` correctly (cck, address, is_write, waits, steal_wait, e_wait; am_bus.h 340–377). But the "register-write and interrupt-entry log tools/refexport keeps" does not exist (refexport.c has no such log). The log as named also lacks what the terms need: Copper WAIT/SKIP-BFD state, Copper fetch addresses, the INTREQ value at entry, raise positions, disk sync positions (W7, N4). |
| M2 Progress mapping | PARTIALLY MET | "+1" at A_0 is added. Still not stated: which stage's ε applies at anchor k, and L for the last stage. Per-stage B with no reset is unsound across stages (W3). |
| M3 audio events | MET | ADR-0063 D6 emits `A` events with the bound for audio registers, `DMACON` audio bits and sample buffers; R0514 is amended as its own release. Soundness of the bound: see W6. |
| M4 E2 text | PARTIALLY MET | The closing sentence is amended but still claims exact audio DMA and Copper positions while E2's own list contradicts it. The "read before completion" part and the item (7) figures are MOOT. |
| M5 OS-mediated waits | MET | Rule stated: exec `Wait()` charged through the handler's entry. Decidable only once N4's log exists. |
| M6 magnitude trigger | PARTIALLY MET | R-SK8 sets 625. By the ADR's own estimate it fires on most demo stages, and its remedy is the resync apparatus revision 6 withdrew (W4). |
| m1 gap-sequence property | MOOT | Gap sequence gone. |
| m2 "private walk state" | MOOT | Gone. |
| m3 gap units | MOOT | Gone. |
| m4 5,600 lines | MOOT | Gone. |
| m5 `VHPOSR` wrap | MOOT | Resync (d) withdrawn. |
| m6 sprite range closed form; blit across VBLANK | PARTIALLY MET | The race part is moot. D6 (ii)/(iii) still say "a word … a sprite of the current display fetches" without the closed form from VSTOP. |
| m7 D1 (5) "a channel" | NOT MET | ADR-0063 D1 (5) still says "whether a channel is enabled", against ADR-0064 D1's display/sprite-only rule. |
| m8 E2 Paula as an extension | MET | Written as a replacement that extends the existing sentence. |

BLOCKING FINDINGS:

W1. **Erratum E2: incomplete.** §13.5 (two sentences), §15.6, §17.3 (interrupts, barrier, (c)), §17.6 (first item), §18.3 (last sentence), §20.3, §20.4, §34.6 and the Timing Fidelity Doctrine still say one of three things: an independent Blitter, an estimated completion, or a per-line, non-interleaved CPU charge. ADR-0065 D2 charges each access to its granted slot, so these sentences contradict both the ADRs and E2. Blocking: under §11.1 the Manifest outranks the ADRs, so the ADRs would implement against unamended text. Fix: the replacements listed under ERRATUM E2.

W2. **ADR-0063 D1 (2): the Copper's blitter-finished view.** "Resolves against the **published** Blitter state" has two consequences:
- **The Copper's own blit.** After a `BLTSIZE` the Copper itself wrote under `CDANG` in this line, published BBUSY is 0. Its next BFD-clear `WAIT` passes at once, and the Copper writes blitter registers into a running blit. That is the standard Copper-blit chain, now functionally wrong. It also contradicts §17.3 (b), "its own writes".
- **A CPU-started blit.** A blit the CPU started earlier in the line passes the Copper's WAIT early, by the blit's whole length, not ≤ 1 line late. No ε term covers this.

`SKIP` is gated by BFD too (am_chipset.c 4392–4522) and is not mentioned. Fix:
- The Copper's view is published BBUSY OR its own `BLTSIZE` earlier in the line.
- Add `SKIP`.
- Disclose the early pass and the one-blit-per-line chain in E2 (replacement above), with a term for the early pass bounded by the blit's length.

W3. **ADR-0065 D5: ε is not cumulative, yet no reset is claimed.**
- D5 says a displacement "persists until an external wait absorbs it" and claims no absorption. Yet B_stage = 1 + Σ counts only the stage's own occurrences. The displacement carried into a stage is never counted.
- The Progress bound `ceil(ε_stage·(A_k−A_0))` multiplies one stage's ε by a span that covers several stages. A dense early stage followed by a long, quiet later stage yields a bound below the displacement actually carried.
- Pairing at a found anchor realigns only to whole fields.

Not an upper bound, so blocking under §17.8. Fix:
- B(t) = 1 + Σ of occurrences from A_0 to t.
- Progress bound at A_k = ceil(B(A_k)/lines-per-field) + 1.
- Frames per-event bound = (B(event) − B(A_k)) + R_k, with the anchor residual R_k derived (≤ one field, argued from the found-anchor rule).

W4. **ADR-0065 D5 and R-SK8: empty on the acceptance set by the ADR's own estimate.**
- D5 cites the demos' Copper-control writes as "of the order of one per frame" to argue tightness. One per frame gives B_stage ≈ the stage's length in fields. That is 166–4260 lines for State of the Art's stages (`golden/state_of_the_art/stages.txt`); 5 of 9 stages exceed 625, and 6 of 9 exceed a field. Most of Capricorn One's stages exceed it too.
- A per-event span of bound + 2 rows covers the whole field once B ≳ 300, so the frame rule admits everything in any field with an event. R-SK8 would fire on the first `epsilon.txt`.
- T_cop also counts writes with no possible effect. A `COPxLC` write is only latched; it matters only within a line of a `COPJMP` or the vertical restart. A running-list word matters only if the Copper fetches it later in the same line.
- Counting from the Reference alone is unsound for timing-conditional terms such as T_copwait: a candidate displaced by B can create occurrences the Reference does not have.

Blocking: §17.8 requires the Oracle to reject what the design cannot produce (M6). Fix:
- Give each term its decidable effect condition, evaluated on the Reference trace within a ±B window (a monotone fixed point).
- The counts come from the Reference, which exists, so produce `golden/<title>/epsilon.txt` now and show B below R-SK8 for every stage as Gate 2 evidence, rather than deferring it to the first implementing release.

W5. **ADR-0065 D5 and ADR-0063 D6 (iii): a lag in progress is not a lag in beam lines.**
- The terms are bounded in "lines of CPU progress", but the Frames bound is in beam lines. A chip-bound CPU's progress rate depends on the line's open slots: about 2–3× lower on lores 6-plane or hires 4-plane display lines than in blanking, and near zero across a Copper MOVE run with the odd slots taken. One line of lag can therefore become several beam lines.
- The same holds for a blit started d lines late: its completion moves by d × (open-slot rate at start / rate at end).
- A Copper-started blit under nasty off is paced by the CPU's real demand. Once B > 0 its words are not exact, contrary to D6 (iii).

Blocking: the stated bound is not an upper bound (§17.8). Fix: convert through the plan's per-line open-slot counts, a per-stage factor ρ computed from the Reference over a ±B window, and emit `F` events for Copper-started blit words under nasty off.

W6. **ADR-0065 D5, T_latency: "≤ 1 line" is not a worst case.**
- **Disk.** With WORDSYNC, a `DSKLEN` seen one barrier late misses a sync that passes in the rest of the line. The transfer then starts at the next sector's sync, about 272 lines later (1088 MFM bytes at 2 µs per bit cell), or a whole revolution (3125 lines) on single-sync formats. DSKBLK and DSKSYN move by that much.
- **Audio.** A `AUDxLC`/`AUDxLEN` write in the line of a reload plays the old buffer for one more loop. "Paula's output itself never exceeds one line" is false, and the next `AUDxIR` moves by |ΔLEN|·2·period.

Blocking: §6.4 and §17.8 (a stated worst case that is false). Fix: per-occurrence terms decided from the Reference (was the sync, or the reload, inside the write's line?) with their true magnitude, plus the E2 disclosures above.

W7. **ADR-0065 D5: a claim its cited source does not carry (§6.4; Francesco's 2026-09-06 ruling).** "The register-write and interrupt-entry log `tools/refexport` keeps after each `am_machine_step`": `tools/refexport/refexport.c` keeps no such log. The bus trace carries no data values, so "whose `INTREQR` read … shows the bit" is not readable from it. Fix: "a log to be added to `tools/refexport` at Gate 1 (no edit to `reference/`), containing…", with the contents of N4.

CONDITIONS:

N1. **ADR-0064 D3 / ADR-0063 D1 (3): state the pair's private line-end state carried across the barrier.** That is the monitor's count and its N→N+1 flag, the CPU's pending access, and the Blitter's pipeline. Also state that the pair steps every colour clock 0..226, with the open-slot list as a predicate. The monitor counts closed clocks (D7-A2.1), so walking only the open slots would miscount.

N2. **ADR-0064 D1: say what happens to a slot the plan gave the Copper when a CPU write turns it into a bitplane cell.** State that the Copper's positions in that line then differ from the hardware's. **ADR-0063 D6: emit `F` events for Copper writes displaced by T_cop, T_copwait and T_fetch**, until the Copper's next beam WAIT realigns it.

N3. **Term lists and the definition of a wait.**
- T_cop: add `COPCON`.
- T_copwait: add `SKIP`, and the open slots the deferred Copper leaves to the pair.
- T_latency: add the open slots that audio and disk DMA started a line late take from or leave to the pair.
- Waits: add polls of `SERDATR`, `DSKBYTR` and CIA-A PRA (/RDY).
- Define "poll loop" decidably from the trace's fetch addresses.

N4. **List the exporter log's contents explicitly** (completes M1):
- CPU and Copper register writes with positions;
- raises with source and position;
- interrupt entries with INTREQ & INTENA;
- per-line Copper PC, fetch addresses and BFD state;
- blit start and completion positions;
- disk sync and DSKLEN positions;
- per-line open-slot counts (needed for W5).

N5. **CIAs.**
- ADR-0063 D1 (3): CIA raises carry their own E-clock position, not "the CPU's position".
- R-SK4: add CIA-B FLAG (index pulse), the CIA-A PA drive-status lines, and CIA-B PRB step/motor writes reaching the drive (one barrier late).

N6. **ADR-0063 D2/D3: reconcile "each source its own buffer" with the shared pair log.** Entries carry their source rank. State that CPU and Blitter positions are distinct by construction (`blt_finish` runs at an obtained slot), so the CPU-before-Blitter tie-break never decides between them.

N7. **Gate 0 release document.** Decisions 2, 3, 5, 6, 7 and the "honest size" paragraph still describe line-start nasty, an estimated position, the barrier start, the cross-core wait and "the arbiter's per-slot denial becomes a per-line budget". Restate them under E2, with decision 5 becoming ADR-0067, the per-word engine inside the pair.

N8. **Roadmap consequential edits** as listed under ERRATUM E2 (lines 232, 258, 293, 303).

MINOR:
- ADR-0063 D1 (5) quotes the pre-E2 §17.3 ("the CPU's and the Blitter's budget"); use E2's "the 68000–Blitter pair's budget".
- ADR-0065 D1: "the hardware's whenever the state the CPU observed in the line is the hardware's" should also require that no displacement was carried in from earlier lines.
- B_stage's "1 +" is not explained; say what residual it stands for.
- Under E2, CPU positions coincide with real hardware positions, so §17.3's tie-break (CPU before Paula, disk) now decides events that really coincide. It orders a CPU acknowledge before a Paula raise at the same clock, which is the opposite of the Reference's per-clock order (engines, then the CPU). Worth a line to Francesco.
- `CLXDAT` read two lines late can change what the program does, not just when. ε cannot represent that; note it as a limit of the Oracle's error model.
- The CPU's own `SERDAT` write should clear TBE in its own `SERDATR` view (§17.3 (b)); unspecified.
- §4.4's "is not modelled", about colour-clock interleaving, is now partly false for the pair; optionally qualify it.
- An audio period change applied one line late can move later samples by more than a line when the new period exceeds twice the old; fold this into W6's audio term.
- ADR-0064 Status says it implements §20.4. As written today §20.4 contradicts it, which W1 fixes.

This is my recommendation for your approval, Francesco, not a gate pass. I modified no repository file and kept no scratch files.
