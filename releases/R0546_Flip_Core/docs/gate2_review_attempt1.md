# R0546 Flip Core - Gate 2 Architecture Review, attempt 1 (blind)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), as Francesco's Q10 set it ("Q10 sì, ADR-0084, Opus") and as Gate 0's rule-13 escalation decided once (`R0546_Flip_Core.md:23`). It is also the frontmatter default of `gate-architecture-review`. Configured effort: **high**. `~/.claude/settings.json` sets `modelSettings."claude-opus-5-5".effortLevel = "high"`, and the repository's `.claude/settings.json` has no model or effort key. The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply. No fallback was observed.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, *Human and AI Collaboration*; Roadmap section 3).

**Blind.** I formed my reading of each decision from the sources and the code before reading the prototype's README conclusions. The Gate 1 author's self-assessment (the Release Document's "Result of Gate 1", SPEC 14 "What Gate 2 should attack") was read last and was not taken as evidence.

**Reviewed** (at `main` `107155c8`; cited as `adr:n`, `spec:n`, `g0:n`, `it:n` for the Italian A-Q1 page, `proto/<file>:n`):
- `docs/adr_0084.md` (ADR-0084, PROPOSED rev 1);
- `specs/flip_core.md`;
- `docs/prototype/`;
- `R0546_Flip_Core.md`, with Gate 0's result and Francesco's answers, which are normative: "R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus.";
- `docs/gate0_research.md`, `docs/q_domande.md`, `docs/a_q1_domande.md`;
- `docs/sources/`.

**Judged against:**
- Manifest v2.1 §4.4, §6.3-6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3, §17.3, §17.8, §28.3;
- ADR-0072 (D6, D8, D10, Context 12, Alternatives 13, Q4, Q7), ADR-0074 D8, ADR-0075 D5, ADR-0079 (D1-D3, D8), ADR-0080, ADR-0081 (D2.4, D4, D6.2, D9), ADR-0082 (D1-D3, D6, D11), ADR-0083 (D1-D4, A1-A5);
- the code at HEAD: `src/hal/rpi4/main.c`, `am_fb_rpi4.c`, `smp_den_worker.S`, `smp_den_ctx.c`, `CMakeLists.txt`, `tests/r0542_frozen_view.py`;
- R0544's frozen tools; R0510's record (`releases/R0510_Present_At_Vblank/`);
- `docs/guides/GATE0_RESEARCH_PROTOCOL.md`; the precedent Gate 2 reviews of R0542 and R0544.

Nothing in the repository was edited except this file; nothing was committed or pushed; no ROM, ADF or firmware byte was used; the board was not touched. The scratch directory `/home/francesco/projects/r0546-g2-scratch/` was deleted, and nothing is left running.

## What I ran

- `docs/sources/verify_quotes.sh`: **ALL QUOTATIONS PRESENT (159 checks)**. `docs/sources/verify_quotes_gate1.sh`: **ALL QUOTATIONS PRESENT (117 checks)**. A grep that passes proves the quotation exists. It does not prove that the quotation carries the claim (C3).
- `docs/sources/display_sweep.sh`, on a copy of the BCM2711 datasheet (sha256 `d6e16ea0...dc78`, the pinned file) and on R0440's committed wiki copy: the output is **identical** to `display_sweep.out` apart from the hash lines. 166 text-layer pages. I could not count the PDF's pages either: no `pdfinfo`, and the page tree is compressed (N11).
- **The explorer (proto P1), re-run on the 2-field x 2-vsync exhaustive bound with the three mutants the ADR calls "killed"** (`p1_explore.c`, unchanged, compiled with `-DNBUF=4 -DHOLD_VS=1 -DLATCHED=1 -DFIELDS=2 -DVSYNCS=2`). Every one reports **0 violations** (C1):
  - `MUT_NO_UNCONSUMED`: 33,695,624 schedules;
  - `MUT_REL_ALL`: 40,882,664 schedules;
  - `MUT_SPLIT_WORD`: 470,768,205 schedules.
- A run of the unsafe configuration (N=4, hold 0, latched) exhaustively at 3 x 3 **did not complete in 15 minutes** and was stopped by its own timeout. I give no figure for it.
- **The steady-state model (proto P1b), re-run with the hold ADR-0084 actually specifies** (B1). A scratch copy of `p1_steady.py` was changed in one place only, the hold rule.
- **A model of the pass rule's cadence clause F4 against publication jitter** (B2), with the governor's field period from `main.c:1524` (`AM_KS_FIELD_US 19967u`) against the display's 20,000 us.
- A read of the code for the mailbox callers (`main.c:640, 717, 1153-1194, 1285-1297, 1729-1753, 1919-2006, 2184, 3617-3640`; `am_fb_rpi4.c:186-217, 727-757, 843-870`), for the descriptor's fill order (`main.c:2838-2848`) and for the frozen view (`tests/r0542_frozen_view.py:1-60`).

## 1. What is genuinely new

Gate 0's escalation stands; I do not re-litigate it. The genuinely new surface is this:

1. **A second C worker on a secondary core, with a rule set that is the inverse of the first** (F1-F9 against ADR-0079 W1-W9). This is the first non-machine C on a secondary, and the first code on a secondary that must touch a peripheral (the property mailbox). ADR-0074 D8.1-D8.2 and ADR-0079 D3 W1 are amended by name.
2. **The property mailbox changes owner between cores at run time.** No earlier document moves a peripheral's ownership. A wrong closed-world check turns into silent reply-stealing.
3. **A lock-free single-producer/single-consumer publication protocol in the HAL**, with buffer ownership carried in one 64-bit word (`back`), newest-wins drops and a time-based hold. It is the first cross-core protocol of the project that is neither the barrier nor ADR-0080's queue.
4. **Presentation scheduled from a prediction**: the counter (sourced, DDI 0487 D12) anchored by a firmware tag (hypothesis-grade, measured). It is the first time an undocumented firmware behaviour is a scheduling anchor.
5. **The buffer switch at the field marker inside the sink's `on_frame`** (a part of ADR-0072's Form C). It reopens C-PRES-PICT by his Q2 (a). On a full log it runs inside the clock under E-PRES-FULL.
6. **A new class of evidence: photographs of the screen, read by the session against a ruler.** They decide numbers that bear on safety (the hold) and a stop rule.

**No new CPU state.** F1 forbids every `msr`, `DAIF` stays all 1, and no system register is written.

## 2. Against the Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4), not traded:** untouched in kind. The flip worker reads a buffer index and the counter and writes a display offset. Core 0's cut reads `back` and the two log words ADR-0072 D6 permits. Nothing flows back to the machine. The published state at every barrier is the machine's (D15.3-D15.4). I agree, with N9 and C11.
- **Historical Fidelity:**
  - A picture that is never switched mid-scan and holds one field is closer to the tube. ADR-0072 Q7's own inference, ungraded as ground truth, says as much.
  - The cost is a latency Francesco accepted at Q5.
  - Real-time display (§17.7) is the release's whole aim.
  - Fidelity is served **only if** the cadence does not degrade: a repeat followed by a drop is a visible judder. That is B2.
- **Architectural Correctness:**
  - Presentation "runs beside" from published state (§17.3), and the ownership of every cell and of the mailbox is singular (§15.6). The shape is right.
  - Its correctness argument (the hold, the buffer count, the explorer) is not yet right: B1, B3, C1.
- **Performance:** a third core spins (R-FLIP-POWER). Core 0 loses the mailbox round trip and keeps the clean.
- **Maintainability:** a second rule set and checker; one hidden coupling, disclosed (the `AM_CORES_FLIP*` name forced by the frozen views' `AM_CORES\w*` regex, `tests/r0542_frozen_view.py:34`); a fourth declared-hunk layer.
- **Reproducibility:** the Oracle at ε = 0 is unaffected by construction.
- **Development convenience** plays no role.

## 3. Boundaries touched

- **§14.2 Layer Responsibility:** HAL only. `ks_cut` reads `field_lace` and `field_lof`, under the §14.2 reading Francesco ratified at ADR-0072 Q7 item 7. One new reader site (R17), declared (D16.1).
- **§14.3 No Leakage:** the worker's unit includes no machine or HAL header (F9).
- **§14.4 HAL boundaries:** a new HAL component inside `src/hal/rpi4/`; the mailbox's ownership moves inside the HAL.
- **§15.6 State Ownership:** every cell has one writer (ADR-0079 D2.3, ADR-0075 D5), and the mailbox has one owner after the handover. Sound, with C2: the descriptor's fill order can let core 2 touch the mailbox before the handover.
- **§16.2 Component Isolation:** F1-F9 police instructions. They do not police data addresses (N4).
- **§16.3 No Hidden Coupling:** three couplings.
  - The hold's safety depends on the mailbox round trip being below 1 ms, and nothing states or checks that (B1).
  - The freeze's computed default interacts with every refusal (C7).
  - The macro name couples to the frozen views. This one is disclosed (D8.1, A-Q1 (xxviii)).
- **§17.3:** the cells are a cross-core channel outside the barrier. ADR-0084 should state its reading in so many words: no process waits, and nothing published there reaches the machine, so the channel is not a synchronisation point. D15 nearly says it (C11).

## 4. Does it need an ADR (§7.5)?

**Yes, ADR-0084.**
- It places a process on a core, a placement ADR-0079 D1.5 says needs "its own ADR".
- It amends ADR-0074 D8.1-D8.2 and ADR-0079 D3 W1, and reopens ADR-0072 Q7.
- It makes the formal amendment of ADR-0072 Q4 that ADR-0083 A3 (a) placed with R0546.

The ADR has the five §7.5 parts. Its Alternatives section is real: thirteen alternatives, each with a reason. Two things in it do not hold:
- Alternative 3 ("three buffers ... rejected by evidence") rests on a model that does not model the hold the ADR specifies (B1).
- Alternative 4 ("the explorer covers it exhaustively") is not true (C1).

## 5. Findings

### BLOCKING

**B1 - As specified, the hold makes four buffers behave like three. The model that justified "N = 4" used a different hold. The hold's own safety rests on an unstated bound.** (`adr:58` D4.1, `adr:61-62` D4.4-D4.5, `adr:127` D11 hold row, `adr:186` Alternative 3; `spec:105` 4.2; `proto/p1_steady.py:30,38`; `proto/smp_flip_worker_main.c:73`; `it:10,18`)

*The defect.*
- **(a) The specified hold.** D4.5 holds the buffer that leaves the screen "busy until `t_issue + hold`", with hold = one period + 1 ms (21,000 us) when the offset is latched. D4.4 and SPEC 4.2 release holds only "at its target".
  - A hold of 21 ms has not expired at the next target, which falls about 20 ms after the issue.
  - So just after each take the busy set is {new S, the previous S, the one before}, three buffers, plus core 0's D.
  - With N = 4 the cut finds no free buffer and drops.
- **(b) What the model did.** `p1_steady.py` models "hold one period" as expiry `t_issue + P` exactly (`:38`), released at a target when `u2 <= t` (`:30`), with no issue jitter. That releases the hold at the very next target, which is a knife-edge.
- **(c) What happens with the specified rule.** I re-ran the model changing only the hold, with N = 4 at every publication phase *u* and round trip *r* of the committed grid:

| hold rule | `fdrop/frep` per 2,000 periods (every u, r) |
|---|---|
| the committed model: expiry `t_issue + P`, no jitter | 0/1 |
| the same, with 50 us of issue jitter | 531-532 / 531-532 |
| ADR D4.5: 21,000 us, released at targets (D4.4) | 666 / 667 (a third of the fields) |
| 21,000 us, released at expiry between targets | 666 / 667 for u < 1 ms, else 0 |
| SPEC 4.2 and the prototype worker: `t_issue + P + hold_us` = 41 ms | 1,000 / 1,000 (every other field) |

  - The release-at-expiry variant drops while the beat carries the cut phase through that window, a few hundred milliseconds every 12 s.
- **(d) Inconsistent definitions.** The ADR says `t_issue + hold`. SPEC 4.2 and `proto/smp_flip_worker_main.c:73` say `t_issue + P + hold_us`.
- **(e) The hold's safety rests on an unstated bound.** The hold is anchored at the **issue**. A latched offset is applied at the first sync after the firmware writes it, which can be as late as the reply. So "issue + P + 1 ms" is safe only if the round trip is below 1 ms.
  - Nothing states that bound.
  - S4 checks the round trip only at sitting (a), and against the unsourced 800 us (C3).
  - Sitting (b)'s rule does not bound `frt` at all (D12.3 F2 bounds `fskew` and `late`).
  - A slow reply in sitting (b) frees a buffer the display is still scanning, and core 0 draws into it: the tear the release exists to remove, created by the release.
- **(f) The explorer modelled a different rule.** It models the hold as a vsync count (`HOLD_VS`) with the offset applied at the post instant (C1). It validated a rule the ADR does not specify.
- **(g) Answer fidelity.** "N = 4, fixed" reverses what Francesco answered at Q7 (a). The question offered him "the buffer count (3 or 4)" as one of the numbers "the session fixes ... after sitting (a)". The ADR lists it as an addition (A-Q1 (xi)) and turns a grant of three into a STOP (S3). A reversal of an answer must be put to him as a reversal.

*Required fix (Gate 1):*
- Redesign the latched branch's hold, and give it one definition across the ADR, the SPEC and the prototype. Options, for the author to choose and justify:
  - anchor the hold on the **reply**;
  - release at expiry between targets (D5.4 already lists "release holds" as a reason to leave the spin);
  - release at the first target after a predicted latch, once sitting (a) locates the latch;
  - five buffers if the firmware grants them.
- Re-run a time-driven model with the specified rule, issue jitter, `frt` and publication jitter (B2). Show the drop rate against F4's bound before claiming "N = 4".
- State the round-trip bound the hold relies on, and check it on every F boot: a counter of holds released before their reply plus margin, or an `frt` maximum in the pass rule.
- Present N = 4 to Francesco as a change to his Q7 (a) answer, with the evidence that survives this fix.

**B2 - The pass rule's cadence clauses F4 (and F1) are very likely to fail for a reason that is not tearing. Nothing measured before sitting (b) can set them.** (`adr:63` D4.6, `adr:130-133` D11, `adr:141-145` D12.3 F1, F4; `spec:247` (g); `proto/p1_steady.py` (no publication jitter); `g0:216`)

*The defect.*
- **(a) Where repeat/drop pairs come from.** Newest-wins turns a publication that lands near a target into a repeat followed by a drop (D4.6 says so). The publication instant is the end of the step that closed the field, plus the drain and the 1.3 MB clean, so it jitters field to field.
  - On *State of the Art* one step lasts up to 12.7 ms (45,210 cck, G0 2.3).
  - On the other titles the jitter is unmeasured.
  - The governor's field is 19,967 us against the display's 20,000 (`main.c:1524`, `period_us` 19,999-20,000), so the publication phase drifts about 33 us per field and crosses every target every ~600 fields (12 s).
- **(b) The reviewer's model.** One publication per 19,967 us with independent uniform jitter of width W, newest-wins at 20,000-us targets, counted per 250-vblank window over 12,800 fields:

| W | windows over F4's 2 % (of 51) | worst window (`fdrop` + `frep`) |
|---|---|---|
| 0 | 0 | 1 |
| 0.3 ms | 0-2 (five seeds) | 5-7 |
| 0.5 ms | 7 | 9 |
| 1 ms | 18 | 13 (above D11's 5 % ceiling of 12.5) |
| 2 ms | 22 | 27 |
| 5 ms | 29 | 63 |

- **(c) F4 is required in every window.** F4 must hold "in every 5-second window after `t` = 30 s". Unless per-field publication jitter is below about 0.3 ms, F4 fails on most boots of every title, and F1 (`fl` >= 0.97 x 250) with it.
- **(d) The rule holds the new design to a standard the old one never met.** The phenomenon, a field shown twice and its successor never, exists today, uncounted and hidden inside the tear. The pass rule asks of the new design what the old one is never asked.
- **(e) No data reaches the threshold before it is fixed.**
  - Sitting (a) runs **without the machine** (D9.1), so it measures nothing about publications.
  - D11 gives F1, F3 and F4 a range and a default but **no rule** linking sitting (a)'s data to a value.
  - The prototype's steady model fixes the publication phase per run (no jitter), and Gate 0's "the expected beat is rarer" (G0 5.3 F4) ignores jitter.

*Required fix:*
- **(i)** Measure the publication jitter, `fage`, `fdrop` and `frep` on the board before the threshold is fixed. The cheap way is a measurement boot (or one per title) of Part A's Kickstart flip image, cut at the old point, added to sitting (a): instrument only, nothing judged, R0540's way.
- **(ii)** Then put the cadence question to Francesco. The structure he approved at Q6 contains F4, and the fixed-lag queue was excluded by Gate 0's scope; both are his. The options:
  - F4 and F1 judged at a threshold derived from the measurement;
  - F4 recorded, not judged, with his words on judder deciding (F7);
  - the fixed-lag queue (R-FLIP-JITTER's cure) brought into scope.
- **(iii)** Only then declare F1-F4 before sitting (b)'s capture.

**B3 - D11's application-model table and the stop rules misread the physics. The most favourable outcome stops the release, and one of the two named models has no observable in sitting (a).** (`adr:16` Context 3, `adr:108` D9.5, `adr:113-117` D10 S1-S5, `adr:127-128` D11 hold and *phi* rows; `spec:166` 9.3; `g0:207` 5.2)

*The defect.*
- **(a) A sync-latched offset leaves no seam.** If the firmware's "set virtual offset" takes effect at the vertical sync, every scanned frame is whole. Every photograph shows one buffer, and no *phi* produces a seam. The signature is "`none` at every step".
  - D11 maps hold = 21,000 to "the seam row stays within a band of 10 rows over at least 6 consecutive steps and then jumps".
  - "Neither" is S5, which stops the release.
  - So the cleanest outcome, a latched flip with no tear possible, **stops the release** under S5.
  - The confusion starts at Gate 0 ("latched at the vertical sync (the seam would then not move with the phase)", G0 5.2).
- **(b) The "band then jump" signature is a third physics.** It is the firmware applying the offset at a **fixed scan position inside the picture**, for example deferred to its own interrupt. There no *phi* removes the tear. D11 labels it "latched" and assigns a hold. Only S2's empty U would stop it, by accident.
- **(c) No observable for the latched case.** The photographs cannot locate the latch instant, which the hold and *phi* need in that branch. As designed, sitting (a) yields no number for them.
- **(d) U is defined twice.** SPEC 9.3 takes U from the `none`/`edge` **steps**, at 1 ms resolution, against a blanking the project puts at about 0.8 ms (C3). D11 says U is "the interval around the seam row's wrap" (from the fit). With the step reading no step may fall inside the window, U reads empty and S2 fires, though a good *phi* exists between steps.

*Required fix (Gate 1, before sitting (a), the only time these rules can be judged honestly, as SPEC 14 (6) says):*
- Enumerate the outcomes with their signature, hold, *phi* rule and stop disposition:
  - **O1** a seam linear in *phi*: applied at once; hold 0; *phi* and U from the fit.
  - **O2** no seam at any *phi*: latched at the frame boundary; hold required; *phi* needs an observable, below.
  - **O3** a constant seam over a *phi* range, then a jump: applied at a fixed scan position; no *phi* cures it; stop.
  - **O4** anything else: S5.
- Give O2 an observable. For example, a calibration mode that cycles three or more buffers carrying distinct large digits, so that a short video shows a repeated or skipped digit where the post misses the latch as *phi* sweeps; or a fine sweep near the predicted latch. Show it is decidable.
- Make S2 decidable at the sweep's resolution: U from the fit in O1, never from 1 ms steps alone.

### CONDITIONS (to be met in the revision, before A-Q1 goes to Francesco)

**C1 - The exhaustive explorer covers nothing, and the record presents it as the safety proof.** (`adr:17` Context 4 (a), `adr:65` D4.8 (iii), `adr:187` Alternative 4; `spec:88-94` 3.5 T-EXPLORE, T-MUT; `it:34` (xvi); `proto/p1_explore.c:64-68,117-125`; `proto/README.md:7`)

*Why the bound is vacuous.*
- At 2 fields x 2 vsyncs core 0 draws into buffer 1 (its initial D) and buffer 2 (the only choice at the first cut, since buffer 0 is busy and buffer 1 is D). It never reuses a buffer, so I1-I3 cannot fail.
- The committed outputs show it: `core0 drops=0` in every exhaustive run, and the unsafe configuration N=4/hold 0/latched reports 0 exhaustively while the random 8x8 run finds 1,747,463 violations.
- My re-runs of the three "killed" mutants at the exhaustive bound all report 0 (What I ran).

*Three modelling gaps.*
- The draw is checked at one instant, at field start after publication (`:64-68`). The real draw runs from the cut to the next cut.
- The display fiber's "scan-out step" (`:117-125`) checks nothing.
- The offset is applied at the post instant, with the round trip not modelled, and the hold is a vsync count, not a time.

*How the record presents it.*
- The random 8 x 8 runs are meaningful evidence for the model as modelled: unsafe configurations and mutants found, safe ones clean.
- But the ADR, SPEC T-EXPLORE (whose pass criterion is the vacuous counts) and the Italian page ("33 milioni di ordini di esecuzione provati uno per uno") present the exhaustive count as the safety proof.

*Fix:*
- An exhaustive check at a bound where every killed mutant and every unsafe configuration **is found exhaustively**, sensitivity demonstrated. A stateful explorer with visited-state hashing over the abstract state is the usual way.
- The display fiber asserts `scr != c0.d` at every scan step.
- Core 0's draw is modelled as spanning cut to cut.
- The application falls between post and reply.
- The hold is in time.
- The claims in the ADR, the SPEC and `it:34` are restated to match.

**C2 - The descriptor's fill order lets core 2 run before the handover.** (`adr:24` D1.2 "filled by address-of before the start word"; `spec:100` 4.1; `proto/smp_flip_worker.S:28-37`)

*The defect.*
- The assembly loads `g_flip_ctx` word 0 **once**, before the start wait, and then polls `[x19 + 256]`.
- Secondaries are released at boot (`smp_rpi4_release_all`, `main.c:2847`), long before `ks_on_start`. A descriptor filled at `fc_start`, which "before the start word" permits, is 0 when core 2 reads it.
- Core 2 then polls physical `0x100`. If that word is non-zero it calls `smp_flip_worker_main(NULL)`, which can post mailbox messages while core 0 owns the mailbox at boot. That interleaving is exactly what D3 exists to prevent.
- Denise's worker avoids this because `g_den_ctx` is filled "IMMEDIATELY before the release by address-of expressions only" (ADR-0081 D2.4; `main.c:2838-2844`).

*Fix:* the same rule, written into D1.2 and SPEC 4.1, for both the Kickstart image and the calibration image. Pin it with a check, or reload the descriptor inside the wait and require it non-zero.

**C3 - §6.4 and Q3 (a): unsourced display timing acts as a decision threshold, and most other thresholds carry no stated basis.** (`adr:113-116` S1, S4; `adr:127` D11 slope; `adr:53` D3.5; `verify_quotes_gate1.sh` arithmetic "30 lines of a 750-line frame", "720 active lines")

*Display timing used as a threshold.*
- The project's 800 us blanking and the CEA mode-19 timing (750 total, 720 active lines), both graded [unverified] by the record itself, decide three things:
  - S1 ("the blanking in rows");
  - S4 ("the round trip's maximum exceeds the blanking");
  - D11's slope bound [10, 40] rows/ms, centred on 26.7 = 512 / 19.2 ms.
- That is display-hardware knowledge used as authority, which Q3 (a) and §6.4 exclude. Sitting (a) measures the slope and U directly; the rules should use the measured quantities.
- S4's round-trip clause also stops on a constant offset, which *phi* absorbs; only the spread matters, and S2 already reads it.

*The throttle flags.*
- D3.5's "the throttle flags 'occurred since boot' are sticky (bits 16-19), so a reading up to one second old cannot hide an event" is not in the admitted wiki copy: 0 lines match `30046` or `throttl` in `releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md`.
- The repository's comments disagree on the bit numbers (`am_fb_rpi4.c:850` "18/17/19", `main.c:622` "17/18/19", the ADR "16-19").
- Grade it [unverified]. Do not rest an argument on it; the move is safe anyway, because sampling improves from 5 s to 1 s.

*The other thresholds.*
- Give a basis table, as R0544's Gate 2 C1 required, for every other threshold that decides something:
  - F1 0.97; *L_late* 150 us and its "+25 %"; F3 100 us; F4 2 %;
  - F5's "`max_step_cck` not above 1.10 times R0543's per-title maximum": a new threshold, in no bound of D11 and not in R0543's rule;
  - `fstall` at 100 fields; the 100 ms teardown; the health query's 4 ms and 8 ms;
  - the anchor's [19.5, 20.5] ms; the 2,048-byte stack bound ("derived from nothing but margin", D1.4);
  - S2's factor 2 (U >= 2J, where the landing spread needs U >= J);
  - D11's 8 rows, 8 steps, 10 rows and 6 steps; the hold's "+1 ms".
- For F1, F3, F4 and F5, which sitting (a) cannot measure (B2), either fix the values at ratification or state the rule that turns sitting (a)'s data into each value. Q7 (a) gives the session numbers "fixed by sitting (a)", not discretion.

**C4 - J cannot be computed from what the instrument prints.** (`adr:114` S2, `adr:131` D11 F2; `adr:87-88` D7.1; `spec:108` 4.2.5, `spec:162` 9.2)

*The defect.*
- S2 defines J from the 99.9th percentile minus the minimum of `fskew`, plus the same for `frt`. The block prints `fskew` as p50/p99/max and `frt` as max only.
- The histogram covers [-200, +1,000) us, so a maximum above 1 ms is clipped, not measured.
- In calibration mode the statistics are per 5-second window, while a step lasts 12 s.

*Fix:* define J from printed statistics, or print what J needs. Track the exact maximum and minimum outside the histogram. In calibration mode, make the statistics per step.

**C5 - The photographs: exposure physics and a camera artefact the reading rule ignores.** (`adr:105-107` D9.2-D9.4, `adr:113` S1, `adr:236` R-FLIP-CAMERA; `spec:166-170` 9.3-9.4; `it:67`)

*Exposure.*
- Two complementary buffers alternate every vblank. An exposure of half a frame or more blends each row toward grey.
- D9.2 rightly corrects the "at least a frame" put to him at Q6. But "fast shutter, as the phone chooses in a lit room" is typically 8-16 ms, which is exactly that regime.

*Rolling shutter.*
- A phone's CMOS rolling shutter reads rows over many milliseconds. A display alternating every 20 ms therefore puts **a second, camera-made seam** at a row that changes from photograph to photograph. This is the reviewer's general knowledge of such cameras, [unverified] for his phone.
- S1 ("the seam row at one *phi* varies ... between the photographs of that step") can then fire on the camera's seam and stop the release.
- A camera seam in a step whose truth is "none" can be read as a flip seam.

*Fix:*
- The reading rule takes **the seam at the same row across photographs**, with at least three per step, and S1 is defined on that seam.
- Offer him a short video per step as an option. It is easier for him, and the flip's seam stays still while the camera's rolls. Since he answered "foto" at Q6, it goes in A-Q3 as a choice.
- Consider flipping every second vblank in the calibration mode, so that each row's content is stable for 40 ms.
- Widen R-FLIP-CAMERA, and clarify "or between two flips' worth of photographs" (S1), which I cannot parse.

**C6 - Smallest Correct Change (§6.5): the deletion of R0510-B's dormant code does not belong in this release, as written.** (`adr:100` D8.6, `adr:99` D8.5, `adr:203` Consequences; `adr:87` D7.1; `spec:225` 12.2, `spec:247` (i))

*Why it does not belong here.*
- The deletion is not needed for the objective. Under the flip core, `vs_poll`'s two calls can simply sit under `#ifndef AM_CORES_FLIP` (SPEC 4.4 M3 already requires that they not run).
- It amends two ratified texts of his: ADR-0081 D6.2 refusal (13), and ADR-0082 D1's deny-list and CD7's exemption.
- It changes the image the acceptance reading measures, which R0460's 6.3 % layout lottery covers.
- It costs the rollback property: `-DAMINDS_FLIP_CORE=OFF` would no longer reproduce R0543's shipped image byte for byte, the property ADR-0082 D1.3 established for the cores.
- It removes the possibility of a byte-level proof for H (C9).

*Two contradictions in the record.*
- The record contradicts itself on a failed sitting. The Consequences say "a failed sitting leaves the code deleted and the flip off". D8.5 says a failed sitting leaves the branch unmerged, "as evidence", so `main` keeps the code.
- D7.1 prints ` flip: off` in "an image built without the option". That changes every non-flip image's status line and breaks Part A's OFF identity (SPEC 12.2), unless it waits for B3, which nothing says.

*Fix:*
- Move the deletion to a later small release or to the closure, and keep ` vs: off` in non-flip images.
- If it stays, justify it against §6.5 explicitly, settle its fate on a failed sitting, and place the token change at B3 with its own proof.

**C7 - The default at the freeze: the refusals, the identity and the pins.** (`adr:99` D8.5, `adr:96` D8.2, `adr:174-176` D16)

*The refusals.*
- D8.5 computes `AMINDS_FLIP_CORE` ON "iff `AMINDS_SMP_CORES` computed ON and not `AMINDS_FLIP_CAL`".
- The H, W and K recipes type `-DAMINDS_SMP_CORES=ON` together with `AMINDS_BOARD_HASH`, `AMINDS_CORES_K` or `AMINDS_CORES_FORCE_WAIT`, each of which refusal (16) rejects with the flip core.
- Unless the computed value is OFF wherever a refusal would fire, those recipes stop configuring after the merge, R0544's H recipe included.

*The freeze proofs.*
- The freeze needs ADR-0082 D11.4's proof: the default Kickstart image equals the sat F image byte for byte, and the H, W, K and bench images are unchanged by the flip of the default.
- The freeze commit edits `CMakeLists.txt` again, so the fourth layer's declared patch and its sha256 pin must be re-cut in that commit.
- Row (7d)'s C view (D16.1, "`AM_CORES_FLIP*` resolved by the same fail-closed evaluator") must say in which direction the macros resolve, and must describe the new shipped image after the flip.

**C8 - Sitting (b): the named scenes, the outcome table, and A-Q2 (b).** (`adr:140` D12.2, `adr:146-149` D12.3-D12.4, `adr:249` A-Q2; `spec:192-199` 11.2, `spec:207-211` 11.4-11.5)

*The named scenes.*
- The *State of the Art* F boot stops at `t` = 180. The scenes Q6 named, which he approved, are `t` = 155-190 **and the dancers' finale**, which R0510's reading places at "frames ≈ 11,000-12,750" (`releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md:17`, about `t` = 220-255 s at 50 fields/s).
- He cannot judge two of his own scenes.
- Fix: run that F boot to the demo's end (at least 256 s). The speedup reading's and the tier rule's windows stay cut at 180.

*The outcome table.*
- A pass is F1-F6 **and** F7 "gone". No outcome is written for "gone" with F1-F6 failing (B2 makes that the likely case), nor for "gone" with F5 at tier 2.
- His statement "decides" (Q6) only if every combination has a declared outcome. Write the table.

*A-Q2 (b).*
- A single *Capricorn One* S boot leaves F5's same-day tier-1 reading undefined on two titles. Say what F5 uses then, or drop (b).

*`statement.txt`.*
- Any ambiguity in his words is resolved by asking him, never by mapping them.
- The question on picture and sound is asked "apart from the tearing": the tearing, one field per frame and 10 ms of latency are intended differences.

**C9 - R0544's frozen tools need not be edited for the speedup reading. The H recipe's amendment must be named as what it is.** (`adr:152` D12.7, `adr:220` Amends row 11; `spec:233` 12.4)

*The speedup reading.*
- `--shipped-commit` is optional in `speedup_reading.py` (usage `:7`; the check runs only `if o["shipped"]`, `:297`).
- R0546's rule script can run it without that option and make the amended machine check itself, leaving R0544's frozen reader untouched.

*The H recipe.*
- `build_hash_images.sh`'s check is unconditional (`:37`).
- If it is amended, the change narrows a ratified decision of his, ADR-0083 D1.7 and D2.4, ratified today. D12.7 calls it amended "by annotation", which contradicts Amends row 11 ("amendment of an assertion"). Label it an amendment, annotate ADR-0083 at D1.7 and D2.4, and name it so on the Italian page.
- If C6's deferral is taken, a stronger proof is available: H at the release commit against H at the base, compared with `cmp` after normalising the 40-hex `AM_BUILD_ID` (N1).

**C10 - T-CUT's expected values are wrong.** (`spec:138` 6.3)

*Cut off, `mix`.*
- With the cut off, `mix` counts publications whose buffer received rows after a marker. That is the wrap-spanning steps: **1,074** on *State of the Art* (ADR-0072 Context 12), not the 1,029 frames whose *content* differs from Form C. Rows equal in consecutive fields hide the other 45.

*Cut off, the chain.*
- With four buffers and the cut at the old point, the stale band of the next frame comes from a buffer last drawn three or four flips earlier, not two. So the per-flip chain does **not** equal HEAD's two-buffer Form H chain.

*Fix:* state structural expected values, and compare with HEAD's chain only at N = 2.

**C11 - ADR-0072 Q4's replacement text, and E-PRES-FULL's in-clock content.** (`adr:161` D14.2, `adr:78` D6.2; the state file's R-PRES-FULL row)

*The replacement sentence.*
- The proposed sentence says the replacement "is a wait at a line start ... decided by the release that moves the consumer". That decides the form and defers the decision in one breath.
- ADR-0083 D3 "decides no replacement". R0546 does not fire E-PRES-FULL, so it has nothing to decide.
- Fix: write that the release which moves a consumer decides; Q4's own alternatives and ADR-0079 D2.5's wait form are on record.

*The in-clock content.*
- The register row describes `fb_on_frame` as "a no-op" inside the clock. With the cut on, a full log runs `ks_cut` in the clock: `set_field`, plus an acquire load of a cell core 2 writes.
- Annotate the row, and state §17.3's reading of the cells as in section 3.

**C12 - A-Q1 is not exhaustive.** (`adr:247`, `it:26-52`) These additions are in the ADR or the SPEC and in no A-Q1 item:
- the 2,048-byte stack bound (D1.4);
- F5's `max_step_cck` factor 1.10 (D12.3);
- the teardown with its 100 ms bounded wait (D15.2);
- `fstall` at 100 fields and `WARNING flip-stall` (D15.1);
- `WARNING flip-anchor` and "three refused re-anchors make the refusal word" (SPEC 5, absent from the ADR altogether);
- the anchor's [19.5, 20.5] ms window and its fallback (D5.2);
- the health query's timing exclusions (D3.5);
- the rule script's validity rules V1-V8 and exit codes (SPEC 11.3; ADR-0083 A-Q1 (viii) listed its own);
- `statement.txt`'s fixed keys (SPEC 11.5);
- ` flip: off` in images built without the option (D7.1);
- CD7's deny term and exemptions (D8.5);
- FG7's "printed once", marked "proposed" (SPEC 7.2);
- Amends rows 1, 2, 5, 8, 12, 13 and 14, annotations of his ratified ADR-0079, ADR-0083 (today's), ADR-0052, ADR-0058 and ADR-0059, which neither A-Q1 nor the Italian page names.

Two framing points:
- B1 (g): N = 4 is a reversal of Q7 (a), not an addition.
- Q10 promised "one short ADR-0084 (D1-D11)". The draft has D1-D17 over 255 lines; say so to him.

**C13 - The health query's round trip is unmeasured, and the flip's timing depends on it.** (`adr:53` D3.5, `spec:107` 4.2.4)
- Core 2 makes a two-tag property call once a second, "only when the next target is more than 8 ms away". Its round trip has never been measured: R0447's 1,846 us was a clean plus a flip.
- A slow reply makes a late flip, and `late` > 0 fails F2.
- Fix: the calibration image runs the health query on the product's schedule and prints its round-trip maximum, so that sitting (a) measures it for free.

### NOTES

- **N1** H embeds `AM_BUILD_ID`, the 40-hex commit (`main.c:2810`; `tools/build_identity.cmake`). SPEC 12.2's identity matrix cannot find H byte-identical across commits: normalise the id or exclude H.
- **N2** The calibration recipe (`spec:186`) omits `-DAMINDS_FLIP_CORE=ON`, while refusal (15) makes the calibration image "FLIP_CORE with FLIP_CAL". Reconcile the two.
- **N3** On the `stat` cell:
  - The seqlock's writer must increment with a plain load and store, not `seq++` on an `_Atomic` (ADR-0081 D4 rule 7, the K cell's lesson, D9.2).
  - With D7.1's fields the cell outgrows 128 bytes; give it its own ADR-0075 D5 spacing statement.
- **N4** F1-F9 police instructions, not data addresses. Only F9's text rule stops an `extern` read of machine memory from the worker. A rule that every `adrp` or literal data address in the range resolves to an allow-listed symbol (`fw_mbox`, the shared block, the unit's `.bss`, `g_flip_ctx`) would close that.
- **N5** `FATAL flip-mbox` prints and continues (D3.3), unlike the project's other `FATAL` lines. Either name it differently or say why.
- **N6** With the cut on, `mix` = 0 is a consequence of the code path (the counter is zeroed at the marker and the buffer is closed there). It tests the closing-buffer discipline, not T2's absence; say so.
- **N7** D13's "at most one period" holds in the at-once branch. A latched offset whose post misses the latch adds a period. Read `fage`'s maximum against Q5's "at most one field" in each branch.
- **N8** `back` carries `tail` in 32 bits while `head` is 64-bit, so the reservation loop misreads after 2^32 publications (2.7 years at 50 Hz). State it, or compare modulo 2^32.
- **N9** R-ORACLE-MINUTE: the ledger asks R0546 to declare whether anything the board hash covers changes. Make the sentence explicit (`src/machine` and `include` untouched, H built with the flip core off); D15.3 implies it but does not say it.
- **N10** The sweep's 21 steps include -10,000 and +10,000 us, which are the same phase. There are 20 distinct phases.
- **N11** On Gate 0's A-iv: the datasheet's page count is still not stated, only its 166 text-layer pages. My reproduction of the sweep is identical, and I could not count pages either. Carry it as [unverified], as Gate 0 does.
- **N12** The first re-anchor's default (250 fields) sits exactly on F3's 100 us worst case, with zero margin. It matters only before `t` = 30.

## 6. The thirteen points asked

1. **Fidelity to his answers:**
   - Q1, Q2, Q3, Q5, Q8 and Q9 are applied.
   - Q7 (a) is reversed for the buffer count (B1 (g)).
   - Q6's "statement as the deciding layer" lacks an outcome table (C8), and its named scenes are cut off by the 180-s stop (C8).
   - Q3 (a) is breached in spirit by the CEA thresholds (C3).
   - Q10's "short (D1-D11)" is not met (C12).
   - The fold-in of R0544's sittings follows ADR-0083 A4 (b) correctly in kind.
2. **A-Q1's completeness:** thirteen omissions (C12).
3. **§6.4:**
   - The citations grep (276 checks), and the display registers are rightly unused.
   - The 800 us figure and the CEA timing act as thresholds (S1, S4, D11) (C3).
   - The sticky throttle bits are unsourced (C3).
   - Every other threshold lacks a stated basis (C3).
4. **The buffer protocol:**
   - The one-word `back` and the reservation of unconsumed slots are sound in the model, and the random 8 x 8 runs support them.
   - The exhaustive explorer is vacuous (C1).
   - The equivalent-mutant claim for `MUT_BUSY_LATE` is right. While the request is in flight, the newest slot is still inside [old tail, head) of any `back` core 0 can read, so it stays reserved; the order is defensive.
   - Liveness holds: core 0 never waits, and the status read and the teardown are bounded.
   - The N = 4 justification fails for the hold the ADR specifies (B1).
5. **The mailbox:**
   - Read from the code, no core-0 caller remains in a flip-core image after the handover if Gate 3 places `vs_poll`, the flip and the health query as SPEC 4.4 says.
   - `kernel_main` calls nothing after the Kickstart stage (`main.c:3634-3644`: print, flush, return), and `ks_on_status` is reached only through the stage's function pointer, after `ks_on_start`.
   - The guard is a sound backstop.
   - The real hole is the descriptor's fill order (C2).
   - Moving the health query is safe for ownership. Its round trip is unmeasured (C13), and the stickiness argument is unsourced (C3).
6. **ε = 0:**
   - Presentation is output-only, and nothing touches `src/machine`, `include/` or `reference/` (D15.3, SPEC 12.1).
   - Part A's OFF identity is broken as written by D7.1's ` flip: off` (C6).
   - H cannot be byte-identical across commits (N1).
7. **F1-F9 against W1-W9:**
   - F1-F9 are a coherent inverse, and the Denise scan passing unchanged on an image that holds both (proto P3) is the right coexistence proof.
   - There is a data-address gap (N4).
   - On the board, coexistence costs heat (R-FLIP-POWER) and nothing structural that I can find.
8. **D11:**
   - The application-model table is wrong (B3).
   - The decision thresholds are the author's, with no basis (C3).
   - F1-F4's values have no rule from sitting (a) (C3, B2).
   - As written they are not acceptable under Q7 (a).
9. **S1-S5, F1-F7, sitting (b):**
   - S1 rests on an unsourced figure and on photographs that can carry camera artefacts (C3, C5).
   - S2 cannot be computed (C4).
   - S5 fires on the best outcome (B3).
   - F4 is very likely to fail for a non-tearing reason (B2).
   - The fold-in of R0544's acceptance respects A4 (b). Editing `speedup_reading.py` is unnecessary, and the H recipe's change is an amendment of ADR-0083 D1.7 and D2.4, to be named as such (C9).
   - The contingency contradicts itself on the deleted code (C6).
10. **The dormant-code deletion:** it does not belong in this release under §6.5, as argued in C6.
11. **The frozen assertions:**
    - The fourth declared-hunk layer is the right mechanism, as R0543's third layer was. It must be re-cut at the freeze (C7).
    - The ADR-0072 Q4 text amendment is due here by A3 (a), but its wording decides what it says is not decided (C11).
12. **Testability and Gate 3:**
    - The SPEC is detailed and mostly implementable.
    - The hold definition differs between the ADR and the SPEC (B1 (d)).
    - T-EXPLORE's criterion is vacuous (C1), and T-CUT's oracles are wrong (C10).
    - The descriptor's fill order is under-specified (C2), and J is not computable (C4).
13. **The bench burden:**
    - Sitting (b), at eight or nine boots in about 30-35 minutes with the run sheet in Italian, is in line with R0543's.
    - Sitting (a), at 21 steps x 2 photographs in 12 s each, is feasible but fragile (C5). A video per step is lighter for him and more robust.
    - The 15-minute estimate stands. The risk of a repeated sitting comes from the reading rule, not from his effort.

## 7. The Gate 0 record against the two families

- **Family A:**
  - The display sweep is shown and reproducible (I reproduced it identically).
  - The not-read list carries reasons, including `vc4`, which ADR-0073 S5 does not admit.
  - A-iv's page count remains open (N11).
  - The firmware wiki was swept for the vsync tag and for the offset's timing: it states neither, and it states the offset response may differ from the request. A-v is respected.
- **Family B:**
  - The tag is graded hypothesis-grade and measured, and two physics are kept open for the 218/218 long waits. That is good weighting.
  - The one weighting slip is the physics of a latched offset (G0 5.2), which became B3.
  - The CEA figure is graded [unverified] in G0 8 and then used as a threshold downstream (C3).

## 8. What goes back, and to which Gate

- **To Gate 1** (ADR-0084 revision 2, the SPEC, the prototype and the Italian page): B1, B2 (i) and (iii), B3, C1-C13, and whichever notes the revision takes.
- **New questions for Francesco**, to go with A-Q1:
  - B2 (ii): how cadence is judged, or whether the fixed-lag queue comes into scope; both touch his Q6 structure and Gate 0's exclusion.
  - B1 (g): the buffer count as a change to his Q7 (a).
  - C5: video as an alternative to photographs.
  - C6: if the deletion stays.
  - C9: the amendment of ADR-0083 D1.7 and D2.4.
- **Nothing returns to Gate 0.** Q1-Q10, the mechanism (a flip worker on core 2, no display register, no GIC), the escalation and the scope stand. The design is right in kind; its correctness argument and its measurement rules are not yet.

---

## Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)

**Three BLOCKING findings:**
- **B1.** The specified hold (21 ms from the issue, released at targets) keeps three buffers busy, so four behave like three: a third of the fields dropped in the latched branch, every other field under the SPEC's definition. The model that justified N = 4 used a knife-edge hold with no jitter. The hold's safety depends on an unstated sub-millisecond round trip. N = 4 also reverses his Q7 (a).
- **B2.** F4 and F1, required in every window, fail under publication jitter above roughly 0.3 ms through newest-wins repeat/drop pairs. That is a cadence effect unrelated to tearing, present but uncounted today. Nothing measured before sitting (b) can set their values.
- **B3.** D11's application-model table misreads the physics. A sync-latched offset gives no seam and is sent to the S5 STOP. The "band then jump" signature it calls latched is a fixed-position application that no *phi* cures. The latched branch has no observable in sitting (a).

**Before attempt 2:**
- ADR-0084 revision 2, the SPEC and the prototype resolve B1-B3 and meet C1-C13.
- The Italian page is updated so that what Francesco is told matches what was proved. In particular, the exhaustive count is no longer described as a proof (C1).
- The new questions of section 8 are put to him with A-Q1.

**Sound in kind, and to be kept:**
- the flip worker on core 2 entered from `smp_idle`;
- the inverse rule set and its checker, with the Denise scan unchanged;
- the single-owner mailbox with a closed-world check and a runtime guard (with C2);
- the one-word `back` and the reservation of unconsumed publications;
- the clean on core 0 before publication;
- the counter-and-tag schedule with re-anchors and no display register;
- the cut at the marker behind its own switch, with R16 (g)'s "no `ks_on_frame`" respected;
- a measurement sitting before a judged one, with a stop rule;
- the default merged only on a pass and his statement;
- ε = 0 by construction.
