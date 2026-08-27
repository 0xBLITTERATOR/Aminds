<!-- R0407 Gate 2, re-attempt - verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-27; interrupted once by a session limit and resumed with context intact. Archived verbatim; the ten conditions are applied as the rev 2 condition pass. -->

# ADR-0023 rev 2 — Gate 2 Re-attempt Review

*Model/effort actually in force, read from the settings files rather than assumed (No Magic, §7.2): this subagent ran on **Opus 5** at **effort `xhigh`**. Evidence: `/home/francesco/.claude/settings.json` sets `"effortLevel": "xhigh"` and `"model": "claude-fable-5[1m]"`; `/home/francesco/projects/Aminds/.claude/settings.json` contains a `permissions` block and no model pin. The session-level Fable pin is overridden by this subagent's own frontmatter `model: opus` — the documented precedence (CLAUDE.md: "subagents are unaffected either way, because their frontmatter `model:` takes precedence over the session's model"), and the Gate Model Policy's ordinary rule-13 escalation, the Custom Chipset milestone carrying no design-phase pin and the Machine Timing override being closed. **No fallback occurred and none is recorded.***

## Verdict

**PASS WITH CONDITIONS**

All four blocking findings are genuinely discharged — the decisive one (F-1) measurably so, by my own independent build of revision 2's exact shape. Ten of the eleven conditions are fully discharged, one partially. Eleven new findings; none changes a decision, none is blocking. Two of them (NF-1, NF-2) touch the honesty of arguments that are load-bearing for decisions this revision *changed in response to Gate 2*, and are the reason this is not a clean PASS.

## Condition-by-condition

**1. Fix D4's composition point — DISCHARGED (measured).**
ADR D4 places the field on `am_bus_t.external_ipl` beside `prev_ipl`, composes at the read point in `am_machine_step`'s boundary poll, and narrows alternative (B) exactly as asked: "what is forbidden is deriving Paula's level lazily … Composing two already-eager values at the read point is not caching." The bus move was weighed and taken; alternative (E) records the chipset placement's rejection.

*Verified by execution, not by reading.* I implemented revision 2 as specified — bus placement, OR composition at the read point, I-4 edge sampling, I-3 widths, D6's RESET extension — in a clean copy at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r0407v2/` (repository untouched), and ran the migration the design specifies (15 assignment sites, `m.chipset.ipl = N` → `m.bus.external_ipl = N`):

- pristine `src/` + pristine suite → `=== RESULT: ALL CHECKS PASSED ===` (`pristine.log`)
- revision 2's shape + migration → **`=== RESULT: 1 CHECK(S) FAILED ===`** (`rev2.log`)

The single survivor is `tests/machine/test_machine_boundary_poll.c:880`, the assertion reading the chipset *field* — exactly the one the ADR names for rewording. The whole level-7 edge suite survives intact. The ADR's claimed count is correct.

**2. Fetch RKM ch. 26 to its leaves, re-decide CC-6 against node030C, record the erratum — DISCHARGED in substance and process** (with NF-1 on the re-decision's stated argument).
All five nodes are present and I verified node030C, rkm_0304, rkm_0305 and rkm_030A verbatim against the HTML. node030C reads exactly as quoted: *"In a server chain, the interrupt is cleared automatically by the system. Having a server clear its interrupt is not recommended and not necessary (clearing could cause the loss of an interrupt on PORTS or EXTER)."* The research record's table is corrected in place with the erratum inline and F-II10 added; the release document carries a dedicated §Erratum; the milestone state file carries the same notice. CC-6 is genuinely re-decided — reversed to EDGE as interpretation I-4 — with the residual disclosed and a discharge trigger.

**3. Decide the RESET instruction's effect on INTENA/INTREQ — DISCHARGED as a decision; PARTIALLY on mechanism (NF-4).**
ADR D6 decides it against node0171, which I verified verbatim: *"The 68000 RESET instruction works much like external reset or power on."* Acceptance test 6 (design §7) covers it. What is missing is the entry point: the shipped clause 5b (`src/machine/am_machine.c`) calls `am_cia_reset` twice and `am_memory_set_overlay` directly and has no chipset-level reset call, so D6 leaves an implementer free to write `machine->chipset.intena = 0` in the machine layer — the exact §14.2 leak D2 went to the trouble of forbidding for the memory layer. D6 is also silent on `irq_prev_a/b` (design §2 covers them). I verified the ordering hazard is benign: `am_cia_reset` delegates to `am_cia_init`, which memsets, so `/IRQ` is released whichever order is used and no spurious falling edge can be manufactured.

**4. Number the composition as a convention, cite rkm_0305, disclose the starvation — DISCHARGED as asked** (with NF-2 on what the `max`→OR change introduced).
CC-9 is numbered, rkm_0305 is cited and verified verbatim (*"does not pass through the 4703 interrupt controller circuitry"*), and the held-7 consequence is disclosed in ADR D4, design §5 and acceptance test 7. I confirmed the starvation by probe: with `intreq=$2000`/`intena=$6000` (EXTER pending and enabled) and `external_ipl=7`, Paula presents 6 for eight consecutive steps while the composed level stays pinned at 7 and nothing further is offered to the CPU. Under the wired-lines reading that is the faithful behaviour, and the ADR says so.

**5. Resolve the intreq-width contradiction and number it — DISCHARGED.**
ADR D1 and design §2/§3 now agree: `intena` masks `$7FFF`, `intreq` masks `$3FFF`, numbered as interpretation I-3, with the observable stated (write `$C000` to INTREQ → INTREQR reads `$0000`), reversibility in one mask, and a discharge trigger. The rev-1 disagreement is gone. (See NF-6 on the premise sentence.)

**6. Resolve `external_ipl`'s §15.6 ownership and `am_chipset_ipl()`'s meaning — DISCHARGED.**
I read §15.6 directly: the chipset's list is "custom registers; DMA state; video state; hardware event state" — which covers INTENA/INTREQ outright (D1 now cites rather than argues, per F-16) and does not cover a connector's raw drive. The bus placement is argued from rkm_0305 plus ADR-0015 D10's own precedent for `prev_ipl` ("the sampler is the machine's, so the history is too"), and alternative (E) records the rejection of rev 1's placement. Design §2 states plainly that the header sentence "the level this chipset is presenting" is now accurate.

**7. Reconcile CC-7's byte-read half with the byte-lane model — DISCHARGED.**
ADR D2 adopts the lane rule for byte reads explicitly, citing ADR-0022 D3 and `am_memory.c`'s own comment, and restricts CC-7 to byte *writes* — the genuine silence. Design §3 matches word for word.

**8. State the second resolution level, write the ordering invariant down, say who owns the protocol — PARTIALLY.**
Both halves asked for are stated: D2's first bullet declares the departure from R0406's one-byte-level-resolution invariant and names the SET/CLR reason; D2's second bullet puts the semantics behind `am_chipset_custom_read/write`. But the invariant as written is incomplete — see NF-3.

**9. Relabel D3's `max` as inference; cite rkm_0304 and rkm_030A — DISCHARGED.**
D3 now reads "an INFERENCE from three sources, labelled as such (rev 1 wrongly said 'transcription')". All three citations verified verbatim: rkm_0303's "placing the priority level of the request", rkm_0304's "interrupts may nest only in the direction of higher priority", rkm_030A's "D1 Contains the 4703 INTENAR and INTREQR registers values AND'ed together."

**10. Restate the E-sync rider, add H-M7's status change, prefer ordering assertions — DISCHARGED.**
ADR D7 restates it where it belongs, names both H-M4 and H-M7, and quotes the campaign register's own words — which I verified at `CORRECTNESS_CAMPAIGN_STATE.md`: *"H-M7 is the one to watch. It is the only hypothesis here with an observable that can actively fail rather than merely stay unconfirmed."* Design §7's header and §8's table both commit the suite to ordering and reachability, never exact CCK totals, wherever a total rests on either hypothesis.

**11. Record H-7 explicitly — DISCHARGED in the ADR** (with NF-5 on the state file).
D7 records it and defers it with a stated reason: the model has no intra-instruction sampling granularity that could distinguish the readings, so re-reading now could not change any observable. That is a legitimate deferral, honestly argued.

**12. Correct D5's "per-instance data" claim — DISCHARGED.**
D5 now says the CIA→bit wiring is "chipset-level CODE, stated plainly (rev 1 wrongly called it per-instance data)", and explains why ADR-0022 D1's data-not-code rule governs the chip *model* rather than the board wiring. Design §4 matches.

**13. State CC-6's own cost symmetrically — DISCHARGED in the new frame.**
D5 carries "Cost of the choice, stated symmetrically (§24.3)" for the edge model, and alternative (A) records the level model's livelock for contrast. Both directions are now present, which is what §24.3 requires. (See NF-7: the edge-side statement is narrower than the behaviour.)

**14. Correct the record's "complete subtree" claim and the state file's H-6 row — DISCHARGED.**
The record's source table now carries the erratum inline. The release document's §Erratum names it as the **second occurrence** and, crucially, as a process defect rather than an accident, with a concrete corrective ("the sweep must extract and diff the link graph, not trust the fetcher's impression"). The H-6 row is corrected in the state file with the §11.1 reason recorded — verified in `git diff`.

**15. Record that Debt 1 was checked and is not triggered — DISCHARGED.**
D7's closing sentence records it against `am_machine.c`'s own comment, which I verified points a reader exactly here.

## New findings

**NF-1 — CONDITION — D5's decisive argument overstates: node030C's hazard is *not* exclusive to the edge model.**
The ADR's status line says node030C describes "a hazard only the **edge** model produces", and D5 says "under level sampling the clear is undone within one CCK and no loss is possible by construction. The RKM warns against a loss its own hardware can produce."

That is not sound about the hardware the sentence describes. Two cached sources, both verified verbatim here, show why. node0163: *"A separate set of input lines, designated INT2\* and INT6\* have been routed to the expansion connector for use by external hardware for interrupts … These interrupt lines are connected to the peripherals chip."* n0152: the 8520's IRQ is *"an open drain output … An external pull-up resistor holds the signal high, allowing multiple IRQ outputs to be connected together."* PORTS and EXTER are therefore the two INTREQ bits with **multiple hardware drivers** — which is also precisely what makes them the two server-chain bits node030C is about. Under *level* sampling, a second driver that pulses while a first request is being serviced sets the shared bit, and a server's clear discards it: a loss, with no edge semantics anywhere. node030C does not discriminate between the two models; it discriminates between shared and unshared lines.

The residual paragraph discloses the alternative *reading* of the sentence, but not the fact that the warned-of loss is reachable under both models — which is the part that decides whether the source can carry the flip at all. Stripped of the overstatement, I-4 rests on F-II4's transition wording alone, plus its interpretation label and discharge trigger. That is still enough to keep it, and I would keep it — but the argument that reversed a decision in response to a blocking finding must be stated accurately, by the same standard attempt 1 applied to CC-6 ("a convention may not be numbered over a source that speaks").

**NF-2 — CONDITION — CC-9's bitwise OR makes level 7 synthesisable from two sub-7 drivers; that consequence is undisclosed and contradicts D4's own sentence.**
The electrical reasoning behind OR is sound and I want to say so plainly: for two open-drain drivers on active-low lines, pins = ~levelA & ~levelB = ~(levelA | levelB), so per-line composition of the *encodings* is exactly OR. CC-9 is right where `max` was wrong.

But OR has a consequence `max` did not, and the ADR does not name it. Measured (`probe2`, same working copy): Paula presenting **3** (BLIT) with the connector at **4** composes to **7** and takes the level-7 autovector — an NMI synthesised from two ordinary, individually maskable requests. It repeats: with the connector held at 5 and Paula toggling 0↔2, every Paula rise manufactures a fresh 7-edge and a fresh NMI. The ADR discloses the arithmetic ("Paula 2 with connector 5 reads 7 under OR") but not what the arithmetic means — that CC-9 puts the *unmaskable* exception within reach of two maskable ones.

This also contradicts D4 internally. Its own migration note says "level 7 remains drivable ONLY here — F-II7/rkm_0305's documented shape", and node0161 (verified) says level 7 *"is not generated anywhere in the current system."* CC-9 falsifies that sentence three lines above it, inside the same decision.

Two smaller pieces of the same finding. CC-9's premise — that Paula's IPL2-IPL0 outputs are open-drain and wire-AND with the connector's — is analogised to n0152, but n0152 is about the 8520's `/IRQ` pin, not Paula's output stage; no fetched source states it. And node0163 says driving the raw IPL lines is the *discouraged* path (*"It is recommended that you take advantage of the interrupt handlers built into the operating system by using these external interrupt lines rather than generating interrupts directly on the processor interrupt lines"*), so the composition being normed here is the one the AHRM tells people not to use. None of that is disqualifying — CC-9 is properly numbered with a discharge trigger, which is the correct §24.3 treatment. It is a disclosure defect, not an unnumbered choice.

**NF-3 — CONDITION — the new ordering invariant is incomplete: three routing clauses are needed, two are written.**
D2 and design §3 both state the invariant as "word-level for the `$DFF000` window first, then byte-level for the CIA windows, then storage." Verified against the shipped code: `am_memory_read8`/`write8` never pass through `path_word_read`/`path_word_write` — they call `timed_byte_read`/`timed_byte_write` directly. So the byte-lane rule D2 adopts for `move.b $DFF01D,D0` requires a **byte-level `$DFF000` clause** that the invariant does not mention. The ADR declares itself the authority for this invariant; it should describe all three clauses and their order.

Related and unstated: what a *byte or word read of a write-only address* does (`$DFF09A`, `$DFF09C`), and what a *write to a read-only address* does (`$DFF01C`, `$DFF01E`). H-M2's placeholder stance implies an answer for the first; neither document says.

**NF-4 — CONDITION — D6 names no chipset entry point for the RESET extension.** See condition 3 above. D2 named `am_chipset_custom_read/write` precisely so Paula's semantics stay behind the boundary; D6 leaves the same boundary unnamed for the same state, in a clause (`am_machine.c`, `reset_line`) that today reaches for `am_cia_reset` directly. Name the entry point, and say that `irq_prev_a/b` reset with the registers.

**NF-5 — CONDITION — the state file's H-7 row now has the defect condition 14 existed to fix.**
`CUSTOM_CHIPSET_MILESTONE_STATE.md` still reads: `| **H-7** (IPL sample point) | open | CIA/interrupt work re-reads Figure 5-11 |`. R0407 *is* the CIA/interrupt work, and D7 has just deferred the re-read to the E-sync/bus-timing release. The H-6 row was corrected for exactly this divergence; the H-7 row now carries it. Also worth a line: the H-M7 row still reads "open — watch it: Agnus work exercises the 3-CCK pin | Agnus", which does not reflect the promotion D7 declares.

**NF-6 — CONDITION — I-3 reuses the declared-silence formula over sources that partly speak.**
I-3 says "The sources do not state the request register's physical width." Two cached nodes speak to the question. node0036, which is F-II5's own source, introduces its table as *"The bit assignment for both the request and enable registers is given below"* and annotates bit 14 as *"Master interrupt (enable only, no request)"*. node0037 says *"The bit assignments are identical to the enable register."* They settle the *function* (bit 14 raises no request) and are silent only on *storage width* (whether the latch physically exists to read back). I-3's decision is right — and better supported than it claims. But this is the second decision in the same ADR to be framed as a choice over silence, one revision after that framing produced the blocking F-2. Restate it as what it is: an interpretation over a partial statement, following the functional one.

**NF-7 — OBSERVATION — I-4's cost statement names one loss path; there are two.**
The ADR says the cost is "software that clears INTREQ before satisfying the CIA loses the interrupt." Measured (`probe`, P5): with the ICR mask cleared while `/IRQ` is still asserted — node0142 (verified) says the pin returns high only on an ICR **read** — a second CIA timer event produces **no new falling edge**, so INTREQ.PORTS is never set again and the interrupt is lost with no INTREQ clear involved at all. Under rev 1's level model that request would have stood. Whether this is faithful is genuinely open (a real 8520's IR latch behaves the same way, so a real edge-triggered Paula would lose it too) — which is why it is an observation and not a condition. But it belongs in D5's §24.3 paragraph, because it is the loss path software cannot see coming.

**NF-8 — OBSERVATION — helper count is wrong, and the determinism surface shrinks rather than transfers.**
There are **five** `machine_state_equal` helpers, not four: `test_machine_cia.c`, `test_timing_master_clock.c`, `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_machine_skeleton.c`. (ADR-0022 also says "four", so this is inherited, not invented.) The count matters more now than it did at R0406: all five memcmp `am_chipset_t` whole, but the bus is compared **field by field**, and only **two** of the five compare `bus.prev_ipl` at all. So moving the externally driven level from the chipset to the bus takes it from covered-for-free-by-five to covered-by-none until code is written in up to five places. The ADR names the obligation, which is right; it under-counts the sites.

**NF-9 — OBSERVATION — the migration silently erodes one assertion, and leaves a reset question undecided and untested.**
Measured: whether `am_bus_reset` zeroes `external_ipl` is **unobservable** in the migrated suite — I built both variants and got 1 failure either way (`rev2.log`, `rev2_nre.log`). `test_machine_boundary_poll.c:885`'s "reset zeroes the presented level" becomes a vacuous restatement of "Paula derives 0". Design §2's reset row says "init AND `reset_line` consumption", but the assertion that used to cover this exercises `am_machine_reset`. And there is a real question underneath: should the machine's own reset stop *external* hardware from driving the wires at all? Neither document answers it.

**NF-10 — OBSERVATION — D2's "R0406's precedent applied unchanged" is a tightening, not a repetition.** R0406's memory selects the chip *instance* (`cia_for_cycle` reaches into `memory->chipset->cia_a`) and special-cases CIA-A PRA/DDRA to re-derive OVL. D2's shape — memory passes a register offset and selects nothing — is stricter and better. Say that, rather than "unchanged".

**NF-11 — OBSERVATION — D4's provenance label over-reads rkm_0305.** rkm_0305 confirms the *bypass*; the same-three-wires topology is node0161's contribution and the wired composition is nobody's. Same species as F-8, which D3 duly fixed one decision earlier.

**One further note, recorded because CLAUDE.md's scope boundary requires each release's own Gate 2 to decide it explicitly:** I concur that **Gate 3 runs on Opus** via `gate-new-mechanism-implementation`. NF-3's routing incompleteness and NF-4's unnamed entry point are both implementation-shaped traps, and F-1 already demonstrated that this migration is subtler than it reads.

## Conditions for approval

None blocking. All of the following are corrections to documents, not to decisions.

1. **Restate D5's node030C argument accurately** (NF-1): drop "exists only under edge" / "no loss is possible by construction", record that node0163 and n0152 make PORTS/EXTER multi-driver lines on which the warned-of loss is reachable under either latch model, and reaffirm I-4 on F-II4's transition wording plus its disclosed interpretation status. Fix the ADR status line to match.
2. **Disclose CC-9's real consequence** (NF-2): state that OR makes level 7 reachable from two sub-7 drivers (Paula 3 + connector 4 → NMI, measured), retract or qualify D4's "level 7 remains drivable ONLY here", and record that the wired-AND premise about Paula's IPL output stage is unsourced — as CC-9's discharge trigger already implies.
3. **Complete the ordering invariant** (NF-3): three clauses — word-level `$DFF000`, byte-level `$DFF000` (lane rule), byte-level CIA — then storage, in that order; and decide reads of the write-only addresses and writes to the read-only ones.
4. **Name D6's chipset entry point** and state that `irq_prev_a/b` reset with the registers (NF-4).
5. **Correct the H-7 row** in `CUSTOM_CHIPSET_MILESTONE_STATE.md` to point at the E-sync/bus-timing release, per D7; and reflect H-M7's promotion in its row (NF-5).
6. **Reframe I-3's premise** as an interpretation over a partial statement, citing node0036's "both the request and enable registers" table and node0037's "bit assignments are identical" (NF-6).
7. **Add the second loss path to D5's §24.3 paragraph** (NF-7).
8. **Correct the helper count to five** in ADR and design, and state that the bus sections are compared field-by-field so `external_ipl` is covered nowhere until added (NF-8).
9. **Decide whether `am_bus_reset` clears `external_ipl`**, say so, and give the migrated suite an assertion that covers it — the current migration leaves line 885 vacuous (NF-9).
10. Minor provenance corrections: D2's "applied unchanged" → "tightened" (NF-10); D4's rkm_0305 attribution split from node0161's (NF-11).

## Closing question, answered explicitly

> *"What is the most likely way revision 2 causes trouble later, and is that acceptable?"*

Not I-4, and this is the interesting reversal from attempt 1. Attempt 1 named CC-6 as the quiet risk because it was chosen by declaring a silence. Revision 2 fetched the node, flipped the decision, labelled it an interpretation, gave it a discharge trigger, and wrote an acceptance test that names the observable in both orders. Whether EDGE or LEVEL is right is still genuinely open — my probes show each loses something the other keeps — but it is now open *visibly*, with a test that will change colour when the answer arrives. That is §24.3 working.

The most likely trouble is **CC-9**, and specifically the sentence nobody wrote: that bitwise OR puts the unmaskable exception within reach of two maskable ones. The composition rule itself is almost certainly right — the wired-AND-of-active-low derivation is clean, and it is a real improvement on rev 1's `max`. The risk is that its consequence was never stated, so it will be discovered rather than remembered. The concrete path: the expansion connector is a test-only fixture today, so nothing exercises the synthesis in anger; a later release gives `external_ipl` a real driver — a Zorro model, a debugger hook, an INT2\*/INT6\* peripheral wired the way node0163 actually recommends — and somewhere a Paula level and a connector level OR to 7 and the machine takes an NMI that violates a DISABLE critical section, which is precisely the failure rkm_0305 warns about. It will present as an unreproducible crash in system code, and the ADR that caused it will read, three lines above the cause, "level 7 remains drivable ONLY here."

That is acceptable, because it is fixable now with a paragraph — condition 2 — and because the underlying decision is sound. What would not be acceptable is shipping the arithmetic ("Paula 2 with connector 5 reads 7") as if it were the whole disclosure. This project's own convention is that a numbered choice states its observable *and* what the observable does; CC-9 currently states only the first half.

The secondary risk is process, and it is worth naming because this is the second Gate 2 in a row to find it. Revision 2 corrected the completeness failure honestly and named it as a process defect — and then, in the same document, framed two further decisions (I-4's node030C argument, I-3's width) as resting on silences that the cache does not actually contain. The failure mode is not laziness about fetching any more; it is a habit of writing "the sources do not state X" before checking whether they state something adjacent to X. Both instances here are benign — the decisions survive — but the corrective recorded in the release document ("extract and diff the link graph") addresses fetching, not reading. That gap is what I would ask Francesco to weigh.

---

This is a **recommendation for Francesco's approval, not a completed gate-pass.** Final authority over the verdict, over ADR-0023's ratification, and over whether any of these ten conditions is waived rests with him (Manifest, *Human and AI Collaboration*; Roadmap §3). No repository file was modified. My independent implementation of revision 2 and all probes live at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r0407v2/` (`rev2.log`, `rev2_nre.log`, `probe.c`, `probe2.c`, `patch.py`); the primary-source nodes I re-verified are at `.../scratchpad/g2_rkm0304|0305|030A|030C.html`, `.../scratchpad/ahrm/node0036|0037|0161|0163|0164|0171.html`, `.../scratchpad/r0407/n0167|n0168.html` and `.../scratchpad/g2/n0152.html`.