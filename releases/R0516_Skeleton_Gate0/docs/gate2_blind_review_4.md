# ADR-0063 / 0064 / 0065 revision 4 — blind Gate 2, attempt 4 (2026-10-02): FAIL

Reviewer: a fourth subagent (Opus), given the Manifest as amended, the
Roadmap, the three earlier reports with dispositions, the attempt-3 slot
simulation, the revision-4 drafts, the Reference's grant loop and nasty
monitor, the chipset engines, the chipset ADRs and the Oracle's specs. It
extended the slot simulation with a full sweep and a feedback loop. Three
blocking findings, seven conditions, five minors; of the fifteen prior
findings ten are met, four partially, one (X1) not. The author accepts all
three blocking findings and the conditions; the sweep was re-run by the
author (`gate2_rev5_transition_sweep.py`, `gate2_rev5_steady_check.py`,
beside the reviewer's `gate2_attempt3_reviewer_slot_sim.py`) before any
number entered revision 5. Dispositions below, the report verbatim after.

## Dispositions (the author's, 2026-10-02) → revision 5

| finding | disposition |
|---|---|
| **Y1** the previous line's *count* of accesses is censored by the supply it generates, so it can only fall; a CPU can starve for a whole blit (traced: counts 39, 10, 0 stay 39, 10, 0) | accepted — a real defect of revision 4, not a wording one. The virtual 68000 now replays the previous line's **gap sequence** (clocks from the end of each chip access to the next request — instruction timing, which the bus cannot censor) closed-loop through the monitor with no count limit, from the published entry state; on exhaustion or a pending access at line end it continues at the cap. Author's check: constant demand reproduced in 5,596 of 5,600 simulated lines (±1 access in four); from an empty history a dense CPU gets 39 of 39 from the first line |
| **Y2** figures wrong (0.52 is not the sweep's maximum; the slower direction has no number; "the Blitter is never faster" false; "half its chip throughput" contradicts 0.52), the formula not well-defined (mixed units, double multiplication, no per-stage aggregation), terms missing (the Blitter's completion under nasty off, writes into the running Copper list), carrier lines under-counted under drift | accepted — D5 rewritten: one unit (lines of CPU progress); per-term worst cases from the full sweep in both directions (CPU +0.65/−0.87, Blitter +0.46/−0.33 per transition line); T_blitlen added; T_cop includes list writes; B(n) = 1 + Σ terms since the main context's last resync, ε_stage = max B / L_stage, dimensionless, one per stage, the Frames and Progress bounds both derived from it with no second multiplication; blit spans widened by a third plus one line before counting carriers; E2 (7) restated from the sweep |
| **Y3** resync points (a) and (c) are not exact: shared autovectors and SR masks delay entries; the interrupted instruction's remainder and the E-clock phase leave a residual; a beam wait resyncs only if both machines arrive before the target | accepted — every resync resets to a **residual of one line**, never zero; (a) requires the raise to be the one that lifted the level above the mask with no equal-or-higher handler running, and extends the CIA condition to `START`/`LOAD`; (c) requires entry at a line whose B is below the distance to the target and a vertical compare; (d) `INTREQR` `VERTB` polling added as the reviewer suggested |
| L1 the CPU's in-line view of `DSKBYTR` unspecified; E2 (5) self-contradictory | accepted — closed form from published drive state, like `AUDxIR`; E2 (5) rewritten |
| L2 who produces the per-slot trace, `epsilon.txt`'s format, mapping under drift | accepted — `tools/refexport` through the Reference's `am_bus_trace_attach` (no edit to `reference/`); format `E <stage> <eps> <maxB> <terms>`; per-stage mapping with widened blit spans |
| L3 the racing-blit range undefined; staleness; the CPU's view of a non-racing blit | accepted — range defined per plane and sprite; evaluated once at start, staleness disclosed in E2 (8); the CPU's view uniform (completion) in both cases |
| L4 E2 should name §18.3's "computed exactly", the bandwidth cost, disk DMA writes in (3), attach modulation in (6) | accepted — all four in E2 |
| L5 the interrupted context's span takes on the handler lines' terms | accepted — in B(n)'s definition |
| L6 "enables a channel" limited to display and sprite channels | accepted — D1 reworded |
| L7 the R0513 symmetric-span amendment as its own release | accepted — recorded in ADR-0065's Consequences as a release to open before the first verdict |
| minors | accepted: gap wording replaced by the sweep's terms; 30 % confirmed and kept as 39 of 128; `INTREQR` `VERTB` polling added as resync (d); disk and serial raises listed in T_latency; R-SK7 records that ADR-0066/0067's Gate 2 recheck D1 (2) and ADR-0064 D3 |

---

## The report, verbatim
VERDICT: FAIL

PRIOR FINDINGS:

| finding | status | evidence |
|---|---|---|
| X1 ε derivation | NOT MET | ADR-0064 D3 / ADR-0065 D5 T_nasty. The new mechanism takes the previous line's count of accesses granted, which is capped by the supply it creates, so the count can never rise (Y1). The 0.52 bound is not the simulation's maximum, the slower direction has no number, and the formula cannot be computed as written (Y2). |
| X2 Erratum E2's figures and directions | PARTIALLY MET | ADR-0063 R-SK6 (7). Both directions and the one-in-five / one-in-three split are now stated. But "up to half its chip throughput" contradicts ADR-0065's 0.52 and both are wrong, and "the Blitter is never faster" is false under revision 4's own mechanism (Y2). |
| X3 double booking | MET | ADR-0064 D1 "serves both … the budget is not touched" agrees with ADR-0063 D1 (5) "the slot budget stays the plan's" and with §17.3's two fixed-budget sentences. E2 (1) states it. Wording gaps go to L4 and L6. |
| K1 virtual 68000 state | MET | ADR-0064 D3: count, flag and phase are private walk state, published and hashed. How the "inter-access pattern" is represented is left open (part of Y1's fix). |
| K2 one audio function | MET | ADR-0063 D1 (2): "this walk's audio function is the only one"; the data source is the image of barrier N−1; attach modulation is covered. |
| K3 per-word blit publication | MET (L3) | ADR-0063 D3 has a closed-form trigger at blit start; D6 (iii)'s bound includes T_blitstart. The range the trigger tests is not defined, and the result goes stale when pointers move (L3). |
| K4 resync points decidable | PARTIALLY MET | ADR-0065 D5 (a)–(c) can be decided from the trace, but (a) and (c) are not exact resyncs (Y3). |
| K5 pending access after the overrun | MET | ADR-0065 D3 (a): "at or after the overrun position". |
| K6 per-event terms | MET | ADR-0065 D5 adds T_latency and T_fetch. Disk and serial raises are not listed among the raises a CPU wait can inherit error from (minor). |
| K7 E2 complete | PARTIALLY MET | E2 (2) now says the Blitter misses same-line chip-RAM writes, and the CPU-faster direction is added. E2 (5) on `DSKBYTR` contradicts itself, and the CPU's in-line view of `DSKBYTR` is never specified (L1). |
| K8 ε frozen from the Reference | PARTIALLY MET | ADR-0065 D5 relies on "the Reference's golden per-slot trace", which does not exist: `golden/<title>/` holds only manifest.txt, profile_host.txt and stages.txt, and refexport has no slot option. The carrier lines also under-count in the candidate (Y2e, L2). |
| m1 "0..454" | MET | ADR-0065 D1: "454 CPU clocks, 0..453". |
| m2 STOP "wake" | MET | ADR-0065 D4: "re-evaluates at the next line start". |
| m3 "measured" in Consequences | MET | Both Consequences sections now say "derived first and confirmed by measurement". |
| m4 SERDATR | MET | ADR-0063 D2 defers it to R-SK1. |
| m5 R0494 citation | MET | ADR-0064 Consequences now cites R0495's blit-span probe and R0496's spans; both checked in those release documents. |
| m6 DSKBYT positions | MET in text | ADR-0063 D4 (d). Depends on L1. |

BLOCKING FINDINGS:

Y1. ADR-0064 D3: the previous-line demand can only stay the same or fall, so the CPU can starve for a whole blit.
- **What is wrong.** The virtual 68000 issues "as many chip accesses … as the real CPU made in the previous line". In the Reference monitor (`am_chipset.c` `blt_tick` ~7470–7515), the count advances only while a CPU access is pending (`blt_cpu_denied`). So the replay releases at most K slots, K being the previous line's count. Under nasty off with a blit running, ADR-0036 C-BL1 says every blitter step holds its slot. The real CPU's only opportunities are therefore the released slots, and accesses(N) ≤ K(N−1).
- **Traced.** Lores 4 planes with sprites, dense real CPU (gap 0), starting from counts 39, 10 and 0: the result stays at 39, 10 and 0 accesses per line for every line. The Reference gives 39. One line in ROM or one stalled line before a nasty-off blit (count 0) starves the CPU for the rest of the blit, while the hardware releases one slot in three to five. The same low count makes the Blitter faster than the hardware.
- **Why it is blocking.** The ADR's claim that it "tracks the real demand with one line of lag" is false. Historical Fidelity (§7.3) is violated by a mechanism, not just an estimate. Every error figure built on the mechanism falls with it.
- **Fix.** Take the demand from something the supply cannot censor: the previous line's sequence of internal gaps (CPU clocks from the end of one chip access to the request for the next, from instruction timing). Run it closed-loop through the monitor with no count limit. When the sequence runs out, or an access is still pending at line end, continue at the cap. Re-run the simulation to show zero error under line-periodic demand and no lock-in.

Y2. ADR-0065 D5, ADR-0064 D3 and Consequences, E2 (7): the figures are wrong and the ε formula cannot be computed.
- **(a) 0.52 is not the worst case.** Sweeping gaps 0–39, planes 0–6, sprites on and off gives +61 % (0 planes, no sprites, gap 3: 28 accesses in the Reference against 45). The +52 % is only the maximum over the gaps the simulation happened to sample (0, 1, 2, 4, 8, 16).
- **(b) The slower direction has no number.** "Correspondingly fewer" can reach −100 %: an assumed demand of zero means no releases at all.
- **(c) E2 (7) is wrong twice.** "Up to half its chip throughput" contradicts ADR-0065's 0.52, and both are wrong. "The Blitter is never faster than the hardware's" (also in ADR-0064 D3 and Consequences) holds only under the maximum-rate assumption revision 4 rejected. An assumption below the real demand makes the Blitter faster.
- **(d) The formula is not well-defined.** The terms are in different units: a fraction of throughput, colour clocks (227 − p), lines, slots and cells. "Over the CPU's opportunities" does not say whether that means a sum or a divisor. There is no rule converting lost opportunities into lost lines of progress for a CPU that is not fully chip-bound. `ceil(ε_span · lines since the span's start)` multiplies a span total by a line count a second time. R0515 needs one dimensionless ε per stage, and nothing maps per-context spans onto stages.
- **(e) Terms are missing.** The Blitter's completion error under nasty off, which `WaitBlit` passes to the CPU, has no magnitude: up to a third of the blit's length slower, or faster per (c). CPU writes into the running Copper list (§17.6 names them) are not part of T_cop. And carrier lines taken from the Reference trace under-count blits that start a line later and run slower in the candidate.
- **Why it is blocking.** §17.8 requires the tolerance to be "derived from §17.3's error model". E2 puts these figures into the Manifest for ratification, and §6.4 forbids stating them wrongly.
- **Fix.** Recompute the bounds in both directions over the full sweep. Define ε as one dimensionless quantity, with an explicit opportunity-to-time conversion and per-stage aggregation. Charge blit terms per blit, scaled by the Blitter's worst slowdown. Restate E2 (7) from the result.

Y3. ADR-0065 D5: resync points (a) and (c) are not exact, so a context's first events get a bound that is too tight.
- **(a) Interrupt handler entry.** Levels 3 (VERTB, COPER, BLIT) and 2 (the CIA-A sources) share one autovector each. An entry is anchored to the exact raise only if that raise is what lifted the priority level above the mask, and no SR mask or running handler delayed the entry. Otherwise the entry happens at an estimated position. Even when anchored, the rest of the interrupted instruction (DIVS is up to ~158 clocks, about 0.35 line) and the acknowledge's E-clock phase leave a residual under one line. With bound 0 (span `line−1..line`), that residual can push an effect onto line+1, outside the span. The CIA condition should cover writes to START and LOAD as well as to the latch.
- **(c) Beam wait.** A beam-wait exit resyncs only if both machines reach the loop before the target line. If the new machine arrives early and the hardware, carrying accumulated error, arrives late, the hardware passes straight through and the error is kept. The rule also has to require that the compared field is the vertical one.
- **Why it is blocking.** The ε bound is only sound if resyncs are exact (§17.8).
- **Fix.** For (a), require that the causing raise was VERTB or a CIA timer and that entry was not delayed by a mask. For (c), require arrival line + bound at entry < target line, on the vertical field. Set the per-event bound to at least 1 line, or add an explicit residual term.

CONDITIONS:

- **L1.** Specify the CPU's in-line view of `DSKBYTR`: either a closed form from published drive state, like `AUDxIR`, or barrier-only. Then correct E2 (5), which says both "sees the line's bytes at their positions" and "one line late".
- **L2.** Name who produces the Reference's per-slot trace and when. It could be refexport through the existing `am_bus_trace_attach` hook, with no edit to `reference/` (§2.3.1). Also fix `epsilon.txt`'s format and how Reference lines map to candidate lines under drift.
- **L3.** Define the range the racing-blit test checks (per plane: line-start `BPLxPT` over the remaining lines × stride, plus sprite data). Disclose that the test goes stale when the Copper or CPU moves pointers after the blit starts (double-buffer swaps). State whether the CPU sees a non-racing blit's earlier words before completion; at present that depends on whether the destination is displayed. Put this in E2.
- **L4.** E2 should name §18.3's "computed exactly" as the sentence item (1) qualifies, and state the cost of one word of bandwidth per double-booked slot. Item (3) should add disk DMA writes, and item (6) attach modulation.
- **L5.** The interrupted context's span must take on the error terms of the handler lines it was suspended through.
- **L6.** In ADR-0064 D1, "enables a channel" should be limited to display and sprite channels. Audio and disk see CPU `DMACON` writes at the barrier (T_latency).
- **L7.** Open the R0513 symmetric-span amendment as its own release (§28.3) before the Oracle uses it.

MINOR:
- ADR-0064 D3: "one chip access every 2–4 internal clocks" should say 2–4 colour clocks after the 2-clock grant, i.e. a period of 4–6 colour clocks.
- The "about 30 %" for the Blitter is confirmed: the replay releases 39 of 128 open slots.
- Add `INTREQR` VERTB polling (for example `btst #5,$dff01f` in a short loop) as a resync point. It is exact in the CPU's view and would tighten ε.
- T_latency should list disk and serial raises at the line's last position among the raises a CPU wait can inherit error from.
- ADR-0066 and ADR-0067 do not exist yet. Their Gate 2 must recheck ADR-0063 D1 (2) and ADR-0064 D3's completion position.

This verdict is my recommendation for your approval, Francesco, not a passed gate. The numbers come from runs of the attempt-3 slot simulation, extended with a sweep and a feedback loop in scratch copies under `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/` (`sim.py`, `ratchet.py`). No repository file was modified.
