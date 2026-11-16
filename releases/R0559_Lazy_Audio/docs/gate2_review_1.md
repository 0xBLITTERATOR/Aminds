# R0559 Gate 2: Architecture Review, attempt 1 (blind)

**Reviewed:** branch `r0559-gate0`, head `ed7a4453`, worktree `/home/francesco/aminds-build/r0559-wt`, read only. The base for every code citation is `main` `8259b2d8` (the worktree's `src/`, `include/` and `reference/` are unchanged from it). The documents reviewed are `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md` (draft revision 1), `releases/R0559_Lazy_Audio/R0559_Lazy_Audio.md`, `docs/research/r0559_lazy_audio/gate0_findings.md` with its `evidence/` (prototypes E, L1 and F), and `releases/R0559_Lazy_Audio/docs/domande_ratifica.md`.

**Model.** `gate-architecture-review` subagent, frontmatter `model: opus`, served as Claude Opus 5.5. The user-level `~/.claude/settings.json` sets `effortLevel: high` for that model, and the project's `.claude/settings.json` carries no model pin. The Machine Timing override does not apply (that phase closed on 2026-08-24). No fallback was observed.

**Authority.** This is a recommendation to Francesco. It does not pass the release past Gate 2.

**Reproduction made for this review.** One scratch reproduction was run in the session scratchpad: `git archive 8259b2d8` plus `evidence/prototype_E.diff`, and two mutants of it. Nothing in the worktree was touched. The results are under B1.

---

## 1. Verdict

**BLOCKED.** Three blocking findings (B1-B3). The mechanism itself is sound. I found no path in prototype E where a reader sees an unpaid debt. The blocks are all in the text Francesco would ratify:
- One equivalence claim is false.
- Two invariants are false.
- The structural check cannot hold the set closed in the way the text says it can.

All three are text and test-plan changes. None of them needs new research. A second attempt can be short.

---

## 2. What is genuinely new

This is the first state in the bus process's per-colour-clock engines whose **stored value is not the model's value** between observations:
- The exact counter is `aud_percnt_stored[x] - aud_lazy_debt` for a non-quiet channel.
- It is materialised only at a closed set of observation points.

ADR-0041 (R0432) skips evaluations that are no-ops: its stored state equals the ungated model's at every instant (ADR-0041 D4, `docs/adr/0041-audio-quiescence-gate.md:203`). R0481 skips pure reads. ADR-0061 A1 schedules the drive's boundary, but the drive's fields do not drift between boundaries. R0559 is the first release where the representation and the value differ inside the bus process. The precedent it sets will be reused by the lazy CIA (R-BUS-LAZY). Gate 0's escalation verdict is accepted as given.

## 3. Priority order (Manifest v2.2 §4.5 / §7.3) and the constraint above it

- **Scanline determinism (the constraint above the order).** Kept, and kept more strongly than §4.4 requires. Once paid, every exact value is the colour-clock value. Nothing reads a clock or thread state, and the debt counts calls (§17.5's prohibitions hold).
- **Historical fidelity.** Untouched. No arc, request, interrupt, sample or slot claim moves. ADR-0029 D2 and the Frozen Reference are unchanged.
- **Architectural correctness.** Prototype E is exact on every path I traced (§5 Q1). The proof apparatus has gaps (B1, B3).
- **Performance.** Measured on the host: core 0 -8.8 % on *Spooky Town*. On the board it is an estimate (C12).
- **Maintainability.** This is the real cost. Every future change to the audio engine must respect two invariants and an observation table. The rename and the check are the right mitigations, but they must actually close the set (B3).
- **Reproducibility and development convenience.** Unaffected.

The reading of §17.3 ("exactly as the Frozen Reference's bus loop does", "no estimate exists among them") is Francesco's ratified Q1 of 2026-11-07: a release may change how the bus process computes, provided every observation is exact. I verified the quotation in `releases/R0552_SIMD_Paths_Gate0/docs/q_domande_it.md:29` and in the ledger at `SIMD_PATHS_MILESTONE_STATE.md:79,272`. A deferred decrement paid before every observation is not an estimate. The amendment is within that reading.

## 4. Boundaries touched

- **§14.2 Layer Responsibility.** All mechanism changes are in `src/machine` (`am_chipset.c`, `am_machine.c`, `am_chipset.h`). The HAL is touched only through the `sizeof(am_machine_t)` pins (C10).
- **§14.3 No Leakage.** One new public surface: the non-mutating accessor `am_chipset_aud_percnt`. Tests and tools move to it. The tap (`am_chipset_audio_inputs`, `am_chipset.c:7653`) still reads only `aud_outsample` and `aud_vol`.
- **§14.4 HAL boundaries.** No HAL behaviour changes.
- **§15.6 State Ownership.** The chipset owns the three fields. The barrier (`am_machine.c`) mutates them through a chipset entry point. That is legal, but C1 recommends a non-mutating barrier.
- **§16.2 Component Isolation.** Audio state stays private to the chipset and to core 0. Denise, Paula, presentation and the cores schedule read none of it (verified: no audio-field read in `src/hal` except `dmacon` at `guest.c:1217`; none in `am_denise.c` or `am_paula.c`).
- **§16.3 No Hidden Coupling.** There are two couplings:
  - **Calls per colour clock (D7.1).** Named, and correct (Q3 below).
  - **Engine order inside the clock.** `aud_tick` runs at `am_chipset.c:7994`, before `cop_tick` at `:8166`. So a Copper write can land after the clock's audio evaluation, and the barrier can follow it with no audio tick in between. This coupling is **not named**, and it is exactly the window B1 is about.

## 5. The seven questions

### Q1. Exactness by construction: is the observation-point set closed?

**For prototype E as built: yes.** I traced every path in the list below and found none that sees an unpaid debt.

- **Readers of `aud_percnt` in `src/`:** `aud_arc` `:5436`, the fast path `:5812`, `aud_requiet` `:5697` (all after the O1 payment), `aud_dat_write_event` `:5329` (after the O2 payment), and the hash `am_machine.c:1276` (after the O4 payment).
- **Writers of the horizon's premises:**
  - `aud_quiet` at `:322`, `:700`, `:1844` (O2), `:2471` (O3) and `:5698`/`:5700` (evaluated clocks only).
  - `aud_state` in reset `:658-661`, in `aud_dat_write_event` `:5331` (write path, after O2), and in the arcs.
  - `dmacon` only through the SET/CLR tail (`:1380`, `:2404-2406`) and reset `:421`.
  - Every register write reaches `am_chipset_custom_write`: the CPU via `am_memory.c:843`, the Copper via `:4443`, the audio DMA and attach via `aud_deliver` `:5217`.
- **Interrupts and the derived IPL:** raised only in arcs or in the write path (`aud_ir` `:5164`, `:5332`). The arc clock is always evaluated.
- **DMA requests and slot claims:** `aud_dr` and `aud_dmasen` change only in arcs and in `aud_service`. `dma_slot_taken` is set only in `aud_service` `:5402`, inside the always-evaluated window `$0D..$13`.
- **The tap:** `am_bus.c:294` (outsample and vol only).
- **The barrier:** `am_machine_line_barriers` `:1454` calls `line_barrier`, on the bus thread, which pays first. Nothing else in the cores schedule touches the chipset's audio fields.
- **Reset and /KBRST:**
  - `am_machine_reset` (`:288`) goes to `machine_reset`: timing rewind at `:212`, then `am_chipset_reset` at `:219`.
  - The RESET instruction reaches `am_chipset_reset` at `:682`.
  - /KBRST goes through `am_input_port.c:367` to `am_machine_reset`.
  - E clears both fields. Even without that, nothing could observe them (M9, Q4).
- **State export and hash:** the only per-line state hash is `line_barrier`. The tools read no audio counter except `tools/research/run_guest_hash.c:61` (O7). There is no savestate.

The hole is not in E. It is in the **argument and the instrument**: see B1. The window "write inside a clock's tail, then a barrier, with no audio tick in between" exists, and two mutants are visible only there.

### Q2. Can the structural check hold the set closed?

**Not as designed (B3).** It counts names and two orderings, but:
- it does not pin the call sites of the readers it allows;
- it does not pin the writers of the premises (`aud_quiet`, `aud_state`, the stored counters);
- it cannot see whole-representation operations (`memcmp`, `memcpy` or `sizeof` of `am_chipset_t`).

Its idiom (comment-stripped greps, a loud failure on an empty strip, named blind spots, its own mutants) is the project's proven one and is sound as far as it goes.

### Q3. Is the debt/horizon, counted in `aud_tick` calls, correct?

**Yes.** For any sequence of calls, a skipped call does exactly what the base call would have done: one decrement per non-quiet channel in 010/011 whose counter is not 1, and no service, because hpos is outside `$0D..$13`. Equivalence is call for call, whatever hpos sequence a harness supplies, so hand-built timings in tests are safe.

The all-quiet early return (`:5768`) does not count a call. That is correct, because `aud_quiet == 0x0F` implies debt = 0 and left = 0 in E:
- a bit is set only on an evaluated clock, after the payment;
- with no non-quiet channel left after the loop, the prototype's `m == UINT32_MAX` gives left = 0;
- reset clears both fields.

DMACON writes pay and clear `left` at O3. A reset leaves every channel quiet, so a stale pair cannot be observed. Failed clocks (the `den_record_overflow` return in `am_bus.c:133` after the tick) are counted identically by the base and the lazy forms. No clock value is read, so the timing rewind at `am_machine.c:212` is harmless.

One gap: the text does not say what `left` is when no non-quiet channel remains (C6).

### Q4. Do the proofs and mutants kill the defects that matter? Are M3 and M9 equivalent?

- **M9 is equivalent. The claim is right.** `am_chipset_reset` sets `aud_quiet = 0x0F` (`:700`), and the only un-quieting events are O2 and O3. Both pay while every channel is still quiet, so nobody is charged, and both clear `left`. The accessor ignores the debt for quiet channels. The two fields are excluded from the hash and from `am_chipset_state_equal`. Holding it structurally is right.
- **M3 is not equivalent (B1).** It is visible in the per-line hash, which the release itself says will be byte-identical (draft D9). The same holds for an O2 variant (payment after the quiet-bit clear) that is not in the list.
- **Missing mutants that matter (C8):**
  - the O2 order;
  - the accessor (O7) and `am_chipset_state_equal` (O5), both new code that the proofs read through;
  - a window narrowed by one at the top (`$13`, channel 3's slot);
  - the titles' mutant runs on *Spooky Town* itself.

### Q5. Manifest and ADR compliance

- **Scanline determinism, epsilon = 0, and no estimate among the bus process's members:** met by construction.
- **Smallest Correct Change:** met. One deferred field. The rename is justified as the guard. Alternative (D) was declined.
- **No Magic:**
  - the window bound `6u` must be spelled from the slot constants (C6);
  - the IPC bound needs its source (C12);
  - "counter 0 excluded" and "min - 1" are derived;
  - the 5 ms of rule L is Francesco's choice and is recorded as such.
- **ADR text:** the consequences for ADR-0029 D1 and ADR-0041 D4 are not named (C4).

### Q6. Citations (§6.4)

No blocking citation defect.

| Citation | Checked against | Result |
|---|---|---|
| AHRM node00F2 | `node00F2.txt:19,28-30,47-49,92,96,98` | Every quoted phrase is there |
| node0013-0017, every audio register `W` | the five nodes | Correct |
| node0170, node0012 | the two nodes | Correct |
| Family A sweep, node lists | re-run with `LC_ALL=C grep -a -l` | Reproduced exactly (`period counter`, `perfin`, `percount`, `AUDxIR`, `AUDxDR`, `AUDxON` in 00F2 only; `length counter` in 00E4 and 00F2) |
| Figure 5-8 (A-iv-quater) | disposition "not re-opened, marked so" | Acceptable here: the claim is model-against-Reference exactness, and the Reference carries the same arc table |
| Francesco's quoted words (R0552 Q1/Q5/Q6, "R0558: Q1 b, Q2 audio", rule L, "quando sul PC ...") | the release records | All found |
| R0481's "lazily materialised counter" sentence | `releases/R0481_Audio_Event_Scheduling/R0481_Audio_Countdown_Fast_Path.md:43-47` | Correct |
| R0545's first-version bug at barrier 305,464 | `docs/research/r0545_bus_cia/evidence/audio_first_version_bug.txt:5` | Correct |
| R0558's S1 figures (100,088; 96,969-97,446; 151-156 k instructions; IPC 1.53-1.58) | `reading_row1.md:14,16` | Correct |
| ADR-0061 A1 (R0467, ratified 2026-09-17) | `0061-drive-and-medium.md:937-939` | Correct |
| Code line citations in D5 | the source | Correct to within a line |

One claim does not carry as applied (non-blocking, C7): "at least 124 colour clocks" (draft:16; findings:36, citing node0016). The node gives a recommended minimum ("should"). The model does not clamp (`am_chipset.c:1866-1872`).

### Q7. The board estimate, the sitting plan, and the questions

- **The estimate:** labelled honestly as an ESTIMATE, with its basis. Its "floor" is not a floor (C12).
- **The sitting plan:** consistent with Francesco's rule on identical PC output, and Bare-Metal Target Validation stays his.
- **The questions:**
  - Q2 and Q3 are real decisions.
  - Q1's option (b) contradicts the draft's own binding D8 T2, and its consequence is not stated. Option (c) is called a no-op by its own recommendation.
  - Q1 repeats B1's false claim.
  - One premise of Francesco's "Q2 audio" has narrowed and should be put to him (C13).

---

## 6. Blocking findings

### B1 - M3 is not "equivalent in effect": the instrument has a blind spot exactly where M3 (and an O2-order variant) are visible

**Claimed** at:
- draft D8 T3 (`adr_0041_a1_draft.md:120`): "M3 and M9 by nothing, and they are equivalent in effect ... no behavioural test";
- findings §7 item 3 (`gate0_findings.md:241`) and §0 item 5 (`:14`);
- Release Document (`R0559_Lazy_Audio.md:65`);
- domande Q1 (`domande_ratifica.md:9`): "2 (M3, M9) sono equivalenti in effetto, nessun test li vede".

The argument rests on "the next evaluated colour clock pays, and the 000 arc reloads". That holds only if **no observation falls between the DMACON write and the next `aud_tick`**. One can.

**The path:**
1. `cop_tick` runs after `aud_tick` inside one `am_chipset_tick` (`am_chipset.c:7994`, then `:8166`). A Copper MOVE to DMACON therefore lands after that clock's audio evaluation.
2. `am_machine_line_advance` steps until the line serial changes (`am_machine.c:1381`). `am_machine_line` then calls `am_machine_line_barriers` (`:1472`), which calls `line_barrier` (`:1454`) with no tick in between.
3. If the Copper's DMACON MOVE lands on the last colour clock of the step that closes a line, the barrier's payment (prototype E: `am_chipset_aud_flush`, first statement of `line_barrier`) runs with `aud_quiet = 0` and the debt unpaid.
4. The payment then subtracts the debt from the channels that were quiet when it accrued. The hash sees `per - debt` where the unchanged machine has `per`.

The trigger is a Copper DMACON write on the last colour clock of a step. With the 68000 STOPped, every step is one colour clock (`am_machine.c` `machine_step`, `am_bus_elapse(.., 1u, ..)`).

**Reproduced** (scratchpad):
- Setup: chipset only, the real `am_chipset_custom_write`, `am_chipset_tick` and the prototype's payment function. Channel 0 is in direct mode at period 300; channel 3 has period 200 and is quiet. 40 ticks, then a DMACON write of `$8200`, then the barrier's payment, then one tick.
- Result:
  - base and E: `percnt 260 0 0 200` at the barrier;
  - M3: `percnt 260 65515 65515 179` at the barrier;
  - all three equal again one tick later.
- The same set-up with an AUDx write (AUD3VOL) and the O2 payment moved **after** the quiet-bit clear (draft D6 clause 8's subject, absent from the mutant list): `0 0 179` against `0 0 200`.

Both are per-line-hash differences, which the release requires to be identical (D9, Q6 of 2026-11-07).

**Why no test saw it.** The Gate 0 harness writes, then ticks, then observes (`evidence/tools/audio_diff.c`: the write block, then `am_timing_tick` and `am_chipset_tick`, then the record). It never observes between a write and the next tick. The titles' mutant runs read two titles at 1,200 fields of barriers (`tools/mutants.sh`, `--fields 1200`). By the draft's own rule (D8 T3: an uncaught mutant "is either equivalent ... or a defect of the instrument"), M3 is a defect of the instrument.

**Required for attempt 2:**
1. Withdraw the equivalence claim for M3 in all four documents. Keep M9's, with the reason given in Q4.
2. Bind T2 to observe the full record **immediately after every write as well as after every tick**: the exact counters through the accessor, plus the O4 payment followed by a read. M3 and the O2-order mutant (add it as M13) must then be **caught by T2**, not only held structurally.
3. If it can be built deterministically, add a machine-level case with a Copper MOVE on the last colour clock of a line-closing step. One form: the 68000 STOPped, so a step is one colour clock.
4. Name the in-clock engine-order coupling (§16.3) in D7.
5. Keep D6 clauses 2 and 8 as the second line.

### B2 - Invariants 1 and 2 of D2 are false for the design itself

Draft `adr_0041_a1_draft.md:42-43`. D8 binds the new suite to assert them "after every colour clock of every scenario", so a correct Gate 3 implementation would fail its own binding tests. Gate 3 could not then correct ratified text.

- **Invariant 1** says "`debt + left` is constant between two evaluations". The same sentence says "a payment changes `debt` only". A barrier payment mid-horizon (O4) drops `debt` to 0 and leaves `left`, so the sum falls. In the reproduction: debt 21, left 259 before the payment; debt 0, left 259 after it.
- **Invariant 2** says "while `left != 0` or `debt != 0` ... its exact counter is greater than 1". When `left` reaches 0 with `debt = d > 0`, the next clock is the arc clock and the exact counter is **1**. For example, a counter of 281 after an evaluation gives left 280; after 280 skips, left = 0, debt = 280 and the exact counter is 1. This is the design working correctly, not a defect.

**Required:** restate them as properties the design has. For example:
- (1') between two evaluations, `left` + (calls skipped since the last evaluation) is constant, and a write (O2, O3) sets `left` to 0 after paying;
- (2') while `debt != 0` or `left != 0`, every non-quiet channel is in 010/011 and its exact counter is at least `left + 1`;
- (3) as written.

### B3 - D6 cannot hold the set closed as claimed ("a new reader cannot bypass the payment", `adr_0041_a1_draft.md:92`; R-LA-OBS)

1. **Reader call sites are not pinned.** Clause 4 (`:99`) pins only `aud_dat_write_event`'s caller. `aud_arc` (reads `perfin`, `am_chipset.c:5436`) and `aud_requiet` (`:5697`) are allowed names whose callers are free. A second call site of `aud_arc` outside the evaluated path would read the unpaid stored counter and still pass clauses 1-8. ADR-0041 D2's "`aud_arc` being called from nowhere else" is stated, but no script holds it: no `tests/check_*.sh` names `aud_arc` or `aud_requiet`.
2. **The horizon's premises are not pinned.** Invariant 2 holds only if:
   - the non-quiet set and the channel states change only on evaluated clocks, at O2/O3, or at O6;
   - the writers of `aud_quiet` are exactly `:322`, `:700`, `:1844`, `:2471`, `:5698`, `:5700`;
   - the writers of `aud_state` are exactly reset `:658-661`, `aud_dat_write_event` `:5331` and the arcs.
   
   Clause 3 pins only the two new fields. A new writer of `aud_state` or `aud_quiet` (a second direct-mode entry, a debugger poke) silently breaks the horizon, and T2 catches it only if it happens to drive it.
3. **Whole-representation operations are invisible to a name check.** `memcmp`, `memcpy` or `sizeof` of `am_chipset_t` or `am_machine_t` read the stored counter without naming it. Examples today: `am_chipset_state_equal` (`am_machine.c:1578-1584`) and the suites' direct memcmps (`tests/machine/test_denise_collisions.c:1361`, `test_disk_fifo.c:1722`). D5 says a future savestate "must be a new observation point ... an amendment". The check cannot see one written as `memcpy`, nor a rewind, nor a dump written with `fwrite(&m->chipset, ...)`.

**Required:**
- pin the call count and the calling function of every allowed reader;
- pin the writers of `aud_quiet`, `aud_state` and `aud_percnt_stored`;
- add a counted clause for whole-struct operations on `am_chipset_t`/`am_machine_t` in `src/`, `src/hal` and `tools/`, each listed in D5's table;
- give the check mutants for each new clause;
- retitle D6 and name what it cannot see (aliasing through a pointer taken inside an allowed function).

---

## 7. Non-blocking changes

- **C1 - O4 cannot be implemented as written, and a better form exists.**
  - The problem: D4 (`:67`) makes the payment a `static` function in `am_chipset.c` and the public wrapper non-mutating. But O4 (`am_machine.c`) must pay, and clause 2 counts four `aud_lazy_pay(` call sites in `src/`, one of them in another file. Resolve it.
  - Recommended: make O4 **non-mutating**. `line_barrier` hashes the four exact values through the accessor into a local `uint16_t[4]`. That is the same 8 bytes, so the barrier stream stays byte-identical.
  - What it buys: the barrier stops changing the representation, the H/W board images run exactly the F image's representation, M8 becomes "the stored field hashed directly" (which the coverage check can forbid), and clause 6's cast question disappears.
- **C2 - "the three lazy fields" contradicts the hash rule.** "The three lazy fields" (`:79`, `:100`; findings `:294`) are listed as excluded while `aud_percnt_stored` is said to be hashed. `check_hash_coverage.sh` requires "never both, never neither". Say: `aud_lazy_debt` and `aud_lazy_left` are excluded with a reason; the counters are hashed (directly after the payment, or via the accessor per C1); O5 compares them through the accessor.
- **C3 - field placement.** D2 (`:32`) puts the fields "next to `aud_quiet`". The project's convention for gate flags is to **declare at the struct's end and document beside their engine** (`am_chipset.h:2190-2197`, R0433/R0434), because frozen suites compare the prefix up to `offsetof(am_chipset_t, clxdat)` (`test_timing_master_clock.c:921`). Prototype E already did this (after `den_tick_phase`). Adopt it.
- **C4 - ADR consequences to name.**
  - ADR-0029 D1 ratified `aud_percnt` u16 as the working counter (`0029-audio-dma.md:64`). The rename and its new meaning should be an annotation there, not omitted from "Does not amend" (`:7`).
  - The ADR-0041 sentence this amendment actually changes is D4's "at every instant ... the gated and ungated models hold identical state" (`0041:203`), which becomes "identical exact state". Name it as the amended text; the current Amends bullet points at a sentence that is not in ADR-0041.
- **C5 - no mechanism options left to Gate 3.** D3 (`:58`) leaves "narrowing [the window] ... a Gate 3 option". A ratified mechanism should not have open variants. Remove it, or make it a later amendment.
- **C6 - two gaps in D3.**
  - State `left = 0` when no non-quiet channel remains after the loop (the prototype's `UINT32_MAX` case).
  - Spell the window bound from constants (`AM_CHIPSET_AUD_SLOT0 + 2 x (4 - 1)`), not as a bare `6u` (No Magic).
- **C7 - "at least 124 colour clocks".** A1.1 (`:16`) and findings `:36` are false for the model: AUDxPER below 124 is stored raw and run (`am_chipset.c:1866-1872`), and the harness drives periods 0-5. Say that the horizon is correct for every period and that 124 is node0016's advice.
- **C8 - mutants to add.**
  - M13: the O2 payment after the quiet-bit clear (B1).
  - M14: the accessor ignores the debt, or charges quiet channels.
  - M15: O5 drops the counter comparison, with a positive test (equal exact state, different payment histories: equal) and a negative test (exact counters differ: unequal).
  - M16: the window's upper end narrowed by one (`$13`).
  - Run the titles' mutants on *Spooky Town* too: it is the goal title, with 92 % of colour clocks skipped and 707 writes a field.
  - Raise T2's DMA coverage, as the draft already says (92,224 slot claims in 80 M clocks).
- **C9 - O5 is untested.** Prototype E did not change `am_chipset_state_equal`, and Gate 0 did not run the 22 suites or `verify_repository.sh` on it. Record it in findings §11 as not established.
- **C10 - size pins.** `sizeof(am_machine_t)` is pinned in seven live files, and D8 T6 names two. The seven: root `CMakeLists.txt`, `src/hal/rpi4/main.c:242-245`, `src/hal/rpi4/CMakeLists.txt`, `src/hal/rpi4/mmu.h`, `tests/machine/test_disk_drive.c` (the ON figure), `tools/check_rpi4_boot_image.sh`, `tests/check_cores_default.sh`. Also check the MMU layout's headroom.
- **C11 - wrong cross-reference.** D10 (`:133`) says "domande_ratifica Q3"; the sitting question is **Q2**.
- **C12 - the board estimate's "floor".**
  - IPC 3 (findings `:252-254`) bounds the **issue time of the removed instructions**, not the **saving**. Removed independent instructions can overlap stalls, and the new skip branch has its own cost.
  - R0460 measured a 6.9 % layout effect, larger than the 3.8 % deficit.
  - The board build is `-flto`, which was not measured (findings `:177`, `:306`). The instruction count is from non-LTO `am_chipset.c` alone.
  - Call 6.5 k "at IPC 3", not a floor. Cite the width: Cortex-A72 TRM r0p3, "delivers up to three instructions per cycle" (`releases/R0460_Image_Layout_Policy/docs/sources/a72_trm_r0p3_fetch_unit.txt:10-11`).
  - Otherwise the estimate is honest and clearly labelled.
- **C13 - the questions.**
  - Q1 (b) would contradict the draft's binding D8 T2. Say what it costs: M4 and M10 are caught by nothing else.
  - Q1 (c) is described by its own recommendation as adding nothing. Drop it, or make it a real option.
  - Correct Q1's M3 sentence (B1).
  - Tell Francesco, in Q3's context, that the premise of his "Q2 audio" (R0558: audio -11.2 % against CIA -8.4 %) now reads -8.8 % for the form that would ship, on a `main` the CIA figure was not re-measured on. Audio first is still defensible; the margin that chose it has narrowed.
  - Q2 and Q3 are real decisions.
- **C14 - scope D6 clause 7.** Its "one caller" must be scoped to `src/`: T2 calls `am_chipset_tick` from `tests/`.
- **C15 - the generic discipline.** R-BUS-LAZY's CIA amendment will need the same discipline: a closed observation table, a structural check, the three mandatory proofs, and mutants including the write-then-barrier window. Write D5-D8 so that ADR-0022's amendment can cite it, rather than restating it. An amendment of ADR-0041, not a new ADR, is the right vehicle here, after ADR-0061 A1's precedent.
- **C16 (trivial).** "22 suites" compare through `am_chipset_state_equal`: 22 under `tests/machine` plus R0530's header, so 23 files.
- **C17 - the sitting sheet.** When Gate 4 writes the sitting sheet, lead it with the table of kernel, log name and outcome to verify, as for every sitting.

## 8. ADR determination

An amendment (ADR-0041 A1) is required, and the draft is the right one in substance:
- it changes the meaning of ratified state (ADR-0029 D1, ADR-0041 D4);
- it withdraws R0481's "nothing is deferred" sentence;
- it adds a standing invariant with a structural guard.

It must carry B1-B3 and C1-C6 before ratification.

## 9. Gate 2 verdict (recommendation for Francesco's approval)

**BLOCKED.** To re-attempt, revision 2 must:
- fix B1 (withdraw M3's equivalence; T2 observes after every write; add M13);
- fix B2 (true invariants);
- fix B3 (call-site, premise-writer and whole-struct clauses).

It should also apply the C items, at least C1-C4, C10 and C13, which touch the ratifiable text and his questions. The mechanism (prototype E's debt and horizon counted in calls) is exact as far as this review could trace it, and is a sound design to carry forward.
