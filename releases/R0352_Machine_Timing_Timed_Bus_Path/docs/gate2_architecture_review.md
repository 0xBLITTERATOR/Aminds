# R0352 — Gate 2 Architecture Review (first pass)

**Release:** R0352_Machine_Timing_Timed_Bus_Path (design phase; ADR-0015 Proposed)
**Gate:** 2 — Architecture Review (Manifest §28.5; Part V Engineering Gates)
**Reviewer model, stated per the No Magic principle (§7.2):** this review was
**CONFIGURED to run on Fable 5 at the maximum effort tier**, per the Machine
Timing design-phase override (`CLAUDE.md`; `MACHINE_TIMING_MILESTONE_STATE.md`):
the invoking session passed `model: fable` explicitly on the subagent
invocation; the repository pin is `"model": "fable"` with
`"fallbackModel": ["opus"]` (`.claude/settings.json`, read this session);
`~/.claude/settings.json` carries `"model": "claude-fable-5[1m]"` and
`"effortLevel": "xhigh"` — the nominal xhigh/"Max" naming discrepancy flagged
at R0326 remains open and is restated here, not resolved silently. No fallback
substitution was observed in this invocation, so no substitution record is
required (Gate Model Policy rule 14); the configured-model statement above is
the disclosure the override's two-part discipline requires — a session cannot
introspect its own weights.
**Date:** 2026-08-23
**Authority note:** this review is a recommendation. Final approval rests with
Francesco (Manifest, *Human and AI Collaboration*; Roadmap §3). Nothing here
passes the Gate on its own, and per the milestone's own stop condition no
implementation begins before his approval.

Documents reviewed, in the required order: Manifest v1.3 Parts II–IV (§4.1,
§4.2, §4.4, §6.3–6.5, §7.2–7.5, §14.2–14.4, §15.6/15.7, §16.2–16.4,
§17.2–17.7, §18.1–18.3, §20.3/20.4, §23.2, §11.1/11.2, §24.2); Roadmap v1.3
§9/§10/§12; ADRs 0001–0015 (0003, 0004, 0005, 0006, 0012, 0013, 0014 read
closely; 0004/0005's revisit triggers checked verbatim);
`MACHINE_TIMING_MILESTONE_STATE.md` in full (`CPU_MILESTONE_STATE.md`
consulted for precedent only); the three documents under review in full
(Gate 0 design record, ADR-0015, R0352 Release Document); R0325's
`research_machine_timing_ground_truth.md` (F-1…F-13, H-1…H-8, S-1) and
`machine_timing_architecture.md` (Secs 4–15) in full; the Gate Model Policy
(rules 10–15). **Every safety-critical claim below was verified against the
code, not taken from the design prose** — Section 4 records the evidence.

---

## 1. What is genuinely new

Per rule 13, Gate 0's escalation finding is taken as given; this section
states precisely what the new surface is.

1. **The project's first inter-subsystem mediating component**: `am_bus` —
   the Machine Bus deferred by ADR-0004 (R0002) and ADR-0005 (R0003), now
   introduced with both of their revisit obligations honoured (ADR-0004's
   Future Implications demand exactly this: the introducing Release's Gate 2
   "should explicitly reference this ADR" — done, here and in ADR-0015).
2. **The first machine-time-bearing access path**: the six frozen
   `am_memory_*` accessors become the CPU's timed bus-cycle path when a bus
   is attached, with a parallel untimed storage sextet — the first time a
   frozen public interface acquires a second, state-dependent meaning.
3. **The executing machine step**: `am_machine_step` clause (iii) — the first
   time the composed machine drives `am_cpu_execute_instruction`, ending
   ADR-0006's isolation posture, which has held since R0004.
4. **The first cross-instance-address-bearing state** (wiring pointers) and
   the consequent first refinement of the machine-determinism comparison —
   the collision the Gate 0 record found between attachment-by-pointer and
   the skeleton suite's cross-instance `memcmp` (verified, Section 4(a)).
5. **Three new registered accounting items** (X-C6, X-C7, X-P15) and one new
   piece of CPU execution state scheduled for R0353 (`stopped`).

Item 2 is this review's centre of gravity: the timed/untimed split on a
single frozen interface is where a hidden-coupling or leakage mistake would
be cheapest to make and most expensive to unmake. Sections 3 and 6.2 examine
it directly.

## 2. Evaluation against the Priority Order (§7.3)

1. **Historical Fidelity.** The grant model implements F-6/F-9 exactly as
   transcribed (contention as wait states, never loss of mastership; 4-clock
   word cycles = 2 CCK; alternate-slot full speed); the CPU-eligible parity
   is taken from Figure 6-9's structure per F-13's discipline, exactly as
   ADR-0013's Future Implications instructed; Alt C2 (per-grant 16-bit
   transfers) deliberately refuses an atomicity the hardware does not have —
   fidelity chosen over convenience with zero present-day observable cost.
   The reset sequence lands on Table 8-14's documented 40 clocks by
   arithmetic verified in Section 4(f). X-C6 and X-C7 are disclosed,
   numbered conventions where the sources are silent — §6.4 honoured in both
   directions (adopting what the source prints, refusing to invent what it
   does not). One classification overstatement (the 32-bit word order called
   "a transcription") is Condition 6.
2. **Architectural Correctness.** One owner per new state element
   (arbitration policy, catch-up loop and `cpu_word_cycles` on the bus;
   storage and the attachment on Memory; the clock stays Timing's); the
   participant order becomes structural code (`am_chipset_tick`) rather than
   a comment; the module cycle is broken by forward declaration plus a
   storage path that cannot re-enter the bus — no function-pointer seams, no
   context threading. The step's clause selection remains a function of
   machine state, never the caller (ADR-0013 Decision 2 preserved verbatim).
3. **Maintainability.** Zero CPU churn (~1,295 accessor call sites untouched,
   verified); `am_cpu.h` at zero diff for R0352; the bench posture
   byte-identical through the same six names, keeping ~49 frozen suites
   green unchanged.
4. **Reproducibility.** The grant loop is a pure function of machine state;
   Decision 8 preserves two-machine determinism as equality of state with
   wiring (identity) excluded — evaluated in Section 6.1 and found a real
   preservation, not a weakening, subject to Condition 4's strengthening.
5. **Performance.** Correctly untouched: no per-CCK polling of an idle CPU
   (Model C's property, inherited), catch-up batching explicitly left open
   behind the same interface.
6. **Development Convenience** decided nothing; where it aligns (A3's zero
   churn), fidelity and §18.1's own placement of timing under memory
   behaviour were established as the grounds first, by ADR-0013.

## 3. Boundary checks — each boundary in force, touched or not, and how

| Boundary | Touched? | Finding |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes | `am_bus` lives in the Virtual Machine Model layer beside its peers; no layer is bypassed; Memory delegates timing explicitly rather than the CPU bypassing Memory to reach the bus. **Pass.** |
| **§14.3 No Leakage** | No new surface | No host time, no HAL include; the grant loop advances only `am_timing_tick`. **Pass.** |
| **§14.4 HAL Boundaries** | No (`src/hal/**` zero diff) | Real-time pacing stays platform-layer (ADR-0013), restated in Future Implications. **Pass.** |
| **§15.6 State Ownership** | Yes — the core of Decision 1 | `cpu_word_cycles` gets its single owner (obligation (g)); R0353's `stopped` is CPU-owned; the previous-IPL history is bus/poll-owned, closing the choice ADR-0012 deliberately left open without pre-committing a CPU field. One omission: the bus's own bookkeeping is missing from Decision 9's reset order (Condition 5). **Pass with condition.** |
| **§15.7 State Visibility** | Yes — directly | The storage sextet: examined in Section 6.2; found to be a machine-model necessity (DMA participants, cycle-breaking) that tests and observation also use — not a validation mechanism inside the model. Observation through the timed path would advance time; the ADR correctly routes observation to the storage path. Missing: the structural guarantee that the CPU never uses it (Condition 8). **Pass with condition.** |
| **§16.2 Component Isolation** | Yes | `am_bus` is independently testable (bench timing/chipset instances), observable (plain fields), replaceable (the Custom Chipset milestone replaces the arbiter behind the same operation). **Pass.** |
| **§16.3 No Hidden Coupling** | Yes — the attachment is the test case | `am_memory_attach_bus` is explicit, wired in exactly one place (`am_machine_init`), documented, and NULL means today's bench semantics. The `const` contract is restated in the header instead of left as a C idiom — the correct anti-magic move (§7.2). Obligation (f)'s test assertion must be named explicitly (Condition 8). **Pass with condition.** |
| **§16.4 / §17.5 Event Ordering** | Yes — obligation (c) | The per-CCK order list is decided and correct, but the counter/boundary convention that makes Decision 9's arithmetic unambiguous is not stated — two implementations one CCK apart both satisfy the current text (Section 4(f)). **Condition 1.** |
| **§17.2/17.3** | Yes | Time still advances only through `am_timing_tick`, one CCK at a time, inside the bus's loop. **Pass.** |
| **§17.6 Accuracy Classification** | Yes | Unchanged from ADR-0013 Decision 3 and restated; X-C6/X-C7 extend the disclosed-convention register rather than the cycle-accurate claim. **Pass.** |
| **§18.1–18.3, §20.3/20.4** | Directly implemented | Timing/contention as memory behaviour (§18.1) via the attachment; deterministic arbitration (§18.3) — parity-only today, slot-class table later behind the same interface; the CPU initiates but never owns (§20.4), and never advances independently of the machine clock (§20.3) — the charge loop is the machine's, not the CPU's. **Pass.** |
| **§23.2 Deterministic Tracing** | Forward-binding | The single attachment point exists, but the dropped `size` parameter would make byte-vs-word transfers untraceable — contradicting ADR-0013 Decision 6's own bus-cycle vocabulary and the milestone design's own sketch. **Condition 2.** |
| **§11.2 Authority After Freeze** | Yes, twice | The skeleton suite's comparison and `test_timing_master_clock.c`'s determinism pair are frozen tests requiring disclosed revision; the ADR names the first but not the second, and cites the wrong parent sentence. **Condition 4.** |

## 4. The safety-critical claims, verified against the code

**(a) Cross-instance whole-struct memcmp.** Verified. `test_machine_skeleton.c`
performs `memcmp(&a, &b, sizeof(a))` on two independently declared
`am_machine_t` in `test_init_is_deterministic` (line 34) and
`memcmp(&once, &twice, ...)` in `test_reset_is_idempotent` (line 60). Any
stored wiring pointer differs between instances at different addresses, so
the Gate 0 record's collision finding is real and structural. **Additional
finding the ADR misses:** `test_timing_master_clock.c` (R0325, frozen)
contains a third cross-instance machine compare —
`test_machine_stepping_is_deterministic`, `memcmp(&a, &b, sizeof(a))` after
1,000 lockstep steps (line 619). Its exact-CCK assertion is C7-declared
transitional; its **memcmp is a determinism assertion and is not covered by
that declaration**. Decision 8's inventory is therefore incomplete
(Condition 4b). The ~49 suites that snapshot a bench `am_memory_t`
(49 files measured) are unaffected exactly as claimed: a same-instance
snapshot copy holds the same pointer value.

**(b) The `const` measurement.** Verified: exactly 3 `const am_memory_t *`
signatures exist in `am_cpu.c` — `am_cpu_reset` (line 1603),
`resolve_conditional_branch` (52045), `resolve_dbcc` (54389). One label
imprecision, immaterial to the decision: `am_cpu_reset` is a public API
declared in `am_cpu.h`, not an "intermediate", so Alternative B1's true cost
would have included a public-header edit — which only strengthens B2's case.
B2's C-semantics claim is correct: const-qualification of the struct makes
the pointer member unassignable through that pointer but leaves the pointee
mutable, so the accessors can consult the bus without any signature change.

**(c) STOP.** Verified. `handle_stop` (line 52467) sets `sr`, advances `pc`
by 4, publishes X-C1, returns; its own comment states the halt half is
"inherently unobservable in this codebase's own current single-call
execution model". No `stopped` identifier exists anywhere in `am_cpu.h`.
Clause (i)'s stopped case genuinely requires the new CPU state R0353
introduces.

**(d) All rows publish.** Verified programmatically: `k_opcode_table` holds
exactly **1,164 rows**, and the gate column of **all 1,164 is `1u`** (zero
rows at `0u`). One historical note, in ADR-0015's favour: ADR-0013, ADR-0014
and R0326's frozen documents all say "1,165", but the table at R0326's own
freeze commit (`db3a337`) already held 1,164 rows, and the row set
(mask/match/handler) is **identical** between that commit and today (empty
diff). "1,165" was a documentation miscount from the start, not a lost row;
ADR-0015's 1,164 matches the code exactly. Recommendation 3 records this so
no future reader hunts for a phantom row.

**(e) Every published `n` is even.** Verified for the present: all **980**
`static const am_cpu_timing_cell_t` constants have even `n` (programmatic
scan, zero odd). The formula paths preserve parity structurally: `6+2n`/
`8+2n` (shifts), `38+2n` (MULU/MULS), and the MOVEM six-coefficient forms
all have even bases and even coefficients; exception-entry "+EA" additions
compose even with even (every Table 8-1 cell is even). The ADR's "the
implementation asserts this" is necessary but **not yet sufficient as
written**: it does not say where the assertion lives or what a failure does
in a build where `assert` compiles out — an odd `n` must never become a
silent floor in `n/2`. Condition 3 requires the defensive contract to be
stated.

**(f) The reset arithmetic — correct endpoint, underspecified path.**
Verified: `am_cpu_reset` performs exactly two `am_memory_read32` calls
(lines 1616/1620) = 4 word cycles; Table 8-14 RESET = 40(6/0) = 20 CCK; the
−2 read gap (6 documented, 4 performed) is S-1's handler-prefetch pair, the
same shape the campaign recorded across Table 8-14 (X-P15 is the correct
registration). Grants at hpos 0/2/4/6 → fetches complete at cck 8 → 12-CCK
remainder → **cck 20 = 40 clocks, exactly documented**. But the *path* to
that arithmetic is not derivable from Decision 4's text: `am_timing_tick`
(frozen, R0325) increments `cck` then carries, so after `am_timing_reset`
the machine reads cck 0/hpos 0 and the first tick lands on hpos 1. Under a
literal "Timing first, participants, then the CPU is tested" iteration, the
first *testable* slot is hpos 1 (odd) and the first grant is hpos 2 — reset
would end at **cck 22, not 20**. The Gate 0 record's arithmetic requires the
opposite convention: the pending access is tested at the CCK the machine
currently stands in (CCK 0's Timing/participant turns being supplied by the
reset order itself), each granted word cycle advancing the counter by
exactly 2 and each denial by exactly 1. Both readings satisfy the current
ADR text; they differ by one CCK at every boundary and every composed test
would encode whichever one Gate 3 happened to pick. This is precisely what
obligation (c) and §17.5 exist to prevent. **Condition 1.**

The worked X-C6 example is verified against the code: pre-fault
`MOVE.L (xxx).L,(xxx).L` trapped on its destination write = opcode (1) +
source extensions (2) + source read32 (2) + destination extensions (2) = 7
word cycles (the destination write's alignment check fires before any bus
cycle, per ADR-0011's wrappers); the Group 0 entry performs vector read32
(2) + pc write32 (2) + sr write16 (1) + ir write16 (1) + fault write32 (2) +
status write16 (1) = 9 (read from `am_cpu_raise_address_error`, lines
1689–1760, which publishes X-C2's 50(4/7) as `CONVENTION` exactly as
claimed). 7 + 9 = 16 word cycles = 64 clocks against a published 50; granted
32 CCK ≥ 25 CCK → remainder zero, total charged 64 clocks. The arithmetic,
the code, ADR-0014's Future Implications and the state file's H-8 row all
agree.

**(g) The 32-bit word order's transcription basis.** The two quoted UM
sentences are the correct normative anchors, and the engineering conclusion
(low address / high-order word first, one exception class carved out for
predecrement, trace-stream-only) is sound. But the *classification* claim —
"The word order is a transcription, not a convention" — overstates. What is
transcribed is layout ("the second word of that operand is located at
address n+2" is a statement about *addresses*; Figure 2-5's text gives the
big-endian organisation) plus the fact that Figure 2-6's numbers encode
access order — without the figure being legible, the access order itself is
an *inference* from the manual's ordinal ("second") aligned with the
figure's declared purpose. It is a strong, stated-reasoning inference from
transcribed text — the same class as F-13's structure-over-labels reading —
and this project's own precedent (RTR X-C5, MOVEM X-C3/X-C4: page image
first, even when measurement corroborates) demands the honest label and the
recorded cheap check. Materiality is genuinely low: totals, grants and all
present observable behaviour are order-independent until a second bus master
exists. The decision stands; the evidence label must be corrected and
Figure 2-6's page image recorded as an open (non-quarantining) check for
Francesco. **Condition 6.** Note also that ADR-0013 obligation (d) asked for
the page image specifically; settling by adjacent text with the extraction
limit disclosed is a legitimate discharge *provided* it is classified as
such, not as a transcription.

## 5. ADR-0015 against §7.5, and the non-supersession claim, decision by decision

Against §7.5's five elements: problem (complete — the obligation inventory
is the strongest opening any ADR in this series has had); alternatives
(genuine: A1/A2, B1, C1, D1, E1/E2 all carry real, named rejection reasons);
chosen solution (13 numbered decisions); consequences (file lists, bench
posture, foreclosure statement); future implications (five named hand-offs).
An ADR is required beyond doubt — ADR-0013 scheduled this one by name, and
"no new ADR" was never a live option. The obligation inventory maps
completely: (a)→D3, (b)→Alt B2 (must be anchored in the Decision section —
Condition 7), (c)→D4 (Condition 1), (d)→D2 (Condition 6), (e)→D6, (f)→D1/E3
(test assertion owed — Condition 8), (g)→D1, (h)→E3 (Condition 7), (i)→D9
(Condition 5); clauses (ii)/(iii)→D10/D5; H-3→D4; poll/H-6/H-7→D10
(H-7's named Figure 5-11 re-read is undocumented — Condition 9); STOP/
ADR-0012→D10/D11; D5/D6 confirmations→D13; H-8→D7; S-2→D12; split→D11.
**No obligation is dropped.**

The claim "implements ADR-0013 without superseding it" holds, decision by
decision:

- **D1–D4** operate inside Alternatives C's adopted direction (C3) and
  Decision 3's four principles; ADR-0013 itself says ADR-0015 "may refine it
  without superseding". The one contradiction found is the dropped `size`
  parameter versus ADR-0013 Decision 6's bus-cycle vocabulary "(time,
  address, direction, size…)" and the milestone design's own sketch
  (`am_bus_cpu_cycle(bus, address, is_write, size)`,
  `machine_timing_architecture.md` Sec 6). Byte-vs-word width is not
  recoverable from the address, and the §23.2 trace hook (UDS/LDS in any
  Visual68000-style vector) needs it. Either the parameter returns or the
  refinement of D6's promise is recorded explicitly with reasons.
  **Condition 2.**
- **D5** implements Decision 3(c)'s charging rule with the correct formula
  (remainder in CCK = `n/2 − 2·cpu_word_cycles`; parity waits correctly
  land *outside* the documented total, which is the disclosed H-3
  event-accuracy, not a defect). It relies on, but does not state, the
  invariant that makes it safe (Condition 3).
- **D6** honours obligation (e)'s three fixed points verbatim (time stays
  charged; CPU untouched; error state, not historical). Section 6.3.
- **D7 (X-C6)** is the resolution ADR-0013 3(c) demanded for the
  negative-remainder class: numbered, disclosed, test-asserted — the
  opposite of the silent clamp. Its "possible only for Group-0-consumed
  executions" claim is genuinely true today (verified: every Group 1/2
  entry's "+EA" composition includes the pre-trap work in the published
  value; only X-C2's flat 50 excludes pre-fault work by convention), but the
  implementation cannot distinguish the cases at the charge site, so the
  claim must be held up by a named, Gate-4-asserted invariant or the X-C6
  branch becomes a silent absorber for any future non-trapped divergence.
  **Condition 3.**
- **D8** refines a determinism *property statement* — but the sentence it
  cites does not exist where it says: ADR-0013's Consequences contain no
  machine-memcmp sentence. The actual parents are
  `machine_timing_architecture.md` Sec 10 ("two machines fed the same
  inputs are memcmp-identical after any number of steps") and the two
  frozen suites. Correct citation strengthens, not weakens, D8's case
  (a non-normative design sentence plus §11.2-disclosed test revisions).
  **Condition 4a.** Substance evaluated in Section 6.1.
- **D9** lands on the documented endpoint (Section 4(f)) and correctly keeps
  the CPU's exposure `NONE` after reset (R0326's decision untouched —
  verified in `am_cpu_reset`, line 1635). Two gaps: the bus's own
  bookkeeping is absent from the reset order, and the D1-alternative's
  justification cites a storage-contents problem that does not exist
  (`am_memory_reset` deliberately preserves `data[]`, with a historical
  comment — verified). The operative defect of the current order is the
  clock alone: cpu-first would charge fetches onto a clock that
  timing-reset then zeroes. The recorded reason must be the true one
  (§7.2). **Condition 5.**
- **D10/D11** honour ADR-0012's "both halves together" to the letter: the
  stopped state and the boundary poll land in the *same* Release (R0353),
  and R0352 contains neither half (vacuous poll slot, STOP unchanged,
  disclosed as interim). This is exactly the split ADR-0013's Future
  Implications instructed the Gate 0 to weigh (IR F-10), taken with cause.
  ADR-0012's full checklist is covered: pending mechanism
  (`am_chipset_ipl`), poll honouring `out_taken`, level-7 history placed on
  the sampler's side (the choice ADR-0012 explicitly declined to
  pre-commit), STOP exit, priority arbitration (Table 6-3) at the first
  moment two exceptions can be pending. X-C7 charges Table 8-14's 44(5/3)
  as printed with the four-clock-acknowledge footnote disclosed — the
  correct §6.4 posture given the Gate 0 record's finding that Appendix B's
  timing lives in figures the text extraction cannot carry; H-6 stays open
  with the E-clock model deferred to the milestone that must build one for
  the CIAs regardless. ADR-0014's "publishes nothing until H-6 is resolved
  at the bus-wiring Release" is discharged the way this project discharges
  source silence: consultation performed and recorded, numbered convention
  registered, hypothesis kept open. Verified against `am_cpu.h` line 18302
  (the no-publish note D10 will retire) and ADR-0014 Decision 2.
- **D12** — Section 6.4. **D13** — correct, incomplete by one structural
  check (Condition 8).

ADR-0005's boundary survives untouched: the CPU still calls Memory directly;
Memory delegates timing. ADR-0005's own warning — "this direct-call pattern
must not be copied to any other subsystem pair without its own ADR review" —
is satisfied: every new pair (Memory→Bus, Bus→Timing, Bus→Chipset,
Machine→all) is decided here, in the ADR under review.

## 6. The four flagged decisions

### 6.1 Decision 8 — wiring is identity, not state

Refining the property without superseding ADR-0013 is legitimate: the
memcmp-identical promise is not an ADR-0013 Decision or Consequence (it
lives in the non-normative milestone design, Sec 10), and the collision is
intrinsic to the attachment direction ADR-0013 itself adopted (C3) — with
frozen accessor signatures, Memory can only find the bus through a stored
pointer; indices or offset tricks would be obscurantism (§7.2), and
re-plumbing parameters is C1's rejected campaign. The refined property —
state equality excluding wiring, wiring set once at init — preserves
everything the determinism guarantee (§4.4) actually protects: two machines
fed the same inputs evolve through identical *state* trajectories; the
excluded pointers are topology, necessarily address-distinct, and
informationally equivalent between correctly wired instances. It is a real
preservation, **provided the exclusion's own premise is tested rather than
assumed**: the helper must also assert, per instance, that the wiring
points at that machine's own subsystems and that the pointer values are
bit-identical before and after init/reset/step sequences ("set once and
never change" as a checked fact). With that, the refinement is *stronger*
than the old comparison, which never verified topology at all. Condition 4c.

### 6.2 Decision 3 versus §15.7 — the storage sextet's triple role

Clean, not hidden validation. The test is §15.7's own sentence: "validation
mechanisms must not become part of the machine model" — a mechanism that
exists *for* tests. The storage path exists for the machine model itself:
DMA participants whose slot the arbiter has already granted must transfer
without re-entering arbitration (that is also what breaks the E3 call
cycle), and ADR-0013's Accepted text already mandated the path's existence
for exactly these users, naming §15.7 (merged Gate 2 condition 6). Test
seeding and observation are additional users of an already-necessary
surface — and routing *observation* through the storage path is what keeps
§15.7's "observation must not modify execution behavior" true once the
timed path advances the clock. The residual risk is directional: nothing
structural stops future CPU code from calling `am_memory_storage_*` and
dodging the clock. Decision 13 schedules the participants-cannot-reach-CPU
trace but not this mirror-image check; it is one grep-shaped structural
assertion. Condition 8.

### 6.3 Decision 6 — no poisoned flag on step failure

The deterministic-retry argument holds. A handler failure in the composed
machine is a model-level error (out-of-range in the interim store, a
construction defect), not a historical event; the failure statuses are pure
functions of the same inputs, so a retry fails identically and two machines
fed the same call sequence still evolve identically — determinism is
call-sequence-relative and fully preserved. The caller is informed through
the status return, which *is* the machine-visible signal; a poisoned flag
would add an owner, a reset story and a new observable for a state the
model defines as non-historical, buying nothing the status does not already
give (§6.5). Time already charged staying charged is the only honest
option — participants have ticked; unwinding them would fabricate a
timeline. The contract's location (`am_machine.h`) is right. Two small
sharpenings belong with it: state that accessor validation completes before
the first bus cycle (a *rejected* access advances no time and can never
half-transfer — today's storage-untouched-on-failure shape extended
verbatim), folded into Condition 7; and note that the next step's
zero-of-`cpu_word_cycles` (D5) is what makes a failed step's partial count
harmless, which the ADR already implies.

### 6.4 Decision 12 — no TAS lock primitive

Correct application of §6.4, not an accuracy gap that blocks. With one bus
master, a lock has no observable semantics — there is nothing to lock
against, so any flag would be dead state encoding a guess about arbitration
semantics (F-6 says the RMW cycle "will not fit into a DMA memory access
slot" — an *exclusion*, whose enforcement shape is arbiter-side and is
Custom Chipset research, not a Memory-side flag). S-2 remains registered;
the trigger transfer (bus-wiring Release → Custom Chipset arbiter work) is
a decision this ADR was explicitly assigned ("whether a locked-bus-cycle
primitive is introduced" — Gate 0 inventory) and makes with recorded
reasons. The state file's S-2 row must be updated on acceptance so the
obligation's new owner is registered where the old one was (ordinary
acceptance housekeeping, noted for completeness).

## 7. Ledger, split, and backward check

**Numbering:** X-C6, X-C7, X-P15 are the correct next identifiers (ledger
verified in the state file: X-C1…X-C5, X-P1…X-P14, S-1…S-4 all assigned;
the Consequences' post-R0353 ledger statement is consistent). X-C6 is
correctly a convention (a charging rule), X-P15 correctly a Class P entry
(the S-1 fetch-ahead −2 shape on Table 8-14's RESET row), X-C7 correctly a
convention (a printed value adopted against a disclosed footnote caveat).

**The two-Release split** stands: R0352 is one concept (the timed bus path
and the executing step it exists to serve), R0353 is one concept (the
interrupt boundary: poll + entry + STOP exit + priority — ADR-0012's
indivisible pair). Roadmap §10's one-concept rule and ADR-0013's own
split-weighing instruction are both satisfied. R0353 correctly owns every
piece of new CPU state (`stopped`) and every `am_cpu.h` edit, keeping
R0352's am_cpu.h zero-diff claim clean — modulo the `am_chipset_tick`
file-list omission (Condition 10).

**Nothing sends this backward.** Gate 0's scope is the smallest slice that
discharges the obligation inventory, inside Roadmap §9's milestone boundary;
the evidence base is honest about what it could not read (Appendix B and
Figure 2-6 as figures) and found three genuine code-level facts this design
correctly bends around. Gate 1's Release Document accurately describes the
deliverables. Every condition below is a textual/spec-level change to
ADR-0015 or the Gate 0 record, dischargeable before or alongside Francesco's
approval; none re-opens scope, none changes a decision's substance, none
requires re-running Gate 0 or Gate 1.

## 8. Gate 3 model for R0352 — the decision this review must record

Per `CLAUDE.md`'s scope boundary, the design-phase override does not reach
Gate 3, and whether a Machine Timing Release's Gate 3 needs more than the
policy default is this review's to decide explicitly. **Recommendation:
Gate 3 on Opus via `gate-new-mechanism-implementation`** — R0352 is an
escalated singleton (genuinely new architecture), so Gate Model Policy rule
13 applies as written; no evidence-based ground exists for a pre-emptive
Fable Gate 3 (rule 14 forbids exactly that), and with Conditions 1–10
applied the design leaves Gate 3 no architectural discretion — the
off-by-one class of question that would have tempted an escalation is
closed on paper instead. Gate 4 on Sonnet with rule 13's finding-level
Fable path (`gate-deep-investigation`) available; Gate 5 Sonnet. R0353 is a
separate Release: its own Gate 0 makes its own rule-13 finding (expected:
escalated singleton — new CPU state), under the ordinary policy, since the
design-phase pin will have been removed by then; its Gate 2 may be scoped
as confirmatory against ADR-0015 Decision 10, but that is its Gate 0's call.
Record the R0352 decision in the Release Document alongside Francesco's
approval.

## 9. Verdict

**PASS WITH CONDITIONS** — recommended to Francesco for approval; this
review does not itself pass the Gate. Ten conditions, all textual, none
touching the substance of a decision:

**Condition 1 (Decision 4 — the counter convention that makes obligation
(c) complete).** Add to Decision 4 the boundary semantics that Decision 9's
arithmetic presupposes, in this content (wording free): *the eligibility
test evaluates the counters as they stand (the CCK about to be consumed);
consuming a CCK is one `am_timing_tick` plus the participants' turn; a
granted word cycle consumes exactly 2 CCK, a denial exactly 1; after
`am_machine_reset`'s subsystem order has run, the machine stands in CCK 0
with that CCK's Timing and participant turns already supplied by the reset
order itself, so the first fetch may be granted at hpos 0.* Declare
Decision 9's worked example (grants at hpos 0/2/4/6; fetches complete at
cck 8; reset ends at cck == 20) **normative**, so the tick-first reading
that ends at cck 22 is textually excluded.

**Condition 2 (Decision 1 — the bus-cycle width).** Either add the transfer
width to the signature (`am_bus_cpu_cycle(bus, address, is_write, width)`,
byte/word), carried-and-ignored today exactly as `address`/`is_write`
already are; or add to Decision 1 an explicit, reasoned refinement note
downgrading ADR-0013 Decision 6's "size" from the bus-cycle vocabulary and
accepting the future one-function/six-call-site signature change when the
trace hook arrives. The first option is recommended: it is the ADR's own
carried-for-the-trace-hook logic applied consistently, and byte-vs-word is
not recoverable from the address.

**Condition 3 (Decision 5/7 — the charging engine's defensive contract).**
State in Decision 5: (i) the behavior when `last_instruction_timing.kind`
is `NONE` or `UNAVAILABLE` at the charge point — a refuse-to-charge error
status, never a zero-charge pass-through (this is ADR-0014's Future
Implications' named obligation, owed even though the completed rollout
makes the case unreachable today); (ii) where the evenness assertion lives
and that an odd `n` produces an error status (or is excluded by a
Gate-4-time exhaustive check), never a silent floor in `n/2`; (iii) the
invariant that gates X-C6 — for every published cell `4·(r+w) ≤ n`, and the
model's real word cycles never exceed the published `r+w` except for the
pre-fault cycles of a Group-0-consumed execution — asserted at R0352's
Gate 4 (constant scan plus the existing access-count harness), so the
zero-remainder branch can never silently absorb a non-trapped divergence.

**Condition 4 (Decision 8 — citation, inventory, strengthening).**
(a) Replace "refines a *Consequence* sentence of ADR-0013" with the true
parents: `machine_timing_architecture.md` Sec 10's memcmp-identical
sentence (non-normative) and the frozen suites, revised under §11.2/§24.2
with the Gate 0 record's collision finding as the disclosed cause; fix the
matching Consequences claim ("the revision R0325's Consequences already
forewarned" — what R0325 forewarned was the exact-CCK revision, not this
helper). (b) Extend the inventory to `test_timing_master_clock.c`'s
`test_machine_stepping_is_deterministic` (cross-instance machine memcmp,
line 619), the second site needing the state-equality comparison.
(c) Require the helper (or the revised suites) to also assert wiring
topology and constancy per instance: pointers non-NULL after init,
referencing the same machine's own subsystems, bit-identical across
reset/step — so the exclusion rests on a checked fact.

**Condition 5 (Decision 9 — reset completeness and the true reason).**
(a) Add the bus's own bookkeeping to the reset order (`cpu_word_cycles`
zeroed before `am_cpu_reset`'s fetches — the 12-CCK remainder computation
depends on it). (b) State that wiring survives reset: `am_memory_reset`
preserves the attachment and `am_machine_reset` never re-wires, asserted by
test. (c) Correct Alternative D1's justification (and the Gate 0 record's
Sec 2.1 phrasing): `am_memory_reset` deliberately preserves contents, so
"the CPU would keep reading its vectors from pre-reset storage" is not the
defect; the operative defect of cpu-first order is charging timed fetches
onto a clock that is reset immediately after. The recorded reason must be
the real one (§7.2).

**Condition 6 (Decision 2 — the word order's evidence class).** Replace
"The word order is a transcription, not a convention" with an honest
classification: layout is transcription; the access order is settled by the
manual's normative text read together (the ordinal "second word" plus the
figure's declared purpose, "order of accessing") — a stated-reasoning
inference from transcribed text, per the F-13 discipline. Record Figure
2-6's page image in the milestone state file's open-checks list as a cheap
confirming check available to Francesco, explicitly non-quarantining (no
published data and no grant depends on it); keep the predecrement carve-out.

**Condition 7 (Decision section completeness — obligations (b) and (h)).**
Anchor the Alternatives' normative content in the Decision list: one
sentence in Decision 2 adopting B2's contract verbatim ("`const
am_memory_t *` promises the storage is not modified; it has never promised
that machine time stands still" — stated in `am_memory.h`); one sentence in
Decision 1 or 3 adopting E3's structural rules (am_bus.h forward-declares
only; the storage path never consults the bus; all wiring in
`am_machine_init` only). Add the accessor-atomicity sentence: all
validation completes before an access's first bus cycle, so a rejected
access advances no machine time and a partial transfer is impossible by
construction.

**Condition 8 (Decision 13 — the two missing structural checks).** Add to
R0352's Gate obligations: (i) `am_cpu.c` contains zero calls to the storage
sextet — the timed-path guarantee's second half, mirror of the
participants-cannot-reach-CPU trace; (ii) obligation (f)'s explicit test:
a composed machine's bus is attached from `am_machine_init` onward,
asserted (e.g., a stepped instruction's fetch demonstrably consumes grant
slots), so the no-bus posture exists only on the bench.

**Condition 9 (H-7's named consultation).** Add one sentence to the Gate 0
record Sec 3 (or ADR Decision 10): Figure 5-11 was within the consulted
extraction but is a waveform figure illegible in text form (the same limit
disclosed for Appendix B); H-7's boundary-sampling convention stands
unchanged and remains open. The hypothesis register names "Figure 5-11
re-read at the bus-wiring Release"; the re-read must be discharged by
disclosure, not skipped silently.

**Condition 10 (Consequences file list).** Decision 4 introduces
`am_chipset_tick` in R0352 ("introduced now so the order is structural
code"), but the Consequences list `am_chipset.h/.c` under R0353 only. Add
them to R0352's modified-files list (the zero-diff claim correctly remains
`am_cpu.h`-only).

**Recommendations (Francesco's discretion, non-blocking):** (R1) document in
`am_machine.h` the step's posture on an initialized-but-never-reset
composed machine (deterministic execution from the init-state CPU;
historical operation begins at `am_machine_reset`) — clause (i)'s
"not yet driven" case otherwise retires silently at R0352. (R2) Note in the
ADR's Future Implications that the exception entry's internal cycle order
(vector read before pushes in this model; hardware pushes first) is
placement, within H-2's event-accuracy class, for the trace track — same
family as the predecrement note already present. (R3) One line in the
milestone state file recording that the dispatch table has held 1,164 rows
since at least R0326's freeze and that the frozen "1,165" was a
documentation miscount (frozen documents stay unedited, §11.2). (R4) At
acceptance, update the state file's registers: S-2's trigger transfer
(Decision 12), the H-6/H-7 rows' new status, the X-C6/X-C7/X-P15
reservations, and the ADR-0004/0005 gap-registry entry's closure.

With Francesco's approval and the ten conditions applied, ADR-0015 should
move to Accepted, the design-phase pin removed per `CLAUDE.md`'s closure
step, and R0352 proceed to Gate 3 on Opus via
`gate-new-mechanism-implementation` (Section 8).

---

Key file paths for the record:

- `releases/R0352_Machine_Timing_Timed_Bus_Path/docs/gate0_bus_path_design_record.md`
- `docs/adr/0015-timed-bus-path.md` (Proposed; Conditions 1–8, 10 apply here)
- `releases/R0352_Machine_Timing_Timed_Bus_Path/R0352_Machine_Timing_Timed_Bus_Path.md`
- `docs/adr/0013-cck-master-clock-and-machine-step.md`, `docs/adr/0014-cpu-instruction-timing-exposure.md` (parents, unmodified)
- `releases/R0325_Machine_Timing_Master_Clock/docs/machine_timing_architecture.md` (Sec 6 sketch, Sec 10 determinism sentence — Conditions 2 and 4)
- `tests/machine/test_machine_skeleton.c`, `tests/machine/test_timing_master_clock.c` (the three cross-instance comparisons — Condition 4)
- `src/machine/am_cpu.c`, `src/machine/am_memory.c`, `src/machine/am_timing.c`, `src/machine/am_machine.c` (verification evidence, Section 4)
- `MACHINE_TIMING_MILESTONE_STATE.md` (ledger and registers — Condition 6, Recommendations 3–4)
