# ADR-0063 / 0064 / 0065 revision 5 — blind Gate 2, attempt 5 (2026-10-02): FAIL

Reviewer: a fifth subagent (Opus), given the Manifest as amended, the
Roadmap, the four earlier reports with dispositions, the three kept
simulations, the revision-5 drafts, the Reference's grant loop and nasty
monitor, the chipset engines and ADRs, and the Oracle's specs. It ran the
kept scripts, wrote closed-loop and adversarial variants, and confirmed the
simulation's monitor against `blt_tick`. Three blocking findings, six
conditions, eight minors; of the attempt-4 findings eleven are met, eight
partially, none not met.

## The author's reading of five attempts, and the disposition (2026-10-02)

Every blocking finding since attempt 2 lies in one place: **how the open
slots of a nasty-off line are split between the 68000 and the Blitter
when the Blitter may depend on nothing in the line** (§17.3) and the
CPU's budget is fixed from line-start state (§18.3). On the hardware that
split is decided by the CPU's demand *in* the line (node012B's monitor);
every line-start substitute for that demand — three of every four slots
(rev. 1), the maximum rate (rev. 2–3), the previous line's count (rev. 4,
lock-in), the previous line's gap sequence (rev. 5, +1 % closed-loop
drift, analytic bounds −1/+0.65 for the CPU and −0.36/+0.57 for the
Blitter per line) — is wrong by a bounded but large amount in some line,
and the ε apparatus built to bound the consequence (contexts, resync
points, decidability, trace production, Oracle amendments) has grown at
every revision and been found unsound at every revision, for reasons the
reviewers were right about each time.

The author therefore does **not** write a revision 6 of the same
mechanism. The findings are accepted as findings; the structural question
they point at is put to Francesco in
`decision_cpu_blitter_one_process.md` beside this file, with the two ways
out and the author's recommendation. Of this report's conditions and
minors, those that stand under either way out are carried into whichever
revision follows: M1 (what `am_bus_trace_attach` actually records; the
trace the exporter must build), M2 (Progress mapping at A_0 and the last
stage), M3 (an audio event bound and the missing `A` events), M4 (E2 must
amend §17.6's closing sentence; the CPU reading a blit's destination
before completion), M5 (OS-mediated waits), M6 (a bound-magnitude trigger
on R-SK3), and all eight minors.

| finding | disposition |
|---|---|
| **Z1** entry state not line-start state; the pending rule ambiguous; closed-loop constant demand drifts (+1 % accumulating) so "zero in a repeating line" is false; the figures are from an open-loop check and a sweep stopped at gap 39 (analytic: CPU −1/+0.65, Blitter −0.36/+0.57) | accepted in full — the figures in revision 5 are withdrawn; see the decision note |
| **Z2** blit-span widening arithmetic wrong (a third slower is 50 % longer); no term for CPU `DMACON` BLTEN/BLTPRI/DMAEN or Blitter-register writes during a blit; B undefined for handlers entered without a resync; "transition line" undefined | accepted — the same structural source |
| **Z3** resync (a) reads the mask from the Reference only; CIA phase carries the writer's B; (b) inherits T_blitlen or the CPU's error; (d) exits at once if the bit is set; the resync line's own terms | accepted — carried if the ε apparatus survives the decision |
| M1–M6, minors | accepted and carried as above |

---

## The report, verbatim
VERDICT: FAIL

PRIOR FINDINGS:

| finding | status | evidence |
|---|---|---|
| Y1 virtual 68000 censored by its own supply | PARTIALLY MET | ADR-0064 D3. The count ratchet is gone: from an empty history a dense CPU gets 39/39 in every line (verified). But the entry state's "clocks to the CPU's next request" is not line-start state. The pending-at-line-end rule is ambiguous, and one reading gives +45 % steady-state error. In closed loop, constant demand is not reproduced (Z1). |
| Y2 (a) worst-case figures | PARTIALLY MET | The faster direction (+0.65) holds up: no counterexample found. The slower direction and both Blitter figures are artefacts of a sweep that stopped at gap 39 and used constant gaps only (Z1). |
| Y2 (b) slower direction has a number | PARTIALLY MET | A number (−0.87) is now stated, but it is wrong. A previous line with one access per line gives 1 access against 45 (−0.98); the analytic bound is −1 line. |
| Y2 (c) E2 (7) | PARTIALLY MET | "Blitter never faster" is removed. The +46 %/−33 % figures are not bounds: analytically they are +57 %/−36 % (6 planes with sprites, 88 open slots, cap 32). |
| Y2 (d) formula well defined | PARTIALLY MET | One unit, one ε per stage and no double multiplication are all fixed. Still open: B for handler contexts, the "transition line" predicate, and the Progress mapping at A_0 and at the last stage (Z2, M2). |
| Y2 (e) missing terms | PARTIALLY MET | T_blitlen is added and list writes are in T_cop. The blit-span widening arithmetic is wrong, and CPU `DMACON` BLTEN/BLTPRI/DMAEN and Blitter-register writes during a blit have no term (Z2). |
| Y3 resync exactness | PARTIALLY MET | The residual of 1 line and the condition on (c) are right. But (a)'s mask condition is read from the Reference only, CIA-timer phase carries the error of the line it was written in, and (b) and (d) are not exact as written (Z3). |
| L1 `DSKBYTR` view | MET | ADR-0063 D1 (2): closed form from published drive state; D4 (d) agrees; E2 (5) is consistent. |
| L2 trace producer, format, drift mapping | PARTIALLY MET | Producer, format and per-stage mapping are named. But `am_bus_trace_attach` records only granted CPU cycles and instruction boundaries (`am_bus.h` lines 295–377), not slots (M1). |
| L3 racing-blit range | MET | ADR-0063 D3: the range is defined, it is tested once at blit start, the staleness is in E2 (8), and the CPU's view is the same in both cases. |
| L4 E2 wording | MET | "Computed exactly", the one-word bandwidth cost, disk DMA in (3) and attach in (6) are all present. A new problem with the §17.6 closing sentence goes to M4. |
| L5 handler lines in B | MET | ADR-0065 D5, in B(n)'s definition (main context only — see Z2). |
| L6 display/sprite enables only | MET | ADR-0064 D1 reworded, citing T_latency. |
| L7 R0513 amendment as its own release | MET | ADR-0065 Consequences. There is no audio analogue (M3). |
| m1 gap wording | MET | Replaced by the sweep's terms. |
| m2 30 % / 39 of 128 | MET | Recomputed: cap 39 releases, 128 open slots. |
| m3 `INTREQR` VERTB polling | MET (in text) | Added as resync (d); its entry condition is flawed (Z3). |
| m4 disk/serial in T_latency | MET | Listed. |
| m5 ADR-0066/0067 recheck | MET | R-SK7. |

BLOCKING FINDINGS:

Z1. ADR-0064 D3, ADR-0065 D5 (T_nasty, T_blitlen), ADR-0063 R-SK6 (7): the mechanism is under-specified, and its figures are neither worst cases nor about the mechanism as specified.
- **(i) Entry state.** "The clocks to the CPU's next request" at line start is a future quantity. When the last gap crosses the barrier (code in ROM, or a long instruction), it is not known until the CPU executes in line N, after the walk. So it is not line-start state (§18.3), and the mechanism is not defined.
- **(ii) Pending rule.** "When the sequence is exhausted, or when the real CPU ended the previous line with an access pending, it continues at the cap" can be read as "the whole line at cap". Under that reading, closed-loop constant demand is off by up to +45 % (3 planes, no sprites, gap 2: 43 against 29–30).
- **(iii) Steady state in closed loop.** Under the other reading, with the virtual monitor and the CPU's own previous gaps fed back, 374 of 560 constant-gap configurations still differ per line after a 10-line transient. Example: 0 planes with sprites, gap 2 — Reference 32,31,32,32 against new 33,31,33,31, a +1 % drift that accumulates. This happens in lines whose Reference gap sequence is identical to the previous line's, so "zero in a line whose demand repeats" (T_nasty, E2 (7)) is false. The quoted 5,596/5,600 comes from an open-loop check that injects the Reference's own monitor state and entry phase every line (`gate2_rev5_steady_check.py`).
- **(iv) Figures.** All four worst-case figures come from `gate2_rev5_transition_sweep.py`. That script uses no entry state, and its own steady-state baseline fails in 223 of 560 cases, by up to 20 %. Its gap range stops at 39. A previous line with one access followed by a 225-clock gap gives 45 → 1 for the CPU (−98 %) and 56 → 87 for the Blitter (+55 %). The analytic Blitter range is [(open−cap)/open, open/(open−cap)] = −36.4 %/+57.1 %.
- **Why blocking.** §17.8 (the bound must be derived from the error model), §6.4 (E2 puts wrong figures before Francesco), §18.3 (line-start state).
- **Fix.**
  - Define the entry state from published state only. For example: pending → 0; otherwise the D3 (b) debt, followed by the cap.
  - State one unambiguous exhaustion/pending rule.
  - Either charge T_nasty on every nasty-off blit line, or add a closed-loop steady term.
  - Replace the figures with analytic bounds: CPU −1/+0.65 (state +0.65 as observed, not derived); Blitter −0.36/+0.57.
  - Keep a closed-loop simulation with the release.

Z2. ADR-0065 D5: ε is still not sound as written.
- **(i) Blit-span widening.** A Blitter running a third slower takes 1/(1−⅓) − 1 = 50 % longer, not a third longer; at −36 % it takes 57 % longer. Also, the candidate's `BLTSIZE` moves with the CPU's own B lines, not just with the one line of T_blitstart.
- **(ii) Missing term.** No term covers a CPU `DMACON` write to BLTEN, BLTPRI or DMAEN, or a Blitter-register write, during a blit. E2 (2) discloses the loss, but the CPU's opportunities for the rest of that line differ from the hardware's.
- **(iii) Handler contexts.** B(n) is defined for the main context only, and ε_stage is its maximum. A handler entered without a resync (masked, or behind another handler) has no defined B, yet handlers emit most display and audio writes.
- **(iv) "Transition line" is undefined.** Equal values? Equal length? Equal entry state? So B is not computable from the trace.
- **Why blocking.** §17.8; the ADR's own rule that "a measurement above the bound is a defect".
- **Fix.**
  - Widen spans by L·(1/(1−s_max) − 1) + B_start.
  - Add a term like T_cop, (227−p)/227 per line, for those `DMACON` and Blitter-register writes.
  - Define B for every context: a non-resync entry inherits the interrupted context's B plus its own terms. Take ε_stage over all contexts.
  - Define the transition predicate exactly.

Z3. ADR-0065 D5, resync points (a), (b), (d): not exact to one line.
- **(a), mask.** The mask and handler-running condition is read from the Reference only. The candidate is up to B lines off and may be inside `Disable()` or a level-3 or level-4 handler at the raise.
- **(a), CIA timers.** A timer last written before the current span carries the writer's B at the time of the write. Continuous-mode timers keep that phase indefinitely.
- **(b) Copper raises.** A Copper raise that follows a blitter-finished WAIT inherits T_blitlen. One that follows a CPU write to the list or to `COPxLC` inherits the CPU's error.
- **(d) VERTB polling.** If the VERTB bit is already set at loop entry, the loop exits at once, not at the raise.
- **Resync line.** It is not said whether the terms of the resync line itself count. Without them the one-line residual does not cover an exception whose stack accesses wait on scarce nasty-off opportunities.
- **Why blocking.** Same ground as Y3: a bound that starts from a non-exact reset is unsound (§17.8).
- **Fix.**
  - (a) Require no masking region, and no equal-or-higher handler, within B(n) lines of the raise in the Reference trace.
  - (a) Require the CIA timer's last START/LOAD/latch write to have been made at B ≤ 1, or reset to 1 + B_write.
  - (b) Require no blitter-finished WAIT and no CPU list or pointer write within the field before the raise.
  - (d) Require the bit to be clear at entry (at least one iteration).
  - Count the resync line's own terms.

CONDITIONS:

M1. ADR-0065 D5 and ADR-0064 D5: replace "the Reference's per-slot bus trace". Say instead: the CPU bus-cycle trace from `am_bus_trace_attach` (request time = cck − waits − steal_wait; ESYNC start = cck − e_wait), plus chipset and CPU state (blt_busy, BLTPRI, INTREQ/INTENA, SR, Copper pointers) read by refexport after each `am_machine_step`. Still no edit to `reference/`.

M2. Progress mapping.
- State which stage's ε applies at anchor k, and what L is for the last stage.
- R0515 gives a bound of 0 at A_0, while B ≥ 1, and `ceil(ε_stage·(A_k−A_0))` grows as (A_k−A_0)/L_stage across later stages. The units are consistent (lines/lines × fields), but the bound is loose later and too tight at A_0.
- Either use ceil(B(A_k)/lines-per-field) + 1, or amend R0515 in its own release (§28.3).

M3. Audio Oracle.
- ADR-0063 D6's `A field line` carries no bound, and R0514 Rule 1 admits only [line, line+1]. B ≥ 1 breaks it in both directions.
- CPU writes to a sample buffer an active channel fetches, and to `DMACON`'s audio bits (E2 (6)), emit no event at all.
- Emit `A` events with the bound for all three. Amend R0514 in its own release, as L7 does for R0513.

M4. Erratum E2 text.
- Items (3) and (6), and the Copper WAIT on an estimated blitter completion, contradict §17.6's closing sentence ("none affects … the fixed display and audio DMA, or the Copper … which stay exact"). E2 must amend that sentence.
- Add the CPU reading a blit's destination before completion: it sees pre-blit data (ADR-0063 D3).
- Restate item (7)'s figures per Z1.

M5. "The blits its CPU waited on" and "waits on an estimated raise" cannot be decided for OS-mediated waits (exec `Wait()` on a signal set by a handler). Either charge these carriers unconditionally or state a decidable rule.

M6. R-SK3: add a trigger on bound magnitude (for example, maxB per stage above a stated number). A bound that grows about one line per nasty-off blit line can pass vacuously, and §17.8 needs the Oracle to reject what nothing in the design produces.

MINOR:
- "Gap sequence is a property of the instruction stream" holds on this machine (chip RAM, slow RAM and custom registers arbitrated; ROM and CIA not) except for ESYNC duration (5–9 CCK, which depends on bus-shifted E phase) and the timing of interrupt entry. Say so.
- ADR-0064 D3 calls the gap sequence "private walk state". The CPU produces it (§15.6 State Ownership); the walk consumes it.
- Gap units: the ADR says CPU clocks; the monitor and the simulations use colour clocks. State the conversion.
- "5,600 simulated lines" is 560 configurations × 10 periodic lines; 2 configurations deviate.
- ADR-0065 D5 (c): `VHPOSR` byte compares wrap at 256 lines, so "distance to the target" should be taken modulo the compared width.
- ADR-0063 D3: the sprite data range should be a closed form from the control words' VSTOP. A blit whose completion crosses VBLANK races the next field's fetch; that is covered by E2 (8), but name it.
- ADR-0063 D1 (5) "whether a channel is enabled" should say display and sprite channels, matching ADR-0064 D1.
- E2 (6) partly repeats §17.6's existing Paula sentence. Phrase it as an extension.

This is my recommendation for your approval, Francesco, not a gate pass. The figures come from runs of the three kept scripts. My own checks are under `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/`:
- `adv.py`: arbitrary previous sequences.
- `tr2.py`: constant previous gaps beyond 39.
- `closed.py`, `c2.py`, `c3.py`: closed loop under both readings of the pending rule.
- `adv2.py`: the analytic Blitter range, plus a random search on the faster direction.
- `adv3.py`: a hill-climb on the faster direction.

The simulation's monitor matches `blt_tick` (`reference/src/machine/am_chipset.c` 7445–7520) and the grant loop (`am_bus.c` 559–700). No repository file was modified.
