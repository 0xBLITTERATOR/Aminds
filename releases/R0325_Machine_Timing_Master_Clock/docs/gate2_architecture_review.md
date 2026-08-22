# R0325 — Gate 2 Architecture Review

**Release:** R0325_Machine_Timing_Master_Clock (opens the Machine Timing milestone)
**Gate:** 2 — Architecture Review (Manifest §28.5; Part V Engineering Gates)
**Reviewer model:** **Fable 5 (`claude-fable-5`), effort Max, per the design-phase model override** (`CLAUDE.md`, "Machine Timing milestone — design-phase model override"; `MACHINE_TIMING_MILESTONE_STATE.md`). Confirmed running as Fable — **no fallback substitution occurred**, so no substitution record is required (Gate Model Policy rule 14).
**Date:** 2026-08-22
**Authority note:** this review is a recommendation. Final approval rests with Francesco (Manifest, *Human and AI Collaboration*; Roadmap §3). Nothing here passes the Gate on its own.

Documents reviewed, in the order the Gate 0 instruction required: Manifest v1.3 Parts II–IV (§4.1, §6.3–6.5, §7.2–7.5, §14.2–14.4, §15.2/15.3/15.6/15.7, §16.2–16.4, §17.1–17.7, §18.1–18.3, §19, §20.3/20.4, §28.4–28.6, and the §1.7 Timing Fidelity Doctrine); Roadmap v1.3 §9/§10/§12; ADRs 0001–0013 in full (0003, 0004, 0005, 0006, 0012 read closely); `CPU_MILESTONE_STATE.md` closing state (R0324 freeze entry and final registry); `MACHINE_TIMING_MILESTONE_STATE.md` in full; the entire R0325 folder (Release Document, Research record, milestone architecture design, three specs); `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` Gate Model Policy (rules 10–15). Codebase state was verified by direct inspection, not taken from the documents' own claims.

---

## 1. What is genuinely new

Per rule 13, Gate 0's escalation finding is taken as given; this section states precisely *what* the new surface is.

1. **The machine's first time state, with a new owner.** `am_timing_t` goes from `{ int initialized; }` to owning `cck`/`hpos`/`vpos`/`frame` plus the standard — the first machine state outside the CPU and the interim Memory store, and the first "timing state" element the Manifest's §15.5 list has ever had an implementation for.
2. **The first historical meaning of `am_machine_step`**, discharging an ADR-bound obligation open since R0002 (ADR-0003: "The Machine Timing milestone must produce a new ADR redefining what `am_machine_step` means"), and resolving the (a)/(b) choice ADR-0006 explicitly reserved for this milestone. `step_count` — deliberately ahistorical state — is retired.
3. **The first Manifest §15.2 machine-profile surface** (`AM_MACHINE_VIDEO_STANDARD`), provisional, ahead of the profile mechanism itself.
4. **A milestone-wide execution model decided normatively before implementation** (ADR-0013's Model A3/C: CPU-driven, bus-synchronised, lazy chipset catch-up) — a new component-relationship blueprint of which R0325 implements only the degenerate slice (the clock alone, no participants).

Item 4 is the review's centre of gravity: R0325's *code* is small, but its ADR fixes the direction of R0326–R0328+ and the shape ADR-0014 must formalise. That front-loading is correct under Architecture Before Implementation (§4.1, §12.4) — the clock API must be shaped for what will hang on it, and reviewing the direction once is exactly what this Gate escalation exists for — but it creates two forward-binding obligations that must not be lost (Section 5, conditions).

## 2. Evaluation against the Priority Order (§7.3)

1. **Historical Fidelity.** The constants are verbatim AHRM transcription (F-1/F-2/F-3), and independently re-derived: 312 × 227 = 70,824; 131 × 227 + 131 × 228 = 59,605; 2 × 3,546,895 = 7,093,790 Hz and 2 × 3,579,545 = 7,159,090 Hz, matching both quoted CPU frequencies exactly. As an additional cross-check the record itself does not state: 3,546,895 / 227 = 15,625.1 Hz and 3,579,545 / 227.5 = 15,734.3 Hz — the broadcast PAL/NTSC horizontal rates, independently confirming line length and clock are mutually consistent. The one source gap (H-1, NTSC long-line phase) is carried as a disclosed hypothesis, not silently filled — model No Fabricated Knowledge (§6.4) practice. The Model C decision explicitly *rejects* a fidelity loss (Model B's mis-timed chipset accesses) and refuses to fabricate precision the sources lack (Model A's invented micro-schedules) — the correct application of §4.2 + §6.4 together.
2. **Architectural Correctness.** One clock, one owner, one unit; time advances only through `am_timing_tick`; no frequency inside the machine (§17.2 holds *by construction* — there is no code path for host time). The step-as-quiescence-boundary definition is the only survivor of ADR-0013's B-alternatives: B1 is impossible without Model A's cost, B2 would make the instruction the machine's unit against §17.3, B3 is prohibited by ADR-0003 itself.
3. **Maintainability.** Zero handler changes now or later (Model C's defining property); two constant tables; the two query functions prevent future participants re-deriving the line-length rule.
4. **Reproducibility.** Pure-integer state, `memcmp`-testable, behaviour a pure function of tick count; the validation strategy's boundary assertions are arithmetically correct (verified: PAL tick 70,823 → `vpos` 311, `hpos` 226; NTSC tick 59,604 → `vpos` 261, `hpos` 227, which is load-bearing on H-1 exactly as the spec discloses).
5. **Performance.** Considered and correctly deferred (§11 of the architecture design); Model C avoids per-CCK polling of an idle CPU without changing observable behaviour.
6. **Development Convenience** decided nothing here; where it aligned with the choice (zero handler rewrites), fidelity and correctness were established as sufficient grounds first.

## 3. Boundary checks — each boundary in force, touched or not, and how

| Boundary | Touched? | Finding |
|---|---|---|
| **§14.2 Layer Responsibility** | Minimally | Timing lives in the Virtual Machine Model layer; no layer is bypassed. The step's doc comment carrying the full ADR-0013 definition keeps the interface self-describing. **Pass.** |
| **§14.3 No Leakage** | Yes — the risk surface is the Hz values | Handled correctly: documentation constants only, never in machine arithmetic, test-guarded against drift (§7.2). No host clock, no HAL include, no wall-time relationship anywhere in `src/machine/`. **Pass.** |
| **§14.4 HAL Boundaries** | No (`src/hal/**` zero-diff) | Real-time pacing is explicitly assigned to a future platform-layer Release consuming "hardware tick retrieval" — the correct side of the boundary, decided now so no one decides it wrongly later. **Pass.** |
| **§15.6 State Ownership** | Yes | `cck`/`hpos`/`vpos`/`frame`/`standard` all owned by `am_timing_t`; the machine selects the standard but does not own timing state. Removing `step_count` removes the codebase's one piece of ownerless pseudo-state. The future allocation (Bus owns arbitration and time-debt; Chipset owns DMA state) is declared but not yet built — verified at R0327, not here. **Pass.** |
| **§15.7 State Visibility** | Yes | Query functions plus plain-integer fields; the two bench-test postures (no bus attached vs composed machine) are explicitly kept outside the machine model. **Pass.** |
| **§16.2 Component Isolation** | Yes | `am_timing_t` is independently testable (the new suite drives it directly), observable, and replaceable. **Pass.** |
| **§16.3 No Hidden Coupling** | Yes | Machine→timing is one explicit call; `AM_MACHINE_VIDEO_STANDARD` is a single named, documented constant, not magic; the future bus *attachment* (C3) is designed to be an explicit, documented relationship precisely to satisfy this section — but it is R0327's to build and re-verify. **Pass for R0325.** |
| **§17.2/17.3 CCK Master Clock** | Directly implemented | This Release *is* these sections. **Pass.** |
| **§15.2/15.3 Machine Profiles** | Yes, provisionally | A single named constant standing in for a profile field, disclosed as provisional, with ADR-0013 committing profiles to absorb it. An acceptable stopgap; see Section 6.1. **Pass with the open decision noted.** |
| **§18.1–18.3, §20.3/20.4** | Not by R0325's code | Touched only by ADR-0013's forward decisions (C3, the arbiter, `n(r/w)` exposure). The reasoning that timing/contention belong to memory behaviour quotes §18.1 accurately and matches F-8 (stall is a property of the region). Verified at R0326/R0327. |
| **§11.2 Authority After Freeze** | Yes, twice | `am_timing_init`'s signature changes (frozen R0002 interface) and `test_machine_skeleton.c`'s step test changes (frozen test). Both are the *planned* evolution ADR-0003 explicitly reserved — the same §24.2 posture ADR-0005 used for `am_cpu_reset` — and the skeleton edit is confined to the three `step_count` assertions, every other frozen check untouched. Verified the spec's "R0002 posture, unchanged" claim about `am_timing_init`'s lack of double-init detection against the actual placeholder source. **Pass.** |

Working-tree verification: the tree contains only design-phase artifacts (`CLAUDE.md`, `MACHINE_TIMING_MILESTONE_STATE.md`, ADR-0013, the R0325 folder, and the two subagent-definition updates) — no implementation exists, consistent with the milestone state file's "Nothing has been implemented" and the opening instruction's stop condition.

## 4. ADR-0013 — quality and completeness assessment

An ADR is required here beyond any doubt — ADR-0003 *mandated* it by name. The question is whether ADR-0013 is the correct and complete discharge. Against §7.5's five required elements:

- **Problem** — complete, and unusually well-anchored: three named deferred obligations (ADR-0003's step, the transient-PC registry item, ADR-0012's trigger) plus the Manifest constraint set.
- **Alternatives actually considered** — genuine, not straw men. A1/A2's rejections carry real reasons (rewrite cost *and* invented precision; fidelity defect for convenience); B1–B3 exhaust the step-meaning space; C1–C3 and D1–D2 and E1–E2 are each argued from named Manifest sections. This is the strongest alternatives section in the ADR series to date.
- **Chosen solution** — six numbered decisions, each traceable.
- **Consequences** — includes the zero-diff list, the two bench-test postures, and — commendably — an explicit statement of what is *foreclosed* (a per-CCK-resumable core) and the named remedy if H-2 ever proves insufficient.
- **Future implications** — schedules ADR-0014, R0326's own Gate 0 ADR decision, the interlace/profile/pacing/tracing hand-offs, and a clean supersession note for ADR-0003/ADR-0006.

Two weaknesses, both fixable by wording and both raised as conditions:

**W1 — Decisions 5 and 6 close registry items on the strength of a bus path that does not exist yet.** The transient-PC closure and ADR-0012's discharge both rest on structural properties of Model C ("the bus carries `(cck, address, direction, size)` only; no participant receives CPU state") that only R0327 will actually build. ADR-0012's own revisit trigger — written after a *two-pass, structurally verified* review — requires the composition to be "re-examined before it ships" when "a per-access cycle or bus-cycle accounting model" is introduced. A design-level examination now is legitimate and valuable, but recording these items as flatly "CLOSED"/"discharged" (as both ADR-0013 and the milestone state file's registry currently do) risks R0327 treating the verification as already done. The moment R0327 adds an attachment point to `am_memory_t`, the specific structural facts R0324's second review verified ("`am_memory_t` holds neither a CPU pointer nor any function pointer") stop being true, and the argument must be re-established against the *actual* code, R0324-style.

**W2 — the executing/idle clause boundary is not yet a deterministic rule.** The architecture design's Section 5 lists, among the CPU-idle cases, "simply between two instructions with nothing to do." A free-running MC68000 has no such state — it always proceeds to the next fetch. Once R0327 wires the CPU, "which clause does this step take?" must be decided by machine state (not wired / stopped by STOP / halted), never by the caller, or `am_machine_step` becomes non-deterministic in meaning (§16.4, §17.5). ADR-0013 itself avoids the phrase, but ADR-0014 must pin the rule down explicitly.

Neither weakness invalidates any of the six decisions. Decision 4 (video standard) and Decision 1 (representation) are clean; Decision 3's accuracy split (totals cycle-accurate, placement event-accurate) is exactly the line the sources support and is honestly classified per §17.6.

## 5. Hypotheses dependency finding

**R0325 depends on none of H-1…H-5 being resolved first.** Specifically:

- **H-1** is *embodied*, not resolved: the odd-`vpos`-long convention is deterministic, isolated in the single `L(vpos)` function, disclosed in the accuracy classification, and load-bearing in exactly one test assertion (NTSC tick 59,604 → `hpos == 227`), which the validation strategy already requires to name H-1 in its message. If H-1 is later falsified, the change is one function and one test line, with the frozen-test edit justified by the hypothesis register itself. This is the correct §6.4 shape: a recorded convention with a named verification trigger, never a silent fact.
- **H-2, H-3** first matter at R0326/R0327 (placement, slot phase). **H-4** at Memory System. **H-5** at Custom Chipset refresh. R0325's clock arithmetic touches none of them.

The scoping is correct: the Release consumes only F-1/F-2/F-3 plus H-1's convention, exactly what its spec's Section 2 transcribes.

## 6. The three open decisions — recommendations for Francesco

**6.1 `AM_MACHINE_VIDEO_STANDARD = PAL` (provisional).** **Sound to carry forward provisionally; does not need resolution before Gate 2 passes.** The Manifest names neither standard; the Roadmap's reference machine (Amiga 500 OCS) shipped in both; both constant sets are implemented and tested regardless of the default, so the choice affects only which standard the *composed* machine runs until profiles (§15.2) exist; it is one visible, named, comment-documented line, which is the opposite of Hidden Compatibility Logic (§2.6). Recommendation: **confirm PAL** as the provisional reference — it is the majority historical configuration of the A500 and yields the 50 Hz/312-line frame the project's own §17.7 language leads with — but rejecting it costs one line, and the profile mechanism absorbs the constant either way. What should be avoided is leaving it undecided across many Releases: the acceptance tests assert the constant's value, so Francesco's confirmation should come with (or before) R0325's freeze.

**6.2 Placement of milestone-wide documents.** **Recommend keeping them in R0325's `docs/` — no repository-structure change.** Reasons: (a) it is the project's existing convention (`am_memory.h` citing R0003's `interim_memory_model.md`), and consistency of citation paths is itself a preservation property (§8.2); (b) the *normative* content already lives at top level in `docs/adr/0013…`, so nothing binding is buried in a release folder; (c) `MACHINE_TIMING_MILESTONE_STATE.md` at the root already indexes both documents, solving discoverability; (d) freezing the design snapshot with its originating Release is correct — later amendments belong in ADRs, which the design document itself states; (e) creating `docs/architecture/` is a §6.3 structure change requiring Francesco's approval for a need that does not yet exist. Revisit only if a second milestone produces a comparable milestone-wide design and a common home becomes genuinely useful.

**6.3 Gate 3 model for R0325.** **Confirm the submitted recommendation: Opus via `gate-new-mechanism-implementation`.** The design-phase override's own scope boundary excludes Gate 3, so the ordinary Gate Model Policy governs, and rule 13 is unambiguous: the Gate 0 escalation finding, made once, applies to Gates 2–4 — Gate 3 runs on Opus. Rule 10 exists precisely to prevent re-deciding per Gate; the observation that R0325's implementation is a fully specified counter with two constant tables is true but is an argument for expecting Gate 3 to be quick on Opus, not a policy basis for de-escalating to Sonnet (no such path exists in the policy) nor for escalating to Fable (no rule-13-second-bullet finding exists, and pre-emptive escalation is exactly what rule 14 forbids). Gate 4 on Sonnet, with rule 13's finding-level Fable escalation available if — improbably here — a genuinely subtle machine-behaviour question surfaces. Gate 5 on Sonnet.

## 7. Should anything go backward to Gate 0/1?

No reason found to send this Release backward:

- **Scope (Gate 0):** the smallest slice that discharges ADR-0003's obligation; one architectural concept (Roadmap §10) — the clock and the step's meaning are one concept, bound together by ADR-0003 itself. It does not reach into Memory System territory (no regions, F-8 correctly deferred, H-4 explicitly moot) or Custom Chipset territory (no interlace, no VHPOSR, no slot table — all named exclusions). The milestone boundary in Roadmap §9 ("deterministic execution based on historical timing rather than processor frequency") is precisely what R0325 begins.
- **Specification (Gate 1):** internally consistent and arithmetically correct throughout (Section 2 above); interface, behaviour, error contract, zero-diff list, and validation requirements all present per §28.4. Two trivial nits, neither Gate-worthy: `frame` as `uint32_t` has an unspecified wrap (~2.7 years of machine time — the spec's non-wrap note covers only `cck`; a one-line doc comment at Gate 3 suffices), and the stale "Roadmap Sec 8" reference in the old placeholder header comment should not survive into the new `am_timing.h`.
- The Research record's two flagged transcription oddities (Table 8-3 and 8-10 cells) are correctly quarantined with named re-check triggers at the Releases that consume them; nothing in R0325 touches them.

## 8. Verdict

**PASS WITH CONDITIONS** — recommended to Francesco for approval; this review does not itself pass the Gate.

**Condition 1 (wording, before ADR-0013 moves to Accepted).** Reword ADR-0013 Decision 5, Decision 6, and the corresponding `MACHINE_TIMING_MILESTONE_STATE.md` registry entries from "closed"/"discharged" to *closed at design level, structural confirmation owed*: ADR-0014/R0327's own Gates must re-verify, against the implemented bus path and R0324-style (traced against actual code, not argued), that (a) no participant reachable from the catch-up loop has any path to CPU state, (b) the bus path carries only `(cck, address, direction, size)`, and (c) ADR-0012's mask-update-immediately-follows invariant still holds with the attachment present on `am_memory_t`. This is ADR-0012's own revisit trigger honoured to the letter rather than pre-emptively retired.

**Condition 2 (binding ADR-0014's scope).** ADR-0014 must define, as machine state and not caller choice, exactly when a wired `am_machine_step` takes the idle clause versus the executing clause (not-wired / STOP / halted enumerated; the historically dubious "between two instructions with nothing to do" case either eliminated or justified from the primary sources). Record this obligation now — in ADR-0013's Future Implications or in this Gate 2 record — so R0327 inherits it explicitly.

Both conditions are documentation-level and can be discharged before or alongside Francesco's approval; neither requires re-running Gate 0 or Gate 1. With Francesco's approval and the two conditions applied, ADR-0013 should move to Accepted and R0325 proceed to Gate 3 on Opus via `gate-new-mechanism-implementation`, per Section 6.3.

---

Key file paths for the record:

- `releases/R0325_Machine_Timing_Master_Clock/R0325_Machine_Timing_Master_Clock.md`
- `docs/adr/0013-cck-master-clock-and-machine-step.md` (Proposed; Conditions 1–2 apply here)
- `releases/R0325_Machine_Timing_Master_Clock/docs/machine_timing_architecture.md`
- `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`
- `releases/R0325_Machine_Timing_Master_Clock/specs/master_clock_semantics.md`
- `MACHINE_TIMING_MILESTONE_STATE.md` (registry rewording per Condition 1)
