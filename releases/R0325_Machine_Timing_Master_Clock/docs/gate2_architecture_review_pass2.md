# R0325 — Gate 2 Architecture Review (parallel pass "A", nine conditions)

Two independent Gate 2 passes were produced on the same artifacts on
2026-08-22, both by the `gate-architecture-review` subagent invoked with
the explicit `model: fable` override, both returning PASS WITH CONDITIONS,
with different condition sets:

- `gate2_architecture_review.md` — pass "B": two conditions (Decisions
  5/6 reworded to "closed at design level, structural confirmation owed";
  ADR-0014 must define the idle/executing clause boundary as machine
  state).
- this file — pass "A": nine REQUIRED items (W1–W5, W8–W10, C7) plus
  recommendations, reproduced verbatim below as received by the
  orchestrating session. Its own pre-report verification note is kept.

Both recommend Gate 3 on Opus via `gate-new-mechanism-implementation`.
A third, independently structured review requested by Francesco is
recorded in `adr0013_independent_review.md`. The reconciliation of all
three is in `MACHINE_TIMING_MILESTONE_STATE.md`, "Active Release".

---

Verification results recorded by the reviewer before the report: the
opcode table has exactly 1,165 rows (matches the design); direct
`am_memory_*` calls on code lines in `am_cpu.c` number 1,273 (read8 269 /
read16 630 / read32 180 / write8 185 / write16 5 / write32 4) against the
design's 1,292 — immaterial to the argument; `am_timing_init` has exactly
one caller (`am_machine_init`); `step_count` is referenced only by
`am_machine.c/.h` and `test_machine_skeleton.c`; `src/machine/` includes
nothing outside `aminds/*` and libc; `am_memory.c` includes no CPU
header; opcode `0x0000` (ORI.B #imm,Dn) is decoded, which matters for one
finding below.

---

# R0325 — Gate 2 Architecture Review

**Release:** R0325_Machine_Timing_Master_Clock (opens the Machine Timing milestone)
**Gate:** 2 — Architecture Review (Manifest Sec 28.5, Sec 31.4)
**Reviewer:** `gate-architecture-review` subagent
**Date:** 2026-08-22
**Verdict (recommendation for Francesco's approval, not a completed gate-pass):** PASS WITH CONDITIONS — see Section 5.

## 0. Model and override statement

This review was invoked with the explicit Agent-tool parameter `model: fable` under the Machine Timing design-phase override (`CLAUDE.md`, "Machine Timing milestone — design-phase model override"; Gate Model Policy rule 14). The harness identifies the running model as **Fable 5, model ID `claude-fable-5`**. No fallback to Opus occurred and none was needed. Disclosed honestly, as the orchestrating session did in `MACHINE_TIMING_MILESTONE_STATE.md`: a subagent cannot introspect its own effort setting; the invocation declared effort Max, and that declaration is the evidence relied on.

Gate 0's escalation finding (genuinely new architecture and new timing state) is taken as given and was not re-litigated.

## 1. What is genuinely new

1. **A machine-level clock and the first timing state.** `am_timing_t` has been `{ int initialized; }` since R0002; after R0325 it owns a monotonic 64-bit CCK counter and derived beam counters, with `am_timing_tick` as the only primitive that advances time. This is the first state element under Manifest Sec 15.5's "timing state" heading and the first time Sec 17.2's master clock exists in code.
2. **A historical meaning for `am_machine_step`** — the obligation ADR-0003 bound to this milestone and ADR-0006 deliberately left for it. R0325 implements the idle clause only (one CCK per step), but ADR-0013 fixes the full definition now.
3. **A milestone-wide execution model** — "CPU-driven, bus-synchronised, lazy chipset catch-up" (ADR-0013 alternative A3; design Sec 4) — that no code in R0325 implements but that shapes R0325's API and that every later Machine Timing Release will build on.

## 2. Findings

### 2.1 The execution model (ADR-0013 alternative A3; design Sec 4)

The claim that A3 yields the same observable CCK timeline as a per-CCK-resumable CPU (A1) "for everything the primary sources define" is sound as a statement about A1's lack of *documented* advantage: the User's Manual's Section 8 gives per-instruction totals `n(r/w)` and states that totals "include instruction fetch" (F-10); it gives no intra-instruction placement. A1 would execute invented micro-schedules — the same H-2 approximation A3 makes — at the cost of rewriting 1,165 validated handlers. Sec 7.3 applied in order: Historical Fidelity — A3 equals A1 for every documented quantity; A2 is worse and correctly rejected. Architectural Correctness — one ordered timeline, every participant sees every CCK (17.5, 16.4). Maintainability — zero handler changes (6.5). Reproducibility — identical. Performance — no per-CCK polling of an idle CPU. Development Convenience — not a factor. The choice stands.

**Three corrections are required for the claim to be true as written:**

(a) *The grant mechanism as described does not deliver A1-equivalence under DMA state changes.* ADR-0013 (A3 text and Decision 3) and design Sec 6 describe the bus path as "obtains a grant CCK from the arbiter, advances the machine clock to it one CCK at a time". Computing the grant first and then catching up is wrong whenever chipset state changes *during* the catch-up (a Copper MOVE enabling bitplane DMA at CCK t, a blitter starting). The fix is wording: the bus advances one CCK at a time and asks the arbiter at each CCK, with the chipset's state as of that CCK, whether the access may complete there. **REQUIRED (W1, W2, W9).**

(b) *"Everything at instruction boundaries is cycle-accurate" overstates what A3 can claim on the Amiga bus.* The AHRM says some instructions "do not match perfectly with the allocation of even cycles and cause cycles to be missed" (F-6). How many phase waits an instruction incurs depends on where its internal clocks fall — exactly what H-2 does not know. The documented zero-wait totals are reproduced exactly; the boundary CCK on a contended-phase bus is *event-accurate*. R0325's own `specs/accuracy_classification.md` is unaffected. **REQUIRED (W2, design Sec 7).**

(c) *The one behaviour A3 cannot reproduce with schedule data alone is prefetch-queue semantics.* The 68000's two-word prefetch is documented to exist (`n` "includes instruction fetch"; Table 8-9's taken `Bcc.B = 10(2/0)`). Its consequences are real: self-modifying code writing the immediately following word is not seen by hardware but is seen by A3; a Group-0 frame's pushed PC and a bus-cycle trace differ. The fix requires prefetch *state* on `am_cpu_t` — a CPU-internal refinement under which every prefetch cycle is still a timed access through the same bus path, so the machine-level contract survives. The ADR must say so, and the Research record must reclassify the prefetch's *existence* as a disclosed simplification (17.6), not a hypothesis (6.4); only *placement* is a genuine H-2. **REQUIRED (W4, W10).**

Nothing else historically important is foreclosed (checked: RESET's chipset pulse, TAS's indivisible cycle, blitter-nasty starvation, interrupt latency, external bus masters).

### 2.2 The definition of `am_machine_step` (Decision 2; design Sec 5)

Satisfies ADR-0003's mandate and ADR-0006's (a)/(b) framing as a two-phase answer. No conflict with Sec 17.3: time advances only through one-CCK ticks; the step is an observation granularity, not a unit of time.

**One defect.** Decision 2 defines the step as "the smallest amount of machine time after which the whole machine is in a consistent, observable state" and then includes "any interrupt taken at its boundary" in an instruction's step. These conflict: after an instruction's own time is charged the machine *is* consistent; the exception-processing sequence (44 clocks, Table 8-14) is a further, separately documented sequence. Bundling makes the step "one instruction plus possibly one exception entry" — not the smallest advance — and will grow again when Trace and exception-priority arbitration arrive. The clean definition samples pending interrupts at the *start* of a step (6.3.2, "between instruction executions") and makes an exception-processing sequence its own step; the STOP clause then falls out naturally. **REQUIRED (W3)**, with the alternative of keeping the bundled form and deleting "smallest" — the text cannot keep both.

Design Sec 5's "simply between two instructions with nothing to do" has no hardware referent and should go (**RECOMMENDED, W7**).

Retiring `step_count` is correct (Sec 24.2; R0002's own documentation; referenced only in `am_machine.c/.h` and `test_machine_skeleton.c`).

**Test fragility to pre-declare.** The validation strategy's exact composed-machine CCK assertions (`cck == 1000` after 1,000 steps; the skeleton's `0 → 1 → 3`) encode the idle clause and will be false by design once R0327 wires the CPU (after reset on the all-zero interim memory, `pc` is 0 and opcode `0x0000` is a decoded `ORI.B #imm,Dn`, so every step executes an instruction). **REQUIRED (C7):** declare this in the validation strategy and the new test file's header. **RECOMMENDED:** make the skeleton's step assertion monotonic so R0002's lifecycle test survives the milestone.

### 2.3 The timed bus path (C3; design Sec 6) — reviewed in principle

Boundaries: 15.6 clean (one item for ADR-0014: who owns the per-instruction count of bus cycles made); 16.3 — a Memory read that advances the clock is a side effect of the defining kind, acceptable because explicit and attached visibly at `am_machine_init`; 14.2 nothing bypassed; ADR-0005 preserved, and Memory→Bus→Timing/Chipset is exactly the new pair ADR-0005 said needs its own ADR (ADR-0014). ADR-0004's Machine Bus arrives early because the first contended resource is time.

C3 over C1/C2 verified: 1,273 direct `am_memory_*` calls besides 901 `data_*` wrapper calls; hooking only the wrappers would leave most bus cycles untimed.

Bench posture vs 15.7: legitimate (ADR-0006 precedent; 16.2) provided ADR-0014 makes a composed machine always-attached (asserted by a test) and keeps observers untimed — only a bus master's accesses are timed; harness seeding and any observation/loader path never advance machine time; DMA participants' accesses are timed by their own slots. "Consulted by every `am_memory_read*`/`write*`" is over-broad on this point.

Further ADR-0014 obligations: the meaning of `const am_memory_t *` once a read can advance the machine; sub-CCK ordering between participants' tick and the CPU's access at the grant CCK (17.5); **a 32-bit access is two word bus cycles, each separately granted** — design Sec 7's `n − 4·(accesses actually made)` treats a `read32` as one cycle, which would mis-time every long access and mis-specify R0326's check, since Section 8 counts word cycles; the step's contract when a handler fails mid-instruction.

Deciding C3 now vs R0327: review the *direction* now; leave the *decision* to ADR-0014. ADR-0013's "Chosen for R0327" makes it the deciding record. **REQUIRED (W5):** reword C as direction recorded here, decided by ADR-0014, with the obligations listed.

### 2.4 Hypotheses H-1 … H-5

All genuinely open on the sources consulted; conventions right; none filled from recollection. H-1: load-bearing in exactly one assertion which names it — acceptable; verification pointer (stated as a pointer, not a fact): AHRM 3rd ed. Appendix A, VPOSR entry, may carry a "LOL" bit — confirms at most that line type is Agnus-visible on ECS, not the phase; check the text first. H-2: split per 2.1(c) (**W10**); its accuracy consequence is escalated to Francesco by construction through Decision 3. H-3: convention, R0327's. H-4/H-5: correctly no convention yet.

### 2.5 Decision 5 (transient PC) and Decision 6 (ADR-0012 trigger)

Decision 5 valid under A3 (no participant runs between two accesses except through the bus, which exposes bus cycles, never registers; commit-only-on-success keeps `pc` architectural at every boundary; correctly conditional on a prefetch queue). Decision 6 holds, verified against the code: in `am_cpu_raise_exception` the vector read (line 92) precedes `old_sr` capture (97); the pushed value is the captured one (106); `cpu->sr` is modified only at 113; between `am_cpu_raise_exception`'s return and the mask update (215–227) there is no call of any kind — the invariant comment at 220–225 must survive R0327 untouched. **RECOMMENDED (W6):** say "carries no CPU state" rather than enumerating a payload a later trace hook would falsify.

### 2.6 Video standard (Decision 4)

Acceptable. Francesco confirms or overturns PAL with this Gate's approval. **RECOMMENDED (R1):** add a Machine Configuration Baseline line to the Release Document (Sec 10.2/30.3) — the first Release where a baseline parameter is load-bearing for validation; no Release Document carries one today.

### 2.7 Scope of R0325

The right first slice; one concept (the clock and its machine-level face, bound by ADR-0003). ADR-0013 is correctly one record once C is demoted to direction (W5). Nothing goes back to Gate 0 or Gate 1. Housekeeping: the design-phase artifacts are untracked and must be committed with the Release; state the suite-count convention once at Gate 4 (**R7**).

### 2.8 Specification quality

Arithmetic re-derived independently and correct throughout, including NTSC tick 59,604 → `vpos 261, hpos 227` (H-1 load-bearing, correctly flagged) and the 150,000-tick residuals. API: `am_timing_init`'s signature change has exactly one caller; `uint64_t cck` right; query functions correct; tick order right. **R8:** state that the standard-range check precedes the `memset`. The design's "1,292 direct calls" could not be reproduced (1,273 on code lines); carry the figure with its method (**R10**).

### 2.9 HAL boundary

Confirmed by reading: `src/machine/*` includes only `aminds/*` and libc headers; no HAL, no `<time.h>`. Hz values are machine knowledge, not leakage; a grep-level Gate 4 check would make "never in machine arithmetic" enforceable (**RECOMMENDED**). Pacing correctly in the platform layer. ADR-0008's revisit trigger is *not* reached by Machine Timing as designed.

### 2.10 / 2.11

Gate 3 model: Section 4. ADR text changes: Section 3. No separate ADR needed now.

## 3. Required and recommended changes

**W1 — REQUIRED — ADR-0013, Alternatives A3.** Replace "every Memory access is a timed bus cycle that obtains a grant CCK from the arbiter, advances the machine clock to it one CCK at a time (every clocked participant seeing every CCK in order), then performs the access;" with "every Memory access is a timed bus cycle: the machine advances one CCK at a time — every clocked participant seeing every CCK in order — and at each CCK asks the arbiter, with the chipset's state as of that CCK, whether the access may complete there; the first such CCK is the grant, and the access is performed at it;".

**W2 — REQUIRED — ADR-0013, Decision 3.** After "chipset caught up lazily at each bus cycle and each instruction boundary" add "(the grant CCK is found by advancing and re-asking at each CCK, never computed ahead from stale chipset state)". Replace the accuracy sentence with: "the documented per-instruction totals `n(r/w)` — the zero-wait, 4-clock-bus-cycle figures of the User's Manual's Section 8 — are reproduced *cycle-accurately*; the placement of bus cycles and idle clocks inside an instruction, and therefore the number of Agnus-phase waits an instruction incurs on the Amiga bus and the exact CCK at which its boundary falls, is *event-accurate* (order preserved, exact CCK approximate) pending bus-trace evidence (H-2, H-3)." Same correction in design Sec 7.

**W3 — REQUIRED — ADR-0013, Decision 2 (and design Sec 5, Sec 8 item 3).** Replace the bold definition with: "**`am_machine_step` advances the machine by the smallest amount of machine time after which the whole machine is again in a consistent, observable state. A step begins at an instruction boundary, or with no CPU executing, and is exactly one of: (i) one CCK, when the CPU is not executing — not wired, stopped by STOP, or halted; (ii) the CCK-exact duration of one exception-processing sequence (User's Manual Table 8-14), when an exception is recognised at the boundary at which the step begins — pending interrupts are sampled at the start of a step (Section 6.3.2), never left recognised-but-unprocessed between steps; (iii) otherwise, the CCK-exact duration of one instruction, bus waits included. In every case time advances only through one-CCK ticks.**" If Francesco prefers the bundled form, "smallest" must be removed instead.

**W4 — REQUIRED — ADR-0013, Consequences.** Replace "the remedy is per-instruction schedule data inside the CPU — not a change to this ADR's machine-level contract." with "the remedy is CPU-internal — per-instruction schedule data and, if the evidence demands it, a modelled two-word prefetch queue as CPU execution state (the reopen trigger Decision 5 already names) — not a change to this ADR's machine-level contract: every CPU bus cycle, prefetch included, would still be a timed access through the same path."

**W5 — REQUIRED — ADR-0013, Alternatives C.** Heading → "(direction recorded here; decided by ADR-0014 at R0327, which may refine it without superseding this ADR)". C3's "Chosen for R0327." → "Adopted as the design direction; ADR-0014 decides, and must in particular settle: (a) that only a bus master's accesses are timed — the harness's seeding and any observation or loader path never advance machine time (Sec 15.7), and DMA participants' accesses are timed by their own slots, not by the CPU rule; (b) the meaning of `const am_memory_t *` once a read can advance the machine; (c) the sub-CCK ordering between participants' tick and the CPU's access at the grant CCK (Sec 17.5); (d) that a 32-bit access is two word bus cycles, each separately granted, with `r`/`w` counted in word cycles; (e) the step's contract when a handler fails mid-instruction; (f) that a composed machine has its bus attached from `am_machine_init` onward, asserted by a test, so the no-bus posture exists only on the bench; (g) which component owns the per-instruction count of bus cycles made." Mirror (a)–(g) in design Sec 6.

**W6 — RECOMMENDED — ADR-0013, Decision 6.** "The bus path carries no CPU state — participants see bus cycles (time, address, direction, size and, if a trace hook is later attached, data), never registers".

**W7 — RECOMMENDED — design Sec 5.** Delete "or simply between two instructions with nothing to do".

**W8 — REQUIRED — design Sec 7.** "each *word* bus cycle the handler actually makes (a 32-bit access is two) has already advanced the clock by 2 CCK + waits when it happened. At instruction end the machine charges the documented remainder, `n − 4·(word bus cycles actually made)`, as bus-idle CCK." and "the word bus cycles actually made equal the documented `r + w`". Before R0326's Gate 1.

**W9 — REQUIRED — design Sec 4 (Model C) and Sec 6 items (1)–(3).** Apply W1's advance-and-ask wording.

**W10 — REQUIRED — Research record Sec 3 and the state file's hypotheses register.** Split H-2 into H-2 (placement — hypothesis; bus-trace trigger) and a separate "disclosed simplification": the 68000's two-word prefetch is documented to exist but is deliberately not modelled — an accuracy gap under Sec 17.6, not a hypothesis under Sec 6.4.

**C7 — REQUIRED — `specs/validation_strategy.md`, `tests/README.md`, the new test file's header.** State that the machine-level exact-CCK assertions encode ADR-0013's idle clause and are expected to be revised by the Release that implements the executing clause (R0327). RECOMMENDED: make the skeleton's step check monotonic.

**R1** Machine Configuration Baseline line in the Release Document. **R4** name the single one-CCK advance point (timing tick, then every participant in a fixed documented order) as the Sec 17.5 mechanism. **R5** rule 13's heading says "across Gates 2–4" while its bullets assign Gates 2–3; R0324 ran Gate 4 on Sonnet — follow that; Francesco may clarify the rule. **R6** keep the milestone documents in R0325's `docs/`. **R7** suite-count convention at Gate 4. **R8** standard-range check precedes `memset`. **R9** H-1 verification pointer (AHRM App. A, VPOSR "LOL" — to be checked). **R10** carry the direct-call count with its method.

## 4. Gate 3 model decision for R0325

**Opus, via `gate-new-mechanism-implementation`** — ordinary rule-13 shape. Fable rejected (override excludes Gate 3; nothing meets its bar). Sonnet rejected (rule 13's escalation holds across Gates 2–3; first implementation of the milestone sets the pattern). Conditions for Gate 3: acceptance tests first with the C7 declaration; implementation must not exceed the specification (no wrap handling, no extra queries, no derivation of `hpos`/`vpos` from `cck`); H-1 isolated and named; `am_machine_step`'s doc comment carries the W3 definition verbatim; zero-diff list verified. Gates 4–5: Sonnet.

## 5. Gate 2 verdict

**PASS WITH CONDITIONS** — recommended to Francesco for approval. Conditions before ADR-0013 is Accepted and Gate 3 begins: W1, W2, W3, W4, W5, W8, W9, W10, C7. RECOMMENDED items at Francesco's discretion. Open decisions answered as recommendations: confirm PAL (R1); keep documents in R0325's `docs/` (R6); Gate 3 on Opus.
