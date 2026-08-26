# Aminds_Bare-Metal_Multi-Core_Exec_v1.3 — Blind Independent Review

*Saved verbatim by the orchestrating session; nothing below was edited.
The reviewer ran in a fresh context with no access to the drafting
conversation, this campaign session, or the withheld defect list.*

## Preamble — independence declarations

**Contamination status: none.** I have no access to the conversation in which this document was drafted or revised. I was not shown the withheld defect list, and I did not go looking for discussion of this document's content. I read `PROMPT_CAMPAIGN_LEDGER.md` for repository state only (release identifiers, what prompts 01–05 delivered, the P1-a/P1-d work-item entries the artifact cites) and found no discussion of the artifact's substance there.

**The structural limit I cannot remove.** I am Opus 5 — the same model family as the author of revisions v1.1–v1.3. Blind is not alien. Where the drafting sessions and I share a prior, this pass will agree with them for reasons that have nothing to do with the text being right. My findings are therefore strongest where they rest on something executed (`verify`, the trace probe, `grep` over frozen artifacts) and weakest where they rest on judgement about what an architecture ought to contain. I have flagged which is which throughout by grounding every CONDITION in a command, a file line, or a quoted sentence.

**Model and effort, stated rather than assumed** (No Magic, Manifest §7.2): `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin** — verified. The Machine Timing design-phase Fable pin is closed (`CLAUDE.md`, section marked CLOSED 2026-08-24), so this Gate ran on its ordinary default. No fallback was observed and none was substituted.

**Read in full:** the artifact (twice — first structural, second hostile); `CLAUDE.md`; `CORRECTNESS_CAMPAIGN_STATE.md`; `Aminds_Development_Manifest_v1.3.md` Parts I, II, IV in full and Parts III/V by section; ADR-0004, ADR-0005, ADR-0008 in full; ADR-0013/0014/0015/0018/0020 Status + Decision + the amendment notes; `Aminds_Strategic_Roadmap_v1.4.md` §§ on Custom Chipset and Platform Output; `releases/R0398_ADR0020_Review_Conditions/docs/adr0020_independent_review.md`; `src/hal/rpi4/boot.S`, `link.ld`, `config.txt`, `mmu.c`; `include/aminds/am_bus.h` trace section; `src/machine/am_bus.c` trace paths.

**Consulted:** Roadmap v1.3; ADR-0016 address map table; `docs/roadmap_v1_4_covering_note.md`; `PROMPT_CAMPAIGN_LEDGER.md`; R0362, R0374, R0375, R0377, R0396, R0397, R0398, R0123 release documents and validation reports; `tests/execution/am68k_timed_check.c`; `tests/check_no_dynamic_allocation.sh`.

**Artifact hashes.**

| | |
|---|---|
| as it stands in the repository | `943317191fad2142525a63cd9427a1335605b1e2c1632b983f68a7c6e1a9acc3` |
| stated original, per commit `c38380b` | `fb727c7d…` |
| size / lines | 46,371 bytes, 1,455 lines |

They differ for the reason commit `c38380b` discloses in its own message: the copy delivered alongside prompt 06 reached the session through a channel that corrupted the box-drawing characters in the ASCII diagrams, and they were written out as plain ASCII arrows. I hashed what I found, per the prompt's procedure. I inspected the diagram regions for transmission damage: **no mojibake survives** — every diagram is clean 7-bit ASCII. But see **F30**: the diagrams have a rendering defect that I cannot attribute to transmission or to the original, and report as it stands.

**Verification note on the commissioning prompt.** It cites `R0396_Bus_Trace_Hook`. The actual directory is `releases/R0396_Bus_Trace_Instrument` — verified; there is no `R0396_Bus_Trace_Hook`. The artifact under review does not repeat the error; it says "the bus trace instrument (R0396)".

---

## Verdict

**PASS WITH CONDITIONS** — presented as a recommendation for Francesco's approval, not as a completed gate-pass. Final authority is his (Manifest §6.3, Preface).

I record explicitly that I found **zero BLOCKING findings**, and the test I applied: a finding is BLOCKING if resolving it requires the *architecture* to change. None does. The central decision at Sec. 25 — one authoritative deterministic machine domain, derived work parallelised, no secondary authority — is sound, is the correct reading of Manifest §13.5 and §17.2, and survives every attack I made on it. Everything below is a repair to text, a missing owner, a wrong number, or a claim that outruns its evidence.

## Summary

The architectural decision is right and the document is not yet the document that should carry it. Six figures are load-bearing and all six check out against frozen artifacts — 547 bytes, `b9137c74…`, 26,916,013 instructions, 134,782,605 CCK, 5.095 s, 7.45× — and every one of the eighteen `RXXXX` citations resolves to a real release. Against that: the document's one actionable recommendation, when to open Stage 5, rests on a misreading of Roadmap v1.4, which places Platform Output *after* Custom Chipset and records the before-Denise alternative as explicitly Francesco's call and not chosen. Two v1.2/v1.3 additions contradict each other outright — Sec. 5.1's absolute "Core 0 services no physical device interrupts" cannot hold in the single-core reference configuration Sec. 23 promises never to remove, and Sec. 6.1's "Core 0 never waits for a worker" is contradicted by Sec. 23's savestate "drained". Sec. 4.3's determinism sentence is false for exactly the events Sec. 10 exists to govern. Sec. 23 mandates two validations that its own named instruments cannot perform: a full-run bus trace of the reference workload needs **1,540 MiB** of statically-allocated storage on a 1 GB board that forbids allocation (measured, not estimated), and "workers at full load" cannot be produced by a frozen guest that emits twenty lines of UART and nothing else. The completeness gap is the largest single risk: the reference target has cores 1–3 parked in an unwakeable `wfe` loop, one 16 KiB stack commented "core 0 only", no `VBAR_EL1`, DAIF permanently masked and no interrupt controller anywhere — so Sec. 5.1's routing rule presupposes a subsystem that does not exist and whose owner the document never names. Finally, twelve of the document's diagrams collapse into run-on paragraphs when rendered, because the file contains no fenced code block at all.

---

## Findings

### D1 — Manifest conformance

**F1 — CONDITION — The one Manifest section that governs this document is never cited.**
Claim, falsifiably: Manifest §13.5 *Multi-Core Execution Strategy* is the section that authorises and constrains multi-core execution, and the artifact contains no reference to it.
Citation: `grep -n "13.5"` over the artifact returns nothing; the artifact's Manifest citations are §1.5, §6.4, §15.3, §15.5, §15.7, §16.3, §17.7, §23.2. Manifest lines 1510–1551 state four things multi-core "must never compromise" (machine timing, event ordering, reproducibility, hardware fidelity), the clause *"Parallel execution is allowed only when architectural boundaries guarantee deterministic behavior"*, a four-pipeline responsibility split, and *"The exact core allocation… must be validated through release specifications, on a per-platform basis where core counts or topology differ."*
Why it matters beyond bookkeeping: §13.5's pipeline split assigns **physical input acquisition to the Peripheral Pipeline**; the artifact's Sec. 9 assigns "asynchronous physical input acquisition" to Core 3, the diagnostic worker, and Sec. 8 assigns "physical input processing" to Core 2. A divergence from §13.5's own grouping is permissible — §13.5 says "may include" — but it is a divergence the document must show it made deliberately.
Resolution: add a section demonstrating conformance against §13.5's four "must never compromise" items one by one and against its per-platform validation clause, and state where the artifact's core assignment diverges from §13.5's pipeline grouping and why.

**F2 — CONDITION — Nothing the document introduces carries a Manifest §17.6 accuracy classification.**
Claim: Manifest §17.6 requires that *"Aminds must classify timing requirements according to historical importance… The selected accuracy level must be justified by historical behavior; compatibility requirements; engineering constraints."* The Real-Time Governor (Sec. 4.3), the event-visibility boundary (Sec. 10), the CIA-A TOD fixed-period convention (Sec. 16) and presentation lag (Sec. 7.1) are all timing mechanisms, and none is classified.
Citation: Manifest lines 1985–1999. The precedent for doing it properly is in this project's own ADR-0013 Decision 3, which classifies instruction totals and boundary-event placement as *cycle-accurate* and bus-cycle placement and exception-entry duration as *event-accurate*, naming H-2/H-3/H-6/H-7 as the discharge conditions.
Resolution: classify each introduced timing mechanism, or state which are outside §17.6 because they are wall-clock rather than machine-time properties — that distinction, made explicitly, would itself resolve much of F3 and F7.

**F3 — CONDITION — The Real-Time Governor has no architectural layer, and the two readings the document offers break different rules.**
Claim: Sec. 4.3 places the governor "on Core 0" and has it read "a HAL physical-time reference"; Sec. 5.1's v1.3 exception declares the per-core generic timer "Core 0's own architectural resource, not a platform device" and permits the governor to poll `CNTPCT_EL0` directly. The document never says which of Manifest §14.1's layers the governor belongs to.
Citation: Artifact Sec. 4.3 bullets 1 and 5; Sec. 5.1 paragraph beginning "The one named exception (v1.3)". Manifest §14.4 requires "hardware tick retrieval" to be a HAL service; the artifact's own Sec. 14 lists "ARM64 timer register details" among the things "The Emulation Core and Virtual Amiga Machine must not know"; the artifact's own Sec. 24 disowns prescribing ARMv8 platform details, and Sec. 4.3 then prescribes `CNTPCT_EL0`/`CNTFRQ_EL0`.
If the governor is machine-model code, Sec. 14 and Manifest §14.3 are broken by the direct-poll option. If it is execution-architecture code, then Sec. 5's enumeration of Core 0's responsibilities — which is written as exhaustive and does not include it — is incomplete, and Sec. 5.1's "not a platform device" carve-out is unnecessary because the prohibition never applied.
Resolution: assign the governor to a named layer, and derive the generic-timer access rule from that assignment rather than from an exception. (I verified the factual half of Sec. 4.3's claim: `boot.S:60-63` sets `CNTHCTL_EL2.EL1PCTEN|EL1PCEN` and zeroes `CNTVOFF_EL2` explicitly so that "R0377's CNTPCT_EL0 measurement is possible at all", and R0377 records `CNTFRQ_EL0` = 54 MHz. The reference is real; only its layer is unassigned.)

**F4 — NOTE — Sec. 12.1's v1.1 correction cites §15.3 for a proposition §15.3's text does not carry.**
Claim: the note says *"Listing Fast RAM here contradicted the Machine Profile Integrity Principle (Manifest Sec. 15.3)."* §15.3's actual text governs **machine profiles** — "A machine profile must describe a complete and internally consistent machine… 'Enable every available feature and create a maximum compatibility configuration' is prohibited." Sec. 12.1 is a taxonomy of memory *concepts*, not a profile, and listing a concept enables nothing.
Citation: Manifest lines 1724–1736. ADR-0016's map keeps `$200000–$9FFFFF` as `DEVICE_PLACEHOLDER (autoconfig, unclaimed)` citing F-M1 *"Primary 8 MB Auto-config space"* — Fast RAM's historical window is architecturally reserved, not architecturally excluded. What excludes Fast RAM is the ratified reference *configuration*, not §15.3.
Resolution: re-ground the note on the ratified machine configuration and ADR-0016's placeholder window. The mandate told me to check cited sections against their text rather than their gist; this is the one place a v1.1 correction is itself the defect.

**F5 — NOTE — §13.6 portability is not addressed, though §13.5's own last sentence raises it.**
Claim: §13.5 closes with *"on a per-platform basis where core counts or topology differ"*, and §13.6 requires that adding an ARM64 platform "must never require changes to the emulation core… timing or event architecture." Sec. 20 says the four-core table "is a Raspberry Pi 4 implementation strategy" but never says the architecture is well-defined at N=1 or N=2.
Citation: Manifest lines 1551, 1561–1568. The answer is already latent in the artifact — Sec. 23's *Reference Configuration Permanence* guarantees a runnable single-core build forever, which is exactly the N=1 degradation §13.6 needs — but the two are never connected.
Resolution: state the connection in one sentence.

**F6 — NOTE — The changelog attributes decisions to a review that does not exist in the repository.**
Claim: the v1.2 entry says the shared-resource item "corrects an overstatement in the v1.1 review." No v1.1 review is in the repository.
Citation: `grep -rn` for any multi-core review artifact under `releases/` and `docs/` returns nothing. Manifest §7.4 requires that "Every significant decision must be documented so future engineers can understand why it was made without relying on implicit assumptions", and §7.5 requires an ADR's alternatives to "remain understandable independently from the original author."
Resolution: either file the prior reviews as artifacts (R0398's precedent is exactly this — the review saved verbatim under `docs/`), or restate the corrected claim in the document so the correction stands without its source.

### D2 — Internal consistency

**F7 — CONDITION — Sec. 4.3's determinism sentence is false for precisely the events Sec. 10 exists to govern.**
Claim, falsifiably: Sec. 4.3 states *"The CCK count of any machine event is identical with the governor on or off; only wall-clock placement changes."* For any externally-sourced event this is false. Under Sec. 5.1, Core 0 learns of external events by consuming the queue at machine boundaries, so an event arriving at wall-clock time *T* acquires a machine-time visibility stamp that depends on how far the machine has advanced by *T* — approximately 7.45 × *T* with the governor off (R0375's measured ratio) and approximately 1 × *T* with it on. Different CCK, same physical input.
Citation: Artifact Sec. 4.3 bullet 2 against Sec. 10 ("Where physical arrival time cannot be reproduced exactly, the architecture must define when the event becomes visible") and Sec. 10.1 ("each event with its machine-time visibility stamp").
This is not a small over-statement: the sentence is doing the work of showing Sec. 4.3 conforms to Sec. 4, and it is the sentence a future implementer would cite to argue the governor needs no determinism analysis.
Resolution: qualify it to machine-*internal* events, and state explicitly that external-event stamps are governor-dependent — which is harmless for replay (the stamp is recorded) but fatal to Sec. 23's Single-Core Equivalence unless that test is specified to run with the governor off and no external input. Say so there too.

**F8 — CONDITION — Sec. 5.1's absolute rule is impossible in the configuration Sec. 23 promises never to remove.**
Claim: Sec. 5.1 states *"Rule: Core 0 services no physical device interrupts. All platform device IRQs are routed to secondary cores through interrupt-controller affinity"*, and binds "from the first SMP release onward." Sec. 23's *Reference Configuration Permanence* states that the single-core configuration — "the entire machine and all its output paths on Core 0, workers disabled" — "is **never removed**… remains buildable and runnable in every future release." In that configuration there are no secondary cores to route to.
Citation: Artifact Sec. 5.1 and Sec. 23. Both are v1.2 additions; the contradiction is between two additions of the same revision.
Resolution: make the rule conditional on the SMP configuration, or state that the reference configuration polls all platform devices and that every HAL service must therefore have a poll-mode implementation — which is a real design constraint on the Platform Output ADR and should be recorded as one, not discovered by it.

**F9 — CONDITION — Sec. 6.1's non-blocking invariant is contradicted by Sec. 23's savestate quiesce.**
Claim: Sec. 6.1 states *"Core 0 never waits for a worker. Not for a buffer to free, not for a consumer to catch up, not for a health check."* Sec. 23 states that a savestate is taken "at a machine boundary, with published-but-unconsumed work either **drained** or captured alongside." Draining published work is waiting for a consumer to catch up.
Citation: Artifact Sec. 6.1, Sec. 23 *Savestate Quiesce*. Again both v1.2.
Resolution: pick one. Either "drained" means Core 0 discards unconsumed published work (which is consistent with Sec. 6.1's defined-degradation model and should say "discarded"), or savestate is the one named exception to the non-blocking invariant and Sec. 6.1 must name it — the document's own style elsewhere ("The one named exception (v1.3)") shows how.

**F10 — CONDITION — Sec. 10.1's cross-release replay promise collides with a change the project has already decided to make.**
Claim: Sec. 10.1 states *"A game that boots, plays and behaves today can be proven to boot, play and behave identically after every future release."* A recorded event log is replayed against machine-time stamps; any release that changes when machine time advances changes where those stamps land relative to the machine's own state. The project has **decided** to implement prefetch (DS-1, "DECIDED 2026-08-26: it will be implemented", trigger before the Blitter), and Roadmap v1.4 records that this changes "which CCK slot the CPU occupies." Every Custom Chipset release changes machine timing by construction.
Citation: `CORRECTNESS_CAMPAIGN_STATE.md` §5.4 table C, DS-1; Roadmap v1.4 *"The prefetch trigger: before the Blitter"*; artifact Sec. 3, which asserts prefetch "is entirely unaffected by this architecture."
The architecture is indeed unaffected by prefetch. The *replay-golden regression claim* is not — and Sec. 3 asserting the one licenses the reader to miss the other. Note also Manifest §24.2, which permits validated behaviour to change with explicit justification: a golden replay that legitimately diverges is a normal event this document treats as impossible.
Resolution: bound the claim — replay goldens are stable across releases that do not change machine timing — and state what happens when one legitimately diverges (re-record, with the causing release named), so a future Gate 4 does not read a legitimate divergence as a regression.

**F11 — CONDITION — The document's own liveness and degradation counters are exactly what Sec. 11 prohibits without specified semantics, and it specifies none.**
Claim: Sec. 11 states *"Shared mutable state is prohibited unless its ownership and synchronization semantics are explicitly specified."* Sec. 6.1 then introduces: a per-worker liveness counter read by Core 0 "at a machine boundary"; a Core-0 liveness counter monitored by the diagnostic worker (v1.3); and degradation counts "counted, and the count reported unconditionally." None has an owner, a publication barrier, a visibility rule or a width.
Citation: Artifact Sec. 11's six-item "The implementation must define" list, against Sec. 6.1.
This is the rule-versus-its-own-machinery case: the mechanisms the document adds to enforce its invariants are the first violations of the invariant it states two sections later.
Resolution: bring the counters under Sec. 11's list explicitly, or state that they are single-writer/single-reader monotonic counters whose only required property is eventual visibility — which is probably true and is one sentence, but must be written.

**F12 — CONDITION — The document gives two different rules for when the ADR is authored, and they disagree under the actual Roadmap.**
Claim: the Status section says the ADR "is authored by the first release that implements any part of this architecture." Sec. 21 says "the **principle** of Sec. 25 should be ratified no later than ADR-0008's trigger at Paula." Under Roadmap v1.4's actual component order (CIA A, CIA B, Agnus, Copper, **Paula**, Blitter, **Denise**) and its actual placement of Platform Output *after* Custom Chipset (see F19), Paula precedes every release that could implement any part of this architecture. The two rules therefore name different releases.
Citation: Artifact Status paragraph and Sec. 21 final paragraph; Roadmap v1.4 §*Component order* and §*Platform Output*.
Resolution: separate the two things the document is conflating — ratifying the *principle* (which genuinely should happen by Paula, because ADR-0008's HAL interface must know whether submission crosses a core boundary) from authoring the *implementation ADR* (which belongs to the first implementing release). Both are defensible; stating them as one rule is not.

**F13 — NOTE — Physical input has two owners, and the event queue has an unstated producer count.**
Claim: Sec. 8 lists "physical input processing" under Core 2; Sec. 9 lists "asynchronous physical input acquisition" under Core 3. Sec. 10 requires every event to have "an ordering rule" and shows a single "Ordered Event Queue"; Sec. 11's preferred models are both *Single* Producer → *Single* Consumer. Two producers into one totally-ordered queue is outside both preferred models, and the document never says whether there is one queue or several, nor how they merge.
Citation: Artifact Sec. 8, Sec. 9, Sec. 10, Sec. 11. Manifest §15.6: "Every machine state element must have one authoritative owner."
Resolution: assign input acquisition to one core, or state the multi-producer ordering rule.

**F14 — NOTE — Sec. 5.1's own reasoning applies to the cores it routes interrupts to.**
Claim: Sec. 5.1 removes IRQs from Core 0 because they make "the real-time margin… jittery and unmeasurable" and prevent the governor honouring "a deadline whose budget fluctuates invisibly." It then routes all platform IRQs to "secondary cores" — which include Core 1 (frame deadline) and Core 2 (audio deadline), whose deadlines Sec. 6.1 treats as real enough to require an overrun policy.
Resolution: name which secondary core takes platform IRQs (Core 3 is the obvious answer and is consistent with Sec. 21's diagnostic-first ordering), or state that the jitter argument is accepted for workers and why.

**F15 — NOTE — Sec. 4.5's margin signal cannot distinguish the thing it was added to detect.**
Claim: Sec. 4.5 states *"The governor's own wait time is the margin signal. How long Core 0 waits at each pacing boundary is the real-time margin, measured continuously and for free."* Wait time falls both when the SoC throttles and when the guest workload rises — a Blitter-heavy frame and a thermally-throttled core produce the same signal. Sec. 4.5 exists precisely to make thermal erosion "visible before it matters," and its chosen signal conflates thermal erosion with guest behaviour.
Citation: Artifact Sec. 4.5 bullets 1 and 2. Bullet 2 already routes real thermal telemetry through the HAL to a secondary core, so a disambiguating signal is available and unused.
Resolution: state that the wait-time signal is a *composite* margin and that attributing a fall to thermal cause requires bullet 2's telemetry — or drop the "is the real-time margin" identity claim.

**F16 — NOTE — Sec. 21's stage list no longer describes an order.**
Claim: the stages are drawn as a sequence with arrows, but the v1.1 annotations put Stage 2 (R0374/R0375) after Stage 3 (R0359 onward) in release order, and Stage 1 already cites R0359–R0362 for the same work Stage 3 names.
Citation: Artifact Sec. 21, Stages 1–4.
Resolution: either collapse Stages 1 and 3, or relabel the diagram as a dependency graph rather than a sequence.

### D3 — Completeness

I asked, as instructed, what a bare-metal SMP release on a BCM2711 with four Cortex-A72 would have to invent from this text alone, and then checked each invention against the reference target as it actually exists.

**F17 — CONDITION — The entire SMP bring-up substrate is absent and unowned, and the reference target actively forecloses it today.**
Claim, in five verified parts:
- `src/hal/rpi4/boot.S:30-32` parks cores 1–3 in `park_loop: wfe; b park_loop` — an unconditional loop with no release address, no spin-table read, no mailbox poll. Nothing wakes them.
- `src/hal/rpi4/link.ld:36` reserves `. = . + 0x4000; /* 16 KiB stack, core 0 only - no other core reaches C code */`. There is one stack.
- `grep -rn "vbar\|VBAR"` over `src/hal/rpi4/` returns nothing: `VBAR_EL1` is never set, so there is no exception vector table on any core.
- `boot.S:72` enters EL1 with `SPSR_EL2 = 0x3C5` — D, A, I and F all masked — and nothing anywhere clears DAIF. Interrupts have never been enabled on this target.
- `src/hal/rpi4/config.txt` configures `arm_64bit`, `kernel`, `enable_uart`, `init_uart_clock` and nothing else; no interrupt controller is configured in any source file.

So Sec. 5.1's "All platform device IRQs are routed to secondary cores through interrupt-controller affinity" presupposes an interrupt subsystem that does not exist in any form, and Sec. 21's claim that the diagnostic worker is the lowest-risk first worker "with **zero fidelity exposure**" is true of the worker's *output* and false of the *change it requires*: secondary-core release, per-core stacks, per-core vectors, coherency enable and interrupt routing all sit in the boot path Core 0 itself executes.
Citation: the five items above; artifact Sec. 5.1, Sec. 21 v1.2 paragraph.
Resolution: name an owner and a trigger for the SMP bring-up substrate the way Sec. 18.3 names Denise's Gate 2 and Sec. 4.4 names the Platform Output ADR. Restate Sec. 21's risk claim as "zero *fidelity* exposure, non-zero *bring-up* exposure, and the bring-up exposure is shared with Core 0" — which is still a good argument for going first, and is the true one. This is legitimately deferrable work; what is not deferrable is saying who owns it.

**F18 — CONDITION — Sec. 10 states a "must define" and then does not define it, and Sec. 10.1 depends entirely on it.**
Claim: Sec. 10 says *"Where physical arrival time cannot be reproduced exactly, the architecture must define when the event becomes visible to the virtual machine."* Sec. 15 repeats *"The machine determines when an accepted input event becomes visible."* Neither states the rule. Undefined and unassigned: the number of queues, the total-order rule across sources, queue capacity, overflow behaviour (Sec. 11 requires it of every buffer), and the boundary at which Core 0 consumes — instruction boundary, scanline, frame.
Citation: Artifact Sec. 10, Sec. 11, Sec. 15. Manifest §17.5 requires that "Event priority and synchronization rules must be documented" and that the architecture "must not rely on thread scheduling." ADR-0013 Decision 2 fixes the machine's own sampling discipline for interrupts ("sampled at the start of a step… never left recognised-but-unprocessed between steps") — the precedent for exactly this rule exists and is not applied.
This is the single most consequential undefined mechanism in the document, because Sec. 10.1's replay reproducibility is a property of this rule and of nothing else.
Resolution: define the visibility rule, or name the release and Gate that will, and record that Sec. 10.1 is conditional on it.

**F19 — CONDITION — Sec. 11 and Sec. 13 defer to owners that are not owners.**
Claim: Sec. 11 defers six items to "the implementation"; Sec. 13 defers to "a platform-specific implementation specification." Neither names a release, an ADR or a trigger. Sec. 21 then makes both a *precondition of the first SMP release* ("proves… the Sec. 11 ownership protocol, the Sec. 13 coherency specification").
Citation: Artifact Sec. 11, Sec. 13, Sec. 21. Contrast Sec. 18.3 ("assigned to **the Denise release's Gate 2**") and Sec. 4.4 ("owned by the Platform Output ADR") — the document knows how to name an owner and does so twice, which is what makes these two conspicuous.
Concrete content the coherency spec must settle and the document does not mention exists: `src/hal/rpi4/mmu.c` already maps normal memory Inner-Shareable (`DESC_SH_INNER`, `TCR_SH0_INNER`) with `MAIR` Normal-WB, which is the right starting point — but `CPUECTLR_EL1` is never written anywhere in the tree (`grep -rn "CPUECTLR"` → nothing), and whether the A72 cores participate in cluster coherency at the point Aminds gets control is a fact about the firmware's armstub, not about this repository. That is exactly the class of question Manifest §4.3.1's 2026-08-25 amendment admitted the Arm ARM and the BCM2711 peripherals document to settle.
Resolution: name the owner of the Sec. 13 platform specification, and register the coherency precondition as a fact to be established against the Authorized sources rather than assumed.

**F20 — NOTE — There is no input-latency budget, and Sec. 7.1 conditions presentation lag on one.**
Claim: Sec. 7.1 permits lag "only when… input latency remains within project requirements." No project requirement is stated, cited or assigned.
Citation: Manifest §21.2 requires the architecture to consider "acquisition latency; event timestamping; synchronization with machine time; deterministic delivery"; §1.5 requires "low-latency input handling."
Resolution: name the owner of the budget (the Platform Output ADR is the natural one).

**F21 — NOTE — Only Core 0's failure and a worker *stall* are covered; a worker *fault* is not.**
Claim: Sec. 6.1 covers a stalled worker (liveness counter) and a stalled Core 0 (reverse watchdog). On bare metal with no vector table (F17), a data abort on Core 2 is unrecoverable and silent. The mandate asked me to consider the failure of any single core; the document considers two of the three failure modes.
Resolution: state that per-core fault handling is part of the SMP bring-up substrate whose owner F17 asks for.

**F22 — NOTE — "Machine State Snapshot" is offered with no cost bound in a document that elsewhere demands costs be measured.**
Claim: Sec. 6 offers "Machine State Snapshot" as a first-class thing a worker may receive. `sizeof(am_machine_t)` is 1,310,928 bytes (measured in R0398's own review, F-3). At 50 Hz that is ~65 MB/s of copying, all of it produced on Core 0. Sec. 23's *Shared-Resource Interference Measurement* identifies DRAM bandwidth as the hazard — for worker-side streaming, not for the snapshot production the same document authorises.
Resolution: bound it, or delete it in favour of "Immutable Work Description", which is what every diagram in Sec. 7, 8 and 18 actually shows.

**F23 — NOTE — Whether workers are a build-time or run-time configuration is unstated, and two Sec. 23 requirements depend on the answer.**
Claim: *Reference Configuration Permanence* requires the single-core build to remain "buildable and runnable"; *Shared-Resource Interference Measurement* requires the same release measured "workers idle and workers at full load." One reads as a build configuration, the other as a run-time switch.
Resolution: say which.

### D4 — Factual claims, verified with the toolchain

`verify` was built and run clean from a fresh tree:

```
cmake -S . -B <tmp>/bv -DCMAKE_BUILD_TYPE=Release && cmake --build <tmp>/bv --target verify
→ EXIT=0,  ALL CHECKS PASSED
→ 25,522 [PASS] assertions,  0 [FAIL],  124 suites reporting "=== RESULT"
```
(`CORRECTNESS_CAMPAIGN_STATE.md` records 25,447 at R0397; the delta is R0399–R0402. No finding — the artifact does not cite the suite count.)

**Every `RXXXX` citation checked.** All eighteen distinct identifiers in the artifact — R0001, R0002, R0003, R0123, R0324, R0325, R0353, R0354, R0358, R0359, R0362, R0374, R0375, R0383, R0387, R0396, R0397, R0398 — resolve to a real release directory. The milestone ranges in Sec. 3 are correct at both ends: R0324_CPU_Interrupt_Autovector / R0325_Machine_Timing_Master_Clock, R0353_Machine_Timing_Boundary_Poll_Stop / R0354_Memory_System_Address_Map, R0358_Memory_System_Slow_RAM_Configuration / R0359_First_68000_Execution_Host.

**Every stated figure traced to a frozen artifact.** All six check out, with provenance and date:

| figure | provenance | dated |
|---|---|---|
| 547 bytes | `tests/execution/frozen/rulez68k.bin` — `wc -c` = 547 | R0362/R0375 |
| SHA `b9137c74…` | `sha256sum` = `b9137c749f846e73a03ef6f0b3f6f4a2d95e941c4fd8876722dcf8edf03b8ea5`; matches R0375 `target/validation_report.md:47` | 25/08/2026 |
| 26,916,013 instructions | R0362 `R0362_Timed_Guest_Program.md:79`; R0375 target report line 138 | ✓ |
| 134,782,605 CCK | same two sources | ✓ |
| 5.095 s | R0375 `target/validation_report.md:13,196,231` | 25/08/2026 |
| 7.45× | R0375 line 14; R0377 table | 25/08/2026 |

The R0383 quotation is verbatim (`releases/R0383_Odd_Target_Fault_Boundary/docs/README.md:7`). The R0398 rule the Status section invokes is real (`R0398_ADR0020_Review_Conditions.md:127`, *"For future new-architecture ADRs the independent pass precedes the freeze"*). The R0375 method's generic-timer claim is accurate. **No load-bearing figure is undated or unsourced.** That is a genuine strength and I record it as such.

Against that, six claims fail verification.

**F24 — CONDITION — The document misstates Roadmap v1.4's placement of Platform Output, and its central recommendation rests on the misstatement.**
Claim: Sec. 3.1 states *"The planned Roadmap revision places a **Platform Output** capability before Denise."* Sec. 21 Stage 5 repeats *"(architecture for the Platform Output work planned in Roadmap v1.4, P1-a; required before Denise is observable)"*, and Sec. 21's closing paragraph makes it the recommended trigger: *"the Platform Output work of Roadmap v1.4, before the Denise release."*
Roadmap v1.4 says the opposite. Its §*Platform Output* heading *"Why a milestone, and not a release inside Custom Chipset"* concludes: *"A milestone of its own, placed between Custom Chipset and Historical Boot, is the honest shape — with one qualification recorded: if Denise's validation cannot wait, an explicit framebuffer release inside Custom Chipset, placed before Denise, is the alternative. **That is Francesco's call and the Roadmap does not foreclose it.**"* Denise is item 6 of 6 in the Custom Chipset component order, so "between Custom Chipset and Historical Boot" is after Denise. `PROMPT_CAMPAIGN_LEDGER.md:225` states it flatly: *"P1-a | DONE | … placed as a milestone between Custom Chipset and Historical Boot; **the in-milestone alternative recorded but not chosen**."*
Why this is the most serious finding here: an ADR authored from this text would encode, as settled, a scheduling decision the Roadmap explicitly reserved to Francesco and explicitly did not make. It also propagates: F12's contradiction only exists under the misreading, and Sec. 21's whole "what opens next" argument is built on it.
Resolution: restate Sec. 3.1 and Sec. 21 to Roadmap v1.4's actual placement, and present the before-Denise alternative as what it is — an open question for Francesco, with this document's observability argument as an *input* to it rather than an assumption of its outcome.

**F25 — NOTE (compounding F24) — "P1-a" and "P1-d" are cited as if they were Roadmap sections; they are prompt-campaign work-item identifiers.**
Claim: Sec. 20 cites "Roadmap v1.4 (P1-d)" and Sec. 21 "Roadmap v1.4, P1-a". `grep -rn "P1-a\|P1-d"` finds them only in `PROMPT_CAMPAIGN_LEDGER.md` and `docs/roadmap_v1_4_covering_note.md`. A reader following the citation into v1.4 finds nothing.
Resolution: cite the Roadmap sections by name (*Platform Output*, *Performance measurement cadence*).

**F26 — CONDITION — There is no R0396 trace ring.**
Claim: Sec. 21 recommends the diagnostic worker first because it means "**draining the R0396 trace ring** off-core." `am_bus_trace_t` is a linear caller-owned array — `records`, `capacity`, `count`, `dropped` (`include/aminds/am_bus.h:180-192`) — and when full it drops rather than wraps (`src/machine/am_bus.c:92-93`: `if (tr->count >= tr->capacity) { tr->dropped++; ... }`). There is no read index, no wrap, and `count`/`dropped` are plain `uint32_t` written by Core 0 on the grant path with no ordering — the unsynchronised shared mutable state Sec. 11 prohibits.
Why it matters: the "lowest-risk first worker" argument is that the diagnostic consumer merely drains a structure that already exists. It does not exist. Converting the linear buffer to a producer/consumer ring, under the Sec. 11 protocol, on the grant path measured at 19.52 ns/cycle off versus 20.85 ns on (R0396), is new work with a measurable cost on Core 0's hot path.
Resolution: say "the R0396 trace buffer, which the first SMP release must give a ring or hand-off discipline," and record the cost as something to be measured, not assumed away.

**F27 — CONDITION — Sec. 23's bus-trace equivalence proof cannot be executed at the scale it prescribes.**
Claim: Sec. 23 states *"A multi-core release that does not run both has not demonstrated this property"*, one of the two being "the R0396 per-cycle bus trace… proves that the authoritative Core 0 cycle stream is bit-identical with and without workers attached."
Measured, not estimated. I built a probe against `libaminds_machine.a`, loaded R0362's frozen guest through the R0357 historical boot, attached a trace with 8,000,000 records (183.1 MiB) and ran to first drop:

```
steps executed        : 3,199,889
records written       : 8,000,000   dropped: 2
  CYCLE records       : 4,800,112
  BOUNDARY records    : 3,199,888
records per boundary  : 2.500
extrapolation to the full R0362 workload (26,916,013 instructions):
  full-run records    : 67,292,388
  full-run bytes      : 1,540.20 MiB
```

The reference board is a Raspberry Pi 4 Model B **1 GB** (ADR-0008, Context). `tests/check_no_dynamic_allocation.sh` forbids dynamic allocation in `src/machine` and `src/hal` — *"a freestanding bare-metal target has no heap at all, so this rule applies there even more strictly"* — so the storage must be a static array. And `am_bus_trace_compare` refuses outright when anything was dropped (`am_bus.c:322-325`, field `"trace incomplete: records were dropped"`), so a truncated trace does not degrade gracefully into a partial comparison.
Resolution: specify the comparison over a *bounded window* — a fixed instruction count, or a fixed number of frames — and state the window. The property is provable; the prescription as written is not executable on the reference platform at the reference workload.

**F28 — CONDITION — Sec. 23's and Sec. 20's interference measurement cannot be performed by the instrument they name.**
Claim: Sec. 23 requires "every release that adds or changes a worker runs the frozen R0375 measurement **twice — workers idle and workers at full load** — and reports the delta as the interference cost", and Sec. 20 requires the same method for any allocation change. The R0375 method runs R0362's frozen guest, which prints twenty lines of `"Amind Rulez!!\n"` over 38 s of Amiga time through `TRAP #15` hostcalls and then STOPs (`tests/execution/am68k_timed_check.c`, and `am_chipset_tick` is a no-op placeholder per ADR-0015 Decision 4). It generates no video, no audio and no input. There is nothing to load a presentation or peripheral worker with.
Resolution: keep the *cadence* — the frozen method for the machine-side figure — and name a separate, still-to-be-defined worker-load workload for the interference delta, with an owner. The honesty of the interference item is one of the document's best passages; the instrument named cannot deliver it.

**F29 — CONDITION — Sec. 3's baseline statement is wrong in both range and status.**
Claim: Sec. 3 lists *"the Correctness Campaign (R0359–R0398), **closed**"*, and the header dates the revision "2026-08-26 against the repository state at R0398."
At the moment of the artifact's own commit (`c38380b`), the tree already contained R0399, R0400, R0401 and R0402 — all correctness-campaign work, R0402 introducing a new ADR-0021. And the campaign is not closed: `CLAUDE.md` item 1 names `CORRECTNESS_CAMPAIGN_STATE.md` as **the live active state file**, and that file's §5.3 records *"§4's debts 1 and 3 remain OPEN, with triggers."* What closed was the post-group-0 *brief*, §1–§6.
Why it matters: Sec. 3 uses the claim to declare that the proposal "does not reopen completed… Correctness Campaign decisions" — treating an open body of work as complete. Consequently Sec. 3.1's ADR map omits ADR-0021 entirely, and omits ADR-0016, whose address map is the actual subject of Sec. 12.1.
Resolution: restate the baseline as R0402, mark the campaign open with its two remaining debts, and extend Sec. 3.1's map to ADR-0016 and ADR-0021.

**F30 — CONDITION — Twelve diagrams collapse into run-on paragraphs when the document is rendered.**
Claim: `grep -c '```'` over the artifact returns **0** — there is no fenced code block anywhere. Eleven of the ~18 arrow diagrams begin at column 0 and are followed by 8-space-indented `|` and `v` lines. Under CommonMark an indented code block cannot interrupt a paragraph, so those lines are lazy continuations and the whole diagram renders as one line of prose. A scan of head-lines at column 0 immediately followed by an indented `|` finds 44 such transitions, spanning: Sec. 4.2 (both diagrams), Sec. 7, Sec. 8 (both), Sec. 9, Sec. 10, Sec. 11 (both), Sec. 15, Sec. 16, Sec. 17, Sec. 18, Sec. 19, Sec. 21's stage list, Sec. 22. The indented diagrams (Sec. 2, Sec. 4.1, Sec. 6) survive as code blocks.
Why it is a finding and not a typo: the document's argument is carried by direction. Sec. 4.2's *"Never: Physical Time → HAL → Machine Time"* is the load-bearing prohibition of the whole architecture, and it renders as `Physical Time | v HAL | v Machine Time` — the same run of words as the permitted diagram immediately above it. Whether this predates the transmission the commit message discloses I cannot determine and do not assert; it is the state of the artifact I was asked to hash.
Resolution: fence every diagram.

**F31 — CONDITION — Sec. 4.3's claim that the machine "has nothing to pace against" before Agnus is falsified by the project's own frozen guest.**
Claim: Sec. 4.3 states *"the governor becomes meaningful when the machine has externally observable time — the natural release is the one that gives Agnus its beam counter. Before that it has nothing to pace against."*
`am_timing_t` has carried `cck`, `hpos`, `vpos` and `frame` since R0325 (`include/aminds/am_timing.h:95-114`; ADR-0013 Decision 1), so scanline and frame boundaries — the two pacing boundaries Sec. 4.3 itself proposes — exist today. More decisively, R0362's frozen guest *already* produces externally observable time: it emits a UART line every two seconds of Amiga time, verified to within 1–4 CCK, and under a governor those lines would appear every two seconds of wall clock. The pacing target exists, is frozen, and is the one the project measures against.
Why it matters: this sentence places the governor in the plan, and placement is one of the few concrete recommendations the document makes.
Resolution: separate *machine-visible* beam registers (which do need Agnus) from *pacing boundaries* (which do not), and re-derive the placement. It may still land at Agnus for good reasons — a UART-only guest is a thin justification for a governor — but the reason given is false.

**F32 — NOTE — Sec. 23 cites ADR-0018 Decision 5 for a precedent Decision 5 declines to set.**
Claim: Sec. 23 says *"The precedent for 'serialized state must not smuggle process state' is ADR-0018 Decision 5, where the dispatch index is rebuilt rather than restored."* Decision 5 says the opposite: it registers under §24.3 that "if a future release ever restores an `am_cpu_t` into a fresh process by copy or snapshot, `initialized` would arrive without the build having run, and **every opcode would report `NOT_IMPLEMENTED` with the CPU untouched** — legal, silent and wrong. No savestate feature exists today; the resolution path is to build in the dispatcher's guard instead, or to validate on restore." It is an open registered hazard with two candidate resolutions, not a chosen one. The text that does support the artifact's proposition is **Decision 8**: "It is a pure function of a `static const` table… can be recomputed from nothing at any time: identity, not state."
Resolution: cite Decision 8, and note that Decision 5's hazard becomes live the moment savestates arrive — which Sec. 23 is the section proposing.

**F33 — NOTE — Sec. 3.1 cites ADR-0005 as standing precedent without its status.**
Claim: ADR-0005's Status is *"Superseded (2026-08-24, Memory System milestone close)"*, superseded by ADR-0015 and ADR-0016. Sec. 3.1 groups it with ADR-0004 under "deferred abstractions" and calls the pair "the project's standing precedent." The precedent survives in ADR-0004 and ADR-0008, both Accepted; ADR-0005 is the one that was superseded *by the bus finally being built*, which makes it the weakest possible support for "an abstraction is not built before a real caller exists."
Resolution: cite ADR-0004 and ADR-0008, and mention ADR-0005 with its status if at all.

**F34 — NOTE — Sec. 6.1's quotation of R0387 S-5 is not verbatim.**
Claim: the artifact quotes *"a dropped case leaves the denominator, so every percentage above it is quietly wrong."* The rule as recorded reads *"A dropped case leaves the denominator and makes every percentage above it wrong."* (`CORRECTNESS_CAMPAIGN_STATE.md` §4.) The paraphrase is faithful in sense and is inside quotation marks.
Resolution: quote it as written or drop the quotation marks.

**F35 — NOTE — Sec. 4.3's de-hardcoding resolves to nothing today.**
Claim: Sec. 4.3 says the free-running speed is "whichever measurement the per-component cadence has produced last." The per-component cadence is a proposal in an unapproved Roadmap and has produced zero measurements; execution is Francesco's alone.
Resolution: keep the dated citation to R0375/R0377 as the current value and say the cadence will replace it.

**F36 — NOTE — Typo.** Sec. 22: "the physical Raspberry**ry** Pi 4".

**Incidental, outside the artifact and reported because I found it while verifying a citation:** `Aminds_Strategic_Roadmap_v1.4.md` is titled "v1.4 (PROPOSAL)" and its metadata block six lines below reads `**Document Version:** 1.3`, with a revision history ending at v1.3. Not a finding against this document; worth one line to whoever owns v1.4.

### D5 — ADR-readiness

If PASS were granted today, the ADR would commit the project to: (1) one authoritative deterministic machine domain, workers strictly derived — **supported**; (2) Core 0 free of platform interrupts — **not supported as an absolute**, see F8; (3) a real-time governor of unassigned layer paced against `CNTPCT_EL0` — **partially supported**, see F3, F7, F31; (4) an event boundary whose visibility rule is undefined — **not supported**, F18; (5) deterministic replay as a cross-release regression instrument — **over-committed**, F10; (6) a validation regime with two unexecutable requirements — **not supported**, F27, F28; (7) a staging plan whose trigger misreads the Roadmap — **not supported**, F24.

**F37 — CONDITION — The document has no custodian and no freeze mechanism, yet Sec. 3.1 makes it a binding input to another Gate.**
Claim: Sec. 3.1 states *"**This document is an input to that Gate 2**: the HAL interface must be designed aware of whether frame and audio submission may cross a core boundary."* The document lives at the repository root, is not a release artifact under Manifest §30.2, is not frozen under §36.1, and names nobody responsible for its next revision. A mutable, unowned document is being made a normative input to an approved ADR's revisit.
Citation: Artifact Sec. 3.1; Manifest §30.2, §36.1, §11.1's authority order.
Resolution: either freeze it inside a release folder (R0398's precedent: the review saved verbatim under `docs/`), or state that it is an *advisory* input and that the binding requirement on ADR-0008's Gate 2 is whatever that Gate itself adopts.

**F38 — CONDITION — Sec. 16's TOD wiring is unverified and is load-bearing for a HAL path the ADR would specify.**
Claim: Sec. 16 states the CIA-B/CIA-A split, correctly marks it *"recalled knowledge [that] MUST be verified against the AHRM and A500 schematics by the CIA release before any implementation (Manifest Sec. 6.4)"* — and then derives from it a specified HAL entry point ("External TOD Event → Deterministic Event Boundary → CIA-A TOD Model (external-reference mode only)") and a default modelling convention. If the CIA-A premise does not survive verification — if that counter's historical source turns out to be machine-internal too — the entire HAL path in Sec. 16's diagram has no historical justification and should not exist.
Citation: Manifest §6.4 (No Fabricated Knowledge); §4.3.1's Authorized sources. The project's own discipline for this is the hypothesis register: H-1 and its siblings state a convention *and* a discharge trigger, and are not built on until discharged.
Resolution: either verify against the AHRM before the ADR is authored, or register the split as a numbered hypothesis in `CORRECTNESS_CAMPAIGN_STATE.md` §5.4 with the CIA release as its trigger, and mark Sec. 16's HAL path as conditional on it. The document does the first half of this discipline well; it does not do the second.

**F39 — NOTE — Sec. 20 and Sec. 23 impose a per-change validation only Francesco can execute.**
Claim: Sec. 20 requires "a performance measurement by the frozen R0375 method" for any allocation change; Sec. 23 requires it twice for any worker change. R0375's method is Bare-Metal Target Validation on physical hardware, which `CLAUDE.md` and Roadmap v1.4 §*Performance measurement cadence* both place with Francesco alone, no exceptions.
Resolution: state it. An ADR that makes every worker change human-gated should say so, so the cadence is a known cost rather than a discovered one.

**F40 — NOTE — No Roadmap milestone exists for Stages 5–7.**
Claim: neither Roadmap v1.3 (in force) nor v1.4 (proposal) contains any reference to multi-core, SMP or parallel execution — `grep -n -i "multi-core\|multicore\|SMP\|parallel"` over both returns nothing. Sec. 24 declares that this architecture does not "modify the Strategic Roadmap."
This is not fatal — Manifest §28.2 is explicit that "Roadmap Is Direction, Release Is Commitment" — but an ADR that schedules three stages the Roadmap does not name should say which document will name them.

---

## Dimension reports

| | BLOCKING | CONDITION | NOTE | total |
|---|---|---|---|---|
| **D1** Manifest conformance | 0 | 3 | 3 | 6 |
| **D2** Internal consistency | 0 | 6 | 4 | 10 |
| **D3** Completeness | 0 | 3 | 4 | 7 |
| **D4** Factual verification | 0 | 6 | 7 | 13 |
| **D5** ADR-readiness | 0 | 2 | 2 | 4 |

**D1 (F1–F6).** Read the artifact against Manifest Part IV in full: §13.5, §13.6, §14.2–14.4, §15.3, §15.5–15.7, §16.2–16.4, §17.1–17.7, §18.1–18.5, §21.2–21.4, §23.1–23.3, §25.1–25.4, and each section the artifact cites by number, checking the cited text rather than its gist. The non-goals (§25) are clean — nothing here makes Aminds a general-purpose emulator, a shortcut layer, a modernised replacement or an OS dependency, and Sec. 26 restates §26 faithfully. §18 (memory and bus) is untouched by design and correctly so: Sec. 12's three-way separation is exactly §18.1's "memory is hardware" plus §1.6's platform separation, and Sec. 12.1's contents match ADR-0016's map. The failures are §13.5 unaddressed, §17.6 unapplied, the governor's layer unassigned, and one citation (§15.3) invoked for a proposition its text does not carry.

**D2 (F7–F16).** Walked every pair of sections that share a resource or state a rule with an exception: 4.3↔4↔17.7, 4.3↔4.5, 4.3↔10↔10.1, 5↔5.1↔14, 5.1↔23, 6↔6.1↔23, 8↔9↔10↔11, 11↔6.1, 18.1↔18.3, Status↔21, 21↔3.1. Sections 7/7.1, 12, 17, 19, 24, 25 and 26 hold internally and against their neighbours. Four contradictions survive, three of them between v1.2/v1.3 additions and one between the Status section and Sec. 21 — which is the pattern the mandate predicted: additions reviewed by the session that wrote them are checked against the base text but not against each other.

**D3 (F17–F23).** Enumerated what a first SMP release must invent from this text alone, then checked each against `boot.S`, `link.ld`, `config.txt`, `mmu.c` and the tree. Legitimately deferred with a named owner: the publication-boundary question (Sec. 18.3 → Denise's Gate 2), the pacing-reference choice and the PAL rate question (Sec. 4.4 → Platform Output ADR), the display fidelity mapping. Silently missing, no owner: SMP bring-up and per-core interrupt/fault handling; the event visibility rule and queue topology; the Sec. 11/13 protocols; the input-latency budget; the snapshot cost bound; the worker enable mechanism. `mmu.c` is a partial credit — Inner-Shareable normal memory is already in place — but the coherency precondition is unnamed and `CPUECTLR_EL1` is written nowhere in the tree.

**D4 (F24–F36).** Built and ran `verify` clean (25,522 PASS / 0 FAIL / 124 suites / exit 0); checked all eighteen `RXXXX` citations against real directories; verified all six load-bearing figures against frozen artifacts with dates; confirmed the R0383 and R0398 quotations verbatim; confirmed `am_bus_trace_*` exists with the shape the document relies on; and wrote a probe that measured the trace's actual record rate against the project's own reference workload rather than reasoning about it. The instruments exist. The provenance discipline on figures is genuinely good. What fails is the Roadmap reading, the trace-ring claim, two unexecutable validation prescriptions, the baseline range and status, the "nothing to pace against" claim, and the rendering.

**D5 (F37–F40).** Assessed each of the seven commitments an ADR would carry against its evidence, and asked what the document marks as pending against the Authorized Technical Ground Truth versus what it should have marked. It marks two things correctly (Sec. 16's TOD wiring, Sec. 18.3's collision registers) and then builds on the first anyway. It should also have marked, and did not: the BCM2711/A72 coherency and interrupt-routing preconditions, which Manifest §4.3.1's 2026-08-25 amendment made answerable from the Arm ARM and the BCM2711 peripherals document.

---

## Conditions for approval

Each is actionable without my writing the fix, and each names the finding it closes.

1. **Address Manifest §13.5 explicitly** — conformance against its four "must never compromise" items and its per-platform validation clause, and where the core assignment diverges from its pipeline grouping. *(F1)*
2. **Classify every timing mechanism the document introduces under §17.6**, or state which are wall-clock rather than machine-time properties and therefore outside it. *(F2, and it largely closes F3 and F7)*
3. **Assign the Real-Time Governor to a named architectural layer**, and derive its generic-timer access from that assignment rather than from an exception to Sec. 5.1. *(F3)*
4. **Correct Sec. 4.3's determinism sentence** to machine-internal events, and state that external-event stamps are governor-dependent — then propagate the consequence to Sec. 23's Single-Core Equivalence, which must be specified with the governor off and no external input. *(F7)*
5. **Resolve Sec. 5.1 against Sec. 23's permanent single-core configuration** — make the interrupt rule conditional, or require a poll-mode implementation of every HAL service and record that as a constraint on the Platform Output ADR. *(F8)*
6. **Resolve Sec. 6.1 against Sec. 23's savestate quiesce** — "discarded", or a named exception to the non-blocking invariant. *(F9)*
7. **Bound Sec. 10.1's replay claim** to releases that do not change machine timing, and state what happens when a golden replay legitimately diverges. *(F10)*
8. **Bring the liveness and degradation counters under Sec. 11's own six-item list.** *(F11)*
9. **Separate ratifying the principle from authoring the implementation ADR**, and state the trigger for each. *(F12)*
10. **Name an owner and trigger for the SMP bring-up substrate** — secondary-core release, per-core stacks, per-core vectors, coherency enable, interrupt routing — and restate Sec. 21's diagnostic-worker risk claim as "zero fidelity exposure, non-zero bring-up exposure, shared with Core 0." *(F17, F21)*
11. **Define the event-visibility rule and queue topology**, or name the release and Gate that will, and record Sec. 10.1 as conditional on it. *(F18, F13)*
12. **Name owners for the Sec. 11 ownership protocol and the Sec. 13 coherency specification**, and register the BCM2711/A72 coherency precondition as a fact to be established against the Authorized sources. *(F19)*
13. **Correct Sec. 3.1 and Sec. 21 to Roadmap v1.4's actual placement of Platform Output**, and present the before-Denise alternative as Francesco's open call with this document's observability argument as an input to it. Cite Roadmap sections by name rather than by prompt-ledger identifier. *(F24, F25)*
14. **Correct the trace-ring claim**, and record the cost of giving the R0396 buffer a cross-core hand-off discipline as something to be measured on the grant path. *(F26)*
15. **Specify Sec. 23's bus-trace comparison over a bounded window**, with the window stated. *(F27)*
16. **Separate the machine-side cadence from the worker-load interference measurement**, and name an owner for the worker-load workload. *(F28)*
17. **Restate the baseline as R0402**, mark the Correctness Campaign open with its two remaining debts, and extend Sec. 3.1's ADR map to ADR-0016 and ADR-0021. *(F29)*
18. **Fence every diagram.** *(F30)*
19. **Re-derive the governor's placement** from the distinction between machine-visible beam registers and pacing boundaries. *(F31)*
20. **Fix the citations:** ADR-0018 Decision 8 rather than Decision 5; ADR-0004/ADR-0008 rather than the Superseded ADR-0005; re-ground Sec. 12.1's Fast RAM note on the ratified configuration and ADR-0016 rather than §15.3. *(F32, F33, F4)*
21. **Decide the document's custodianship** — freeze it in a release folder, or downgrade Sec. 3.1's "input to that Gate 2" from binding to advisory. *(F37)*
22. **Either verify Sec. 16's TOD wiring against the AHRM before the ADR is authored, or register it as a numbered hypothesis with the CIA release as its trigger** and mark the Sec. 16 HAL path conditional on it. *(F38)*

Not conditions, offered as improvements: F5 (connect Sec. 23's permanence to §13.6), F6 (file the prior reviews), F14, F15, F16, F20, F22, F23, F34, F35, F36, F39, F40.

---

## Closing question, answered explicitly

> *"If an ADR were authored from this document as it stands, what is the most likely way it causes trouble later, and is that acceptable?"*

**The most likely way is F24 hardening into a fact.** Not the internal contradictions — those are loud, and the first implementer who tries to build the permanent single-core configuration under Sec. 5.1's absolute interrupt rule will hit F8 within a day and raise it. Not the unexecutable validations either: F27 announces itself the moment somebody sizes the buffer.

The Roadmap misreading is quiet, and it is quiet in the specific way this project has learned to fear. Sec. 3.1 states that Roadmap v1.4 "places a Platform Output capability before Denise." Roadmap v1.4 places it after Custom Chipset entirely and records the before-Denise alternative as *"Francesco's call and the Roadmap does not foreclose it."* Once that sentence is inside a ratified ADR, it stops being a reading of the Roadmap and becomes a premise. Sec. 21's Stage 5 trigger cites it. F12's ADR-authoring contradiction only exists because of it. The next document that needs to know when Platform Output opens will cite the ADR rather than the Roadmap, because the ADR is normative and the Roadmap is not — and a scheduling decision Francesco explicitly reserved will have been made for him by a chain of citations, each individually reasonable.

This project has a name for that failure and a rule against it. `CORRECTNESS_CAMPAIGN_STATE.md`'s own H-8 correction at R0400 records the pattern precisely — *"a **coverage** fact was embedded inside a **timing** hypothesis, so a release that changed coverage invalidated a sentence in a register nobody was re-reading"* — and the rule it derived: *"a hypothesis entry states its own subject and cites coverage facts by reference, never by embedding them."* F24 is the same shape: a scheduling fact embedded inside an architectural recommendation, in a document nobody will re-read once the ADR exists. R0402's own Gate 2 register (G-1) makes the same demand in different words: *"the covered/uncovered boundary does not track the ISA exactly, and no document may imply it does."*

**Is it acceptable? No — but only because it is cheap to fix.** It is two sentences in Sec. 3.1 and Sec. 21. That is why this is PASS WITH CONDITIONS and not FAIL: the architecture underneath is right, the figures are honest and dated, the instruments are real, and the one finding with a long tail costs less to repair than this paragraph took to write. What would make it unacceptable is authoring the ADR first and discovering it at Denise's Gate 2, three milestones downstream, with a ratified document to argue against.
