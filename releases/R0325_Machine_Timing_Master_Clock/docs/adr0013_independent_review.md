# ADR-0013 — Independent Architecture Review (Francesco's specification)

Produced by the `gate-architecture-review` subagent invoked with the explicit
`model: fable` override, blind to the two Gate 2 passes until its own verdict
was frozen (see its own independence note). Saved verbatim by the orchestrating
session; only this preamble was added.

---

# ADR-0013 — Independent Architecture Review (Gate 2, Machine Timing design phase)

**Release:** R0325_Machine_Timing_Master_Clock
**Subject:** `docs/adr/0013-cck-master-clock-and-machine-step.md` (Status: Proposed)
**Reviewer model:** Fable 5 (`claude-fable-5`), invoked with the explicit `model: fable`
override required by `CLAUDE.md` ("Machine Timing milestone — design-phase model
override"). No fallback to Opus occurred; no silent substitution (Gate Model Policy
rule 14). Effort level: the user's `~/.claude/settings.json` forces `effortLevel: max`
globally; this subagent cannot introspect its own effort setting and relies on that
documented configuration, disclosed here rather than assumed silently (Manifest §7.2).
**Independence:** the two earlier Gate 2 passes on disk were not opened before
Sections 1–12 and the Final Answer below were written and frozen (scratchpad copy,
SHA-256 `017d98be…7eb22`). The reconciliation appendix was added afterwards and did not
alter the verdict.
**Authority:** this review proposes and analyses. It does not approve the release past
Gate 2; final approval rests with Francesco (Manifest, Preface "Human and AI
Collaboration"; Roadmap §3).
**Date:** 2026-08-22

Documents read in full before writing: Manifest v1.3 (Parts II–V, with §4.1–4.6, §6.3–6.5,
§7.2–7.5, §14.2–14.4, §15.5–15.7, §16.2–16.4, §17.1–17.7, §18.1–18.5, §20.1–20.4, §28.5,
§31.4 re-read); Roadmap v1.3 (§6, §9, §10, §12); `CLAUDE.md`;
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`; ADR-0003/0004/0005/0006/0011/0012/0013;
`CPU_MILESTONE_STATE.md` (opening, Known Architectural Gaps Registry, closing state);
`MACHINE_TIMING_MILESTONE_STATE.md` (as context only); the R0325 Release Document; the
Research record (F-1…F-13, H-1…H-5); `machine_timing_architecture.md`; the three R0325
specifications; and the code listed in the request. Verified directly against the
repository: `k_opcode_table[]` has exactly **1,165** rows; `am_cpu.c` contains **1,273**
direct `am_memory_read8/16/32` / `write8/16/32` call sites (269/630/180 reads,
185/5/4 writes; the architecture document's 1,292 counts token mentions including
comments — the difference is immaterial and ADR-0013's "≈1,300" is fair); ADR-0011's
four `data_*` wrappers have 897 call sites; `am_memory.c` includes only `am_memory.h`;
the only file-scope static in `am_cpu.c` is the `const` dispatch table; the only
function-pointer type outside the HAL is `am_cpu_opcode_handler_t`;
`src/hal/rpi4/main.c` has no connection to the machine. Primary-source passages cited
below were read from the M68000 User's Manual text the Research record itself used
(Sections 3.7, 5, 6, 8), not from recollection.

---

## 1. Executive Verdict

**APPROVE WITH REQUIRED CHANGES.**

ADR-0013 is architecturally sound in its three load-bearing choices — a monotonic
integer CCK counter owned by `am_timing_t` as the sole clock; execution model A3
(atomic handlers, every CPU bus cycle timed through the Memory access path, chipset
caught up one CCK at a time); and `am_machine_step` as a CPU-quiescence boundary rather
than either "one CCK always" or "one instruction always". It stays inside the Machine
Timing milestone, respects every ownership boundary the Manifest names, introduces no
host-time or HAL dependency, keeps the 1,165 validated handlers untouched, and is honest
about where the primary sources stop (H-2). Nothing in it requires redesign, and nothing
in it changes R0325's own specification or scope.

It is not yet ready to become the milestone's permanent contract as written, for reasons
that are all wording-level but not stylistic: (a) its unit of "bus cycle" is the C-API
call, whereas the 68000's is the 16-bit word transfer, so a 32-bit access is two
separately granted cycles — the equivalence claim and R0326's counting rule both depend
on saying so; (b) the grant/advance ordering is stated in a way that can be read as
computing the grant before the chipset has been advanced to the candidate CCK, which
would silently ignore chipset state changes during the wait; (c) the idle clause of
`am_machine_step` is conditioned on a phrase ("not executing an instruction") that the
architecture document expands into a state the 68000 does not have, and the "exactly one
CCK" clause does not survive an interrupt taken out of STOP; (d) the end-of-instruction
charging rule is stated as "documented bus-idle clocks", which is not what the
architecture document (correctly) specifies and which fails for at least one documented
instruction (STOP, 4(0/0)); (e) the cycle-accuracy claim for "everything at instruction
boundaries" overreaches on interrupt entry, because Table 8-14's 44(5/3) rests on an
explicit four-clock IACK assumption that does not hold for an autovectored (VPA,
E-synchronised) acknowledge — a fact in the same User's Manual the Research record
used; (f) the Memory-side timed path (C3) needs one sentence distinguishing CPU bus-cycle
accesses from untimed storage accesses, or observation tooling and DMA participants
will advance the clock; (g) Decisions 5 and 6 are closures whose structural premise
("the bus path carries only `(cck, address, direction, size)`") does not exist in code
yet and can only be confirmed at R0327.

Each of these is a sentence or a paragraph in ADR-0013 (and two in the architecture
document). None touches `specs/master_clock_semantics.md`, the acceptance tests, or
R0325's zero-diff list.

---

## 2. Critical Findings

| ID | Severity | Finding | Evidence | Required action |
|---|---|---|---|---|
| **F-01** | HIGH | ADR-0013 equates "a Memory access" with "a timed bus cycle". The 68000 has a 16-bit data bus; a long-word operand is two word transfers, each a separate bus cycle that can be separately granted, separately waited, and separately interleaved with DMA. `am_memory_read32`/`write32` are single calls. | User's Manual §2.4: "If a long-word operand is located at address n (n even), then the second word of that operand is located at address n+2"; Figure 2-6 "the numbers indicate the order of accessing the data"; Section 8 counts `MOVE.L Dn,(An)` as 12(1/2) — two write cycles for one `write32` call. 4-clock cycle = 2 CCK (F-1, F-9). | State in Decision 3: the timed unit is the 16-bit bus cycle; a 32-bit access is two bus cycles, each obtaining its own grant, in the access order Figure 2-6 gives (to be transcribed from the page image at R0327 — the text extraction does not carry the figure's numbering); byte accesses are one cycle each. R0326's "accesses actually made" counts bus cycles, not API calls. Rule for ADR-0014 to formalise. |
| **F-02** | HIGH | Grant/advance ordering ambiguity. Decision 3 and architecture §6 say the bus "obtains a grant CCK from the arbiter, advances the machine clock to it one CCK at a time … then performs the access". Read literally, the grant is computed from chipset state at the CPU's current CCK and then the clock is advanced — so a Copper `DMACON` write, a blitter start, or a display-DMA slot boundary occurring during the wait would not affect the grant. That is a hidden ordering ambiguity between CPU, Agnus and future participants (Manifest §16.4, §17.5). | ADR-0013 Decision 3 and Alternatives A3; `machine_timing_architecture.md` §6 steps (1)–(3). F-6: slot availability is dynamic ("If a device does not request one of its allocated time slots, the slot is open"). | Reword the principle: the bus advances one CCK at a time; at each CCK, Timing ticks first, then every clocked participant in historical priority order (F-6: fixed DMA channels, Copper, blitter, 68000 last), and the CPU's access is granted at the first CCK at which, after that CCK's participants have run, the slot is free and CPU-eligible. "Grant" is a per-CCK decision evaluated at that CCK, never a prediction. Detail belongs to ADR-0014; the principle must be in ADR-0013 because it is what makes A3 equivalent to A1. |
| **F-03** | HIGH | The idle clause of `am_machine_step` ("exactly one CCK when the CPU is not executing an instruction") is not tied to a machine state. The architecture document (§5) lists "simply between two instructions with nothing to do" as an idle case — the 68000 has no such state: its processing states are normal (including the stopped state), exception, and halted. Also, "exactly one CCK" cannot hold when the boundary poll of a stopped CPU takes an interrupt (exception entry has a documented duration). | User's Manual §6: "A special case of the normal state is the stopped state, resulting from execution of a STOP instruction. In this state, no further memory references are made"; halted state "in the case of a double bus fault condition"; §6.3.2 pending interrupts detected between instructions. | Replace the definition with the wording in Section 4 below: idle clause conditioned on (i) the CPU not being driven by the step (R0325–R0326 only), (ii) the stopped state, (iii) the halted state; strike "between two instructions with nothing to do" from the architecture document; state that an exception entry taken at a boundary (including out of STOP) is CPU activity with its documented duration and belongs to the step in which it is taken. |
| **F-04** | MEDIUM | Charging rule stated inconsistently. ADR-0013 says "the instruction's documented bus-idle clocks are charged at its end" (= n − 4(r+w)); the architecture document §7 says the remainder is n − 4·(accesses actually made). Only the latter keeps the total exact when the handler's access count differs from the documented r+w — which it does for every flow-control instruction (architecture §7 admits `Bcc` taken 10(2/0) vs one fetch) and for STOP, documented as 4(0/0) while the handler performs two reads (opcode, immediate): the remainder would be negative. Separately, DIVS/DIVU are tabulated as maxima only ("less than 10% difference"), so "instruction totals are cycle-accurate per the tables" is overstated for them. | F-10 tables (STOP 4(0/0); DIVS 158(1/0)+*, DIVU 140(1/0)+* "* indicates maximum"); `handle_stop` reads opcode and immediate; architecture §7 states both the equality test and the Bcc exception. | Decision 3 must state the rule as: *the total machine time charged for an instruction is exactly its documented n (in CCK: n/2); bus cycles are charged when they occur; the remainder is charged at instruction end; a negative remainder is a CPU-data defect for R0326 to resolve per form (not silently clamped).* Qualify the accuracy claim: cycle-accurate where the tables give an exact value; where they give a maximum, the convention (maximum) is a recorded hypothesis. R0326's "actual == documented" test must carry a disclosed per-form exception list, not a universal assertion. |
| **F-05** | MEDIUM | Interrupt entry cost claimed cycle-accurate "at instruction boundaries" from Table 8-14's Interrupt 44(5/3). The table's own footnote says "The interrupt acknowledge cycle is assumed to take four clock periods." On the Amiga the acknowledge is autovectored, i.e. terminated by VPA, and a VPA-terminated cycle is synchronised to the E clock, whose period is 10 CPU clocks and whose phase at power-on is undefined. The Research record did not consult Appendix B (autovector timing). A second, related gap: Figure 5-11 shows IPL2–IPL0 *sampled* during the last bus cycle of the instruction and "valid internally" later — the sample point is not "the level at the instruction's final CCK". | User's Manual §5 (interrupt acknowledge: "the interrupting device asserts VPA instead of DTACK"); §3.7: "A single period of clock E consists of 10 MC68000 clock periods … generated by an internal ring counter that may come up in any state. (At power-on, it is impossible to guarantee phase relationship of E to CLK.)"; VPA: "data transfer should be synchronized with the E signal … also indicates that the processor should use automatic vectoring"; Figure 5-11 labels. | In Decision 3, restrict the cycle-accurate claim to instruction totals and to boundary *placement* of events; classify interrupt-entry duration as event-accurate pending Appendix B, and add two hypotheses to the register for ADR-0014 to carry: H-6 (autovector IACK duration and E-clock phase convention — a genuine hardware non-determinism the model must fix by a documented convention) and H-7 (IPL sample point relative to the instruction's last bus cycle). Neither affects R0325. |
| **F-06** | MEDIUM | C3 hooks timing into *every* `am_memory_read*`/`write*`. Today the CPU is the only caller in `src/`, but: (i) DMA participants in the Custom Chipset milestone will read/write Memory from *inside* the catch-up loop, with a slot already granted — routing them through the timed path is re-entrant and double-times them; (ii) test seeding of a composed machine's memory (needed from R0327) would advance the clock; (iii) a debugger or trace reader using the public accessor would advance the clock, violating Manifest §15.7 ("observation must not modify execution behavior"). Memory cannot tell callers apart — which is exactly why ADR-0011 kept CPU concepts out of Memory. There is also a module dependency cycle to name (Memory → Bus → Chipset → Memory). | ADR-0013 Alternatives C3; `am_memory.h` (no caller identity); Manifest §15.7; ADR-0005/0011 reasoning. | Add one sentence to C3: the attachment times *CPU bus-cycle* accesses only; an untimed storage path exists (and is the path for DMA participants, seeding and observation). Whether that is a separate entry point or a caller-supplied discriminator is ADR-0014's decision; that the distinction exists is ADR-0013's. |
| **F-07** | MEDIUM | Decisions 5 and 6 are worded as final closures ("closed", "stands", "not needed"), but their premise — "the bus path carries `(cck, address, direction, size)` only; no participant receives CPU state" — describes code that does not exist until R0327. A closure argued from a design is a design-level closure. Two reopen conditions are also missing: a bus-originated exception (Bus Error) would be the one path by which a machine participant touches CPU state mid-instruction; and ADR-0011's pushed-PC convention for Group 0 frames is the one *software-visible* exposure of the internal PC and remains a disclosed deviation that Decision 5's "pc is the architectural PC at every machine-observable boundary" should not be read as covering. | ADR-0012 "Revisit trigger for the intermediate-state guarantee" (names the bus model explicitly as the trigger requiring re-examination *before it ships*); ADR-0011 Decision (pushed pc = instruction's own address; hardware pushes "in the vicinity"); `handle_trap` temporarily sets `cpu->pc` before the frame push. | Reword both decisions as *closed at design level; structural confirmation owed at R0327 against the implemented bus path* (ADR-0014 must verify: no participant reachable from the catch-up loop has a path to `am_cpu_t`; ADR-0012's mask-update invariant still holds). Add the two reopen conditions. Update the milestone state file's registry wording to match (documentation only). |
| F-08 | LOW | "Observable timeline equal to A1 for everything the sources define" is slightly too strong as phrased: A1 would itself need H-2 data, and a prefetch queue — if ever modelled — adds CPU state and changes access order, not only "data". | ADR-0013 A3 and Consequences ("per-instruction schedule data inside the CPU"). | Use the qualified wording in Section 3. |
| F-09 | LOW | Initial clock state at reset is defined for `am_timing_t` (CCK 0 = line 0, frame 0) but not for the composed machine: `am_machine_reset` resets `cpu` (which performs two long reads) *before* `timing`; once those reads are timed bus cycles they would tick a pre-reset clock and chipset. RESET 40(6/0) is documented. | `am_machine.c` reset order; Table 8-14 RESET**. | ADR-0014 item: define whether the reset sequence's bus cycles are timed, the subsystem reset order, and the CPU's initial slot phase (H-3). Not an R0325 change. |
| F-10 | LOW | R0327 as planned bundles the timed bus path, CPU wiring, the executing clause, the interrupt boundary poll and the STOP state — more than Roadmap §10's "exactly one new architectural concept". | Architecture §12; ADR-0013 Future Implications. | R0327's own Gate 0 should consider splitting STOP state + poll semantics into R0328 (ADR-0012's "both halves together" constrains STOP-exit and polling to arrive together, not that they arrive with the bus). Not an ADR-0013 defect. |
| F-11 | LOW | The reason the "no prefetch queue" convention matters is not only timing: the tables themselves evidence fetch-ahead (Bcc taken 10(2/0) with one opcode word; Table 8-14 "fetch of the first instruction of the handler"), and fetch-ahead has a *functional* consequence for code that modifies the words immediately following the executing instruction. The sources consulted do not describe the MC68000's queue (the only prefetch text in the extract concerns the MC68010). | F-10; User's Manual §6 (MC68010 prefetch note). | Record as an open question (H-8) with a verification trigger (Historical Validation failure attributable to stale-fetch semantics, or the bus-trace track), so that Decision 5's "reopen only if a prefetch queue is ever modelled" has a trigger that can actually fire. Optional for Gate 2. |

No finding is a BLOCKER. None requires R0325's specification, tests or scope to change.

---

## 3. A3 Architecture Assessment

**Viability.** A3 is viable and is the correct choice under the Manifest's priority
order. The argument rests on one structural fact the Research record established from
the AHRM: the 68000 never loses bus mastership on the Amiga — "The Amiga chips access
Chip memory directly via DMA, rather than utilizing traditional bus arbitration
mechanisms" (F-6) — and experiences contention purely as DTACK being withheld, i.e.
wait states (F-9). Therefore the *only* way machine time enters an instruction is
through the duration of its bus cycles. An atomic handler whose every bus cycle
synchronises with the clock before proceeding reproduces exactly the observable
consequences of a resumable CPU, provided (a) the clock is advanced one CCK at a time
with every participant seeing every CCK (the ADR says so), (b) the grant is decided at
the candidate CCK after that CCK's participants have run (F-02 — the ADR must say so),
and (c) the unit is the 16-bit bus cycle (F-01 — the ADR must say so).

**Can atomic handlers coexist with a CCK-master clock?** Yes. The handler's C control
flow is not machine time; only its bus cycles and its end-of-instruction remainder are.
Because the CPU's registers are architecturally meaningful only at instruction
boundaries, no participant needs to see them mid-instruction, and under A3 none can
(the bus path carries no CPU state — to be enforced by ADR-0014). The one class of
chipset→CPU influence other than wait states is the IPL level, which the User's Manual
defines as sampled and acted upon between instructions (§6.3.2) — exactly where A3 polls.

**Does every historically observable event occur at the correct machine time?** For
everything the sources define, yes:
- CPU reads/writes of chipset registers land at the CCK of the bus cycle that carries
  them (this is precisely what A2 got wrong and A3 fixes).
- A DMA fetch between the two word cycles of a long write sees the half-written operand,
  as on hardware — A3 handles this *only* if F-01 is adopted.
- Instruction totals, and hence beam position at every boundary and interrupt latency
  measured in instructions, are exact per Section 8.
- "Missed cycles" (F-6) emerge naturally: an odd number of internal CCK flips the phase
  of the next bus cycle relative to the even slot (H-3).
- Blitter-nasty and >4-plane display stealing are wait states of the right length, once
  the arbiter has the slot-class table (Custom Chipset).

**What A3 does not give, and why that is acceptable.** Intra-instruction placement of
bus cycles and idle clocks (H-2) is not in the sources; under A3 it is a convention
(handler order, earliest grant, remainder at the end). A1 would need the same missing
data. The ADR's accuracy classification (totals cycle-accurate, placement event-accurate)
is the right way to state this. Two further things A3 does not give are *also* not in
the sources consulted and must be carried as hypotheses rather than claims: the
autovectored IACK duration (F-05) and the IPL sample point (F-05).

**Is any known Amiga behaviour already fatal to A3?** No. Every mechanism examined —
DMA stealing, chipset register access timing, interrupts, memory contention by region
(F-8), beam-sensitive reads, Copper/CPU register races, blitter memory writes
interleaved with CPU cycles, TAS (disclosed as unrepresentable in a slot, F-6) — is
either a bus-cycle duration or a boundary event, both of which A3 represents. The
E-clock-synchronised peripheral cycle (CIA accesses, IACK) is expressible as a grant at
an E-aligned CCK because E = 10 CPU clocks = 5 CCK, an integer; its phase convention is
a hypothesis for the release that needs it.

**Is "equivalent to A1 for everything the sources define" too strong?** Marginally, in
phrasing. Recommended replacement (Alternatives, A3): *"Produces the same observable
timeline as A1 for every timing relationship the primary sources define — instruction
totals, the order of bus cycles, and the placement of every boundary event. Intra-
instruction placement is unspecified by the sources and is a convention under either
model (H-2). If a prefetch queue is ever modelled, it adds CPU-internal state and
changes the order in which the CPU presents bus cycles; it does not change the bus
path, the step contract, or any other machine-level interface."*

**Hidden ordering ambiguity.** One exists today (F-02) and is removable by a sentence:
per-CCK evaluation, Timing first, participants in F-6 priority order, CPU last. With
that sentence, the model has a single total order of events and no reliance on
accidental execution order (Manifest §16.4, §17.5).

---

## 4. `am_machine_step` Assessment

**Is "consistent, observable state" precise enough?** No. Under A3 the machine is in a
consistent state after *every* CCK — that is the whole point of ticking participants one
CCK at a time — so "the smallest amount of machine time after which the whole machine is
in a consistent, observable state" is, taken literally, one CCK always (B1), which the
ADR rejects. What the definition means is "the CPU is at an instruction boundary", which
is a CPU-specific condition, and the definition should say so. "Observable" is also the
wrong word: Manifest §15.7 requires the machine to be observable at all times.

**Can `am_machine_step` remain the public stepping abstraction?** Yes, with the
definition tightened. It does not make the instruction the machine's time unit: time
advances only through `am_timing_tick`, every participant sees every CCK, frame/line
consumers derive from `timing`, and the step is merely the granularity at which an
*external caller* may observe the CPU's register file. That is compatible with §17.2
("advances through discrete timing units based on CCK events") and §17.3 (events derive
from CCK). It does make the step CPU-centric — a caller cannot stop at an arbitrary CCK
inside an instruction — which is correct, because nothing architectural exists there.

**STOP, idle, DMA-only periods, interrupts at the boundary.** Representable, but the
present wording needs three fixes (F-03): the idle clause must name the machine states
that constitute "not executing" (the User's Manual's stopped state; the halted state;
and, before R0327, the CPU not being driven by the step); "between two instructions with
nothing to do" must be struck from the architecture document; and a taken exception
entry must be defined as CPU activity with its documented duration, so that a step that
takes an interrupt out of STOP is one CCK plus the entry, not "exactly one CCK".
DMA-only periods are then simply runs of idle steps (stopped CPU) or the waits inside
executing steps — no special case.

**Can Paula/Agnus evolve without redefining the step?** Yes: participants consume CCK
via the catch-up loop; the step's boundary is a CPU property. The only future
redefinition risk is a second bus master with its own instruction boundaries (none exists
on the A500 — the Copper is not a Memory writer, the blitter has no instruction boundary
software can observe), so the risk is nil within Roadmap scope.

**Proposed replacement wording for Decision 2 (exact text):**

> `am_machine_step` advances machine time through `am_timing_tick` only, one CCK at a
> time, every clocked participant seeing every CCK in order, until the CPU next reaches
> an instruction boundary — the first point at which the CPU's registers are again
> architecturally defined — and the boundary's interrupt poll has been performed. Hence:
>
> - when the CPU is **driven and executing**, one step is the CCK-exact duration of one
>   instruction, including its bus waits, the remainder charged at its end, and, if the
>   boundary poll takes an interrupt, the exception entry's own documented duration;
> - when the CPU is **not executing** — it is in the stopped state (User's Manual §6,
>   STOP), the halted state (double bus fault; not modelled), or, before R0327, not yet
>   driven by the step — one step is exactly one CCK, plus the exception entry if that
>   CCK's poll takes an interrupt out of the stopped state.
>
> Which clause applies is a function of machine state, never of the caller. Time is
> counted by `timing.cck`; a count of steps has no historical meaning and is not kept.
> R0325 implements the "not driven" case; R0327 adds the rest.

---

## 5. ADR-0014 Readiness

| Topic | Status | Correct ADR | Reason |
|---|---|---|---|
| Bus grant semantics (what a grant is, when it is decided) | MUST CLARIFY | ADR-0013 (principle) / ADR-0014 (mechanism) | F-02: must be a per-CCK decision made after that CCK's participants have run; otherwise A3 ≠ A1. |
| CCK alignment of a CPU bus cycle (2 CCK per cycle; which CCK is the slot) | DEFERRED CORRECTLY | ADR-0014 | H-3 recorded with a convention and a trigger; not needed by R0325/R0326. |
| 68000 even-cycle rule | SUFFICIENT | ADR-0014 formalises | F-6 is primary-source fact; ADR-0013 names it as the arbiter's initial rule. Note F-13's naming inconsistency so ADR-0014 picks the parity from Figure 6-9 structure, not the label. |
| Memory-region contention (chip/slow vs ROM/fast) | DEFERRED CORRECTLY | Memory System milestone (ADR-0014 leaves the address in the grant call) | F-8, H-4; no such region exists yet. |
| Bus wait states | SUFFICIENT | ADR-0014 | F-9: waits are whole CCK because the slot grid is CCK; the grant model expresses them. |
| Catch-up ordering (Timing → participants by priority → CPU) | MUST CLARIFY | ADR-0013 (principle) / ADR-0014 (order list) | F-02; Manifest §17.5 requires documented ordering. |
| Access ordering within an instruction; 32-bit split | MUST CLARIFY | ADR-0013 | F-01; the bus-cycle unit is a contract, not a detail. |
| CPU time debt (owner and rule) | MUST CLARIFY | ADR-0013 (rule: total = n) / ADR-0014 (owner of the per-instruction cycle count) | F-04; one owner per state element (§15.6). |
| Instruction-boundary charging | MUST CLARIFY | ADR-0013 | F-04; negative remainder case (STOP) must be named. |
| Interrupt polling (sample point, pending semantics, level-7 edge) | DEFERRED CORRECTLY, with H-7 to record | ADR-0014 | §6.3.2 and Figure 5-11; the convention is ADR-0014's, the hypothesis is ADR-0013's to register. |
| STOP | MUST CLARIFY (definition) | ADR-0013 (step semantics) / ADR-0014 (stopped-state field, exit) | F-03; the stopped state is a documented processing state. |
| CPU idle | MUST CLARIFY | ADR-0013 | F-03; must be machine state, not caller choice. |
| Initial clock state | SUFFICIENT for `am_timing_t`; reset-sequence timing and CPU phase belong to ADR-0014 | ADR-0014 | F-09; spec §4.2 defines the origin; composed-machine reset order is R0327's. |
| Same-CCK multiple-event ordering | MUST CLARIFY (one sentence) | ADR-0013 (priority principle from F-6) / ADR-0014 (full order) | Needed for determinism (§4.4, §17.5). |
| Bus accesses vs beam-sensitive chipset state (what a read at CCK t returns) | DEFERRED CORRECTLY | ADR-0014 (convention: value after CCK t's tick) / Custom Chipset (verification) | No source fixes the latch point; convention + hypothesis. |
| Timed vs untimed Memory access (DMA, seeding, observation) | MUST CLARIFY (principle) | ADR-0013 / ADR-0014 | F-06; Manifest §15.7. |
| Step failure semantics (clock advanced before a handler error) | belongs to ADR-0014 | ADR-0014 | Existing "cpu untouched on failure" guarantees cannot extend to the clock; must be stated. |
| Autovector IACK duration / E-clock phase | belongs to ADR-0014, hypothesis registered now | ADR-0013 (H-6) / ADR-0014 | F-05. |

Nothing in the table forces an ADR-0014 decision before R0325 can be implemented: R0325
touches only `am_timing.*`, `am_machine.*`, one existing test and one new test, and every
item above concerns the bus path, the CPU wiring, or later participants.

---

## 6. PC Ownership Assessment

**Closing the registry item without new CPU state is justified, at design level,
with the wording and reopen conditions of F-07.**

- *Can any participant observe the CPU between two accesses of the same instruction?*
  Under A3 as designed, no: participants run only inside the catch-up loop, which the bus
  invokes from Memory's timed path, and the bus path is specified to carry only
  `(cck, address, direction, size)`. Today this is structurally true for a stronger
  reason — `am_memory.c` includes only `am_memory.h`, `am_memory_t` holds no pointer of
  any kind, and the only function-pointer type outside the HAL is the dispatch table —
  but that structure is exactly what R0327 changes. Hence "design-level closure;
  structural confirmation at R0327".
- *Can chipset timing make the transient PC observable?* No: chipset effects on the CPU
  are wait states (duration) and the IPL level (boundary-sampled). Neither reads CPU state.
- *Can interrupts, exceptions, DMA or arbitration expose an intermediate CPU state?*
  Interrupts: polled at the boundary with `pc` already the next instruction (ADR-0012's
  stated precondition, satisfied by `am_cpu_execute_instruction`). Exceptions raised
  mid-instruction (Address Error via the `data_*` wrappers) push a PC value — and that
  value is the one place the internal PC is *software-visible*. ADR-0011 chose the
  instruction's own address, disclosed as a deviation from hardware's "in the vicinity"
  value. That choice is unaffected by the execution model and should be explicitly
  carved out of Decision 5's "architectural PC at every machine-observable boundary".
  DMA/arbitration: duration only.
- *Is "reopen only if a prefetch queue is ever modelled" sufficient?* Not quite. Add:
  (i) if any bus-originated exception (Bus Error) is ever modelled, because the bus
  would then raise a CPU exception mid-instruction — the one path by which a machine
  participant would touch CPU state inside an instruction; (ii) if the Group 0 frame's
  PC field is ever made hardware-faithful. And give the prefetch trigger a way to fire
  (F-11).
- *Is there any need to distinguish architectural PC from internal execution PC under
  the current model?* No new field is needed. The codebase already handles the only two
  cases with local temporaries: handlers advance `pc` on commit, and `handle_trap` sets
  `pc` to the return address before composing the frame push. These are CPU-internal
  conventions inside CPU-owned code, consistent with §15.6.

---

## 7. Historical-Fidelity Assessment

Classification of the ADR's load-bearing statements:

| Statement | Class | Assessment |
|---|---|---|
| CCK is the machine's fundamental cycle; 68000 clock = exactly 2 × CCK | Documented fact (F-1, AHRM) | Correct; both frequency pairs check arithmetically. |
| PAL 227 × 312; NTSC 227/228 alternating × 262, non-interlaced | Documented fact (F-2, F-3) + derived totals | Correct; totals are arithmetic, labelled as derived. |
| NTSC long-line phase | Hypothesis H-1 | Correctly isolated, test-named, display-invisible. |
| CPU experiences contention only as wait states | Documented fact (F-6, F-9) | Correct and load-bearing for A3. |
| Waits are whole CCK | Architectural consequence (F-9 + slot grid) | Correct; every tabulated n is even, so CPU time is integral CCK. |
| Instruction totals n(r/w) per form | Documented fact (F-10) | Correct, with two qualifications the ADR omits: DIVS/DIVU are maxima; STOP is 4(0/0). |
| Intra-instruction placement | Hypothesis H-2 | Correctly classified event-accurate. |
| "Everything at instruction boundaries is cycle-accurate" | **Exceeds evidence** for interrupt entry | Table 8-14's 44(5/3) assumes a four-clock IACK; the Amiga's autovectored IACK is a VPA/E-synchronised cycle (User's Manual §3.7, §5). Needs H-6. |
| Interrupts sampled between instructions | Documented fact (§6.3.2) | Correct; but the sample point (Figure 5-11) is a convention — H-7. |
| "A Memory access is a bus cycle" | **Exceeds evidence / wrong unit** | Long-word operands are two word cycles (§2.4, Figure 2-6, Section 8 r/w counts). F-01. |
| Exception entry uses Table 8-14 the same way | Implementation decision | Acceptable with the charging rule of F-04 (no double counting: the tables attribute each fetch to the predecessor, so charging exact totals is self-consistent). |
| E-clock phase at power-on | Documented non-determinism (§3.7) | The model must fix it by convention; not yet recorded. |
| Refresh slot indices; Copper even/odd naming | Hypothesis H-5; source inconsistency F-13 | Correctly parked. |
| PAL as provisional profile default | Implementation decision | Sound: both constant sets implemented and tested; one named constant; profile mechanism absorbs it. The Manifest names neither standard; the A500 shipped in both. Evaluated as the ADR's current decision, not changed. |

H-2 specifically: the ADR does *not* present undocumented placement as known. It does
present undocumented *interrupt-entry duration* as known, and it presents the bus-cycle
unit loosely. Both are fixed by wording. No fabricated behaviour was found; the
hypotheses register is the right instrument and should gain H-6, H-7 (required for
ADR-0014's scope, registered now) and H-8 (optional).

---

## 8. Ownership / Layering Assessment

| Boundary | Touched? | Assessment |
|---|---|---|
| CPU owns registers, PC, SR, execution state (§15.6) | Yes — R0326 adds `n`, `r`, `w` as execution state | Correct owner. No timing field is added to `am_cpu_t`; the CPU's "current time" is the machine clock at its last bus cycle plus the remainder owed — no duplicate clock. |
| Memory owns contents, mapping, access rules (§15.6, §18.1) | Yes — C3 attaches a bus to `am_memory_t` | Acceptable and well argued from §18.1 ("timing; contention behavior" are memory behaviour) and F-8 (stall is a property of the region). Condition: F-06's timed/untimed distinction, or Memory acquires a hidden side effect (clock advance) on observation. The module cycle Memory → Bus → Chipset → Memory must be named and broken explicitly by ADR-0014 (forward declaration or opaque attachment), not left implicit. |
| Timing owns machine time (§17.2) | Yes — the whole ADR | Single owner; advanced only by `am_timing_tick`; derived beam counters owned alongside. No host-time path exists in `src/machine/` and the design creates none. |
| Bus/arbiter owns grants, arbitration policy, per-instruction cycle bookkeeping | Yes — introduced in principle, formalised by ADR-0014 | One owner for slot policy; ADR-0014 must state who counts the CPU's bus cycles within an instruction (bus or CPU) — one owner only. |
| Chipset consumes time; does not define the clock (§17.3) | Yes | Correct: participants are ticked; Agnus's slot table is *data* the arbiter consults. Interlace/LOF explicitly left to Agnus state with a future explicit line-count interface — no hidden flag. |
| HAL holds no Amiga behaviour; no leakage (§14.3, §14.4) | Not touched by R0325; design forbids it | `src/hal/rpi4/main.c` has no machine connection; the pacer is placed in the platform layer consuming `timing` and the Hz documentation constants. Correct. |
| Host/platform clocks cannot define Amiga time (§17.2) | Not touched | Hz values are documentation constants guarded by tests; the machine is a pure function of `am_machine_step` calls. |
| No hidden global timing state (§16.3) | Not introduced | All state is in `am_machine_t`; `memcmp` determinism preserved. |
| No duplicate ownership of CCK, beam, bus state | Verified | One CCK counter; one beam position; bus state to be created once at R0327. The only near-duplicate is the CPU's owed remainder vs the clock — they are different quantities, and ADR-0014 must name the remainder's owner. |
| Layer Responsibility / No Leakage (§14.2, §14.3) | Not touched | No layer bypass; Memory delegates explicitly. |
| Component Isolation (§16.2) | Preserved | Bench-tested Memory with no bus attached behaves as today — the ADR-0006 posture, correctly identified as not a validation mechanism inside the model (§15.7). |

The one §15.6-relevant inversion worth stating in the ADR: under A3, the CPU *initiates*
clock advance during an instruction (through Memory, through the bus), while Timing
*owns* the clock. Initiation is not ownership; the ADR should say this in one sentence so
a later reader does not mistake A3 for "the CPU owns time".

---

## 9. Release Decomposition Assessment

- **R0325 — Master Clock.** Clean. One concept (the CCK clock and the step's meaning);
  counters, two constant tables, H-1 convention; zero diff on CPU/Memory/Chipset/HAL.
  Its specification is unaffected by every finding above. Gate 3 model: Opus via
  `gate-new-mechanism-implementation` (ordinary rule 13) is the right call — a fully
  specified counter is not a subtle machine-behaviour question — and this review so
  records it as its recommendation.
- **R0326 — CPU Timing Exposure.** Clean as a concept (the CPU publishes `n(r/w)`;
  Manifest §20.3). Its Gate 0 must inherit F-01 (count bus cycles, not calls) and F-04
  (per-form exception list; maxima as hypotheses; STOP). The "mechanism singleton, data
  rollout may batch" plan is consistent with the Optimization Protocol.
- **R0327 — Timed Bus Path / ADR-0014.** Correct in content; heavier than Roadmap §10
  prefers (F-10). ADR-0014 inherits the MUST CLARIFY items above as *principles already
  decided in ADR-0013* and decides only mechanisms. Recommend that R0327's Gate 2
  explicitly decide its Gate 3 model (the design-phase override ends at Gate 2; R0327's
  implementation is the first place a genuinely subtle machine-behaviour question can
  arise in code, so a Fable escalation for its Gate 3 is plausible and must be decided
  there, not here).
- **Must any ADR-0014 decision precede R0325?** No. Verified against the R0325
  specification: nothing in the bus path constrains `am_timing_t`'s interface (the
  catch-up loop calls `am_timing_tick`; the arbiter reads `hpos`/`vpos` through the
  two query functions the spec already provides). The half-CCK question does not arise
  (all tabulated CPU times are even clock counts).

---

## 10. Required Changes Before Gate 2

Smallest correct set (Manifest §6.5). All are edits to ADR-0013's text (plus two
sentences in `machine_timing_architecture.md` and the registry wording in the milestone
state file). None touches `specs/`, tests, or code.

1. **Decision 3 — bus-cycle unit (F-01).** Add: "The timed unit is the 16-bit bus
   cycle. A 32-bit Memory access is two bus cycles, each obtaining its own grant, in the
   order Figure 2-6 of the User's Manual gives (transcribed at R0327). R0326 counts bus
   cycles, not accessor calls."
2. **Decision 3 — grant ordering (F-02).** Replace "obtains a grant CCK from the arbiter,
   advances the machine clock to it one CCK at a time … then performs the access" with:
   "advances the machine clock one CCK at a time — Timing first, then every clocked
   participant in historical priority order (F-6), the 68000 last — until the arbiter
   grants the access at the current CCK; then performs the access. A grant is decided at
   the CCK it applies to, never predicted."
3. **Decision 2 — step definition (F-03).** Replace with the wording in Section 4. In
   `machine_timing_architecture.md` §5, strike "or simply between two instructions with
   nothing to do".
4. **Decision 3 — charging rule and accuracy claim (F-04, F-05).** Replace "documented
   bus-idle clocks charged at instruction end" with "the instruction's documented total n
   charged exactly: bus cycles when they occur, the remainder at instruction end; a
   negative remainder is a per-form data defect for R0326 to resolve and disclose." Replace
   "instruction totals and everything at instruction boundaries are cycle-accurate" with
   "instruction totals (where the tables give an exact value; maxima are a recorded
   convention) and the *placement* of boundary events are cycle-accurate; intra-
   instruction placement and exception-entry duration are event-accurate pending H-2 and
   H-6."
5. **Hypotheses (F-05).** Register H-6 (autovectored IACK duration and E-clock phase
   convention; User's Manual §3.7, §5, Appendix B to be consulted at R0327) and H-7 (IPL
   sample point; Figure 5-11) in the Research record's register and the milestone state
   file, with verification triggers. Neither changes R0325.
6. **Alternatives C3 — timed vs untimed access (F-06).** Add: "The attachment times CPU
   bus-cycle accesses only; an untimed storage path exists for DMA participants (whose
   slot the arbiter has already granted), for test seeding, and for observation (Manifest
   §15.7). ADR-0014 decides its form."
7. **Decisions 5 and 6 — closure wording and reopen conditions (F-07).** "Closed at
   design level; structural confirmation owed at R0327 against the implemented bus path
   (no participant reachable from the catch-up loop has a path to `am_cpu_t`; ADR-0012's
   mask-update invariant holds)." Add reopen conditions: a prefetch queue; any
   bus-originated exception; any change to ADR-0011's Group 0 pushed-PC convention.
   Mirror the wording in `MACHINE_TIMING_MILESTONE_STATE.md`'s registry.

---

## 11. Optional Improvements

- Qualify the A3/A1 equivalence sentence as in Section 3 (F-08).
- Add one sentence distinguishing *initiation* of clock advance (CPU, via the bus) from
  *ownership* of the clock (Timing) — Section 8.
- Register H-8 (fetch-ahead's functional consequence) so Decision 5's prefetch trigger
  can fire (F-11).
- Note in Future Implications that `am_machine_reset`'s subsystem order (cpu before
  timing) and the reset sequence's own bus cycles are ADR-0014's to define (F-09).
- Suggest to R0327's Gate 0 that STOP state + poll semantics may be R0328 (F-10).
- Record the exact call-site count (1,273) somewhere once, so "≈1,300" and "1,292" stop
  drifting; immaterial.
- Consider naming the document placement decision (milestone-wide documents in R0325's
  `docs/`) in ADR-0013's Consequences; the current choice is correct under §6.3 (no
  unilateral repository-structure change) and is recommended as-is.

---

## 12. Final Gate-2 Recommendation

**Gate 2 after minor corrections** — in this project's Gate vocabulary, a recommended
**PASS WITH CONDITIONS**, the conditions being the seven items of Section 10, all
wording-level, none requiring a re-run of Gate 0 or Gate 1, none touching R0325's
specification, tests, or zero-diff list. Once applied, ADR-0013 may be set to Accepted
and R0325 may proceed to Gate 3 on Opus (`gate-new-mechanism-implementation`), subject to
Francesco's approval. The three open decisions surfaced by the design phase are
recommended as: PAL provisional default — confirm; milestone-wide documents in R0325's
`docs/` — confirm; R0325 Gate 3 on Opus — confirm.

---

## Final Answer

**ADR-0013 is a sound architectural bridge between the completed CPU Architecture
milestone and the Machine Timing milestone. It does not contain a fundamental flaw.**

The bridge holds because of one fact the Research record took from the AHRM and one
fact it took from the User's Manual: the 68000 on the Amiga never loses the bus — it only
waits (F-6, F-9) — and interrupts are recognised only between instructions (§6.3.2).
Together these mean that the only ways machine time and chipset activity can enter an
instruction are the durations of its bus cycles and the level sampled at its end; an
atomic handler whose every bus cycle is synchronised with a one-CCK-at-a-time clock
therefore reproduces every timing relationship the sources define, while leaving the
1,165 validated handlers, ADR-0005's CPU→Memory call, ADR-0011's wrapper layer and
ADR-0012's composed interrupt entry exactly as they are. The clock is one integer counter
with one owner, no frequency enters the machine, no host time can reach it, and the
hypotheses the sources do not settle are named rather than filled.

What the ADR still gets wrong is bounded and textual: it counts bus cycles in the wrong
unit (accessor calls instead of 16-bit transfers), it states the grant/advance order in
a way that could be implemented non-causally, it conditions the step's idle clause on a
state the 68000 does not have, it states the charging rule in a form that fails for STOP,
it claims cycle accuracy for an interrupt-entry figure that the User's Manual itself
marks as an assumption and that the Amiga's autovectored, E-synchronised acknowledge does
not satisfy, and it declares two registry closures final on the strength of code that
R0327 has yet to write. Each is corrected by a sentence or a paragraph, none changes the
architecture, and none reaches R0325's own scope. Correct those seven items and the
bridge is ready to be built on.

---
---

## Appendix — reconciliation with the two Gate 2 passes

*Written after Sections 1–12 and the Final Answer above were frozen. Both prior passes
were read only at this point. Nothing above was changed.*

The two passes are `gate2_architecture_review.md` ("pass B", two conditions) and
`gate2_architecture_review_pass2.md` ("pass A", nine required items). Both are Fable
reviews, both PASS WITH CONDITIONS, both recommend Opus for Gate 3 and confirm PAL and
the document placement. My verdict (APPROVE WITH REQUIRED CHANGES / PASS WITH CONDITIONS,
Gate 3 on Opus, PAL confirmed, placement confirmed) is consistent with both.

**Where all three agree**

- Decisions 5 and 6 must be reworded to "closed at design level, structural confirmation
  owed at R0327" — pass B Condition 1, pass A §2.5 (which additionally traced the
  ADR-0012 invariant to code lines), my F-07.
- The idle/executing clause must be a function of machine state; the architecture
  document's "between two instructions with nothing to do" must go — pass B Condition 2,
  pass A W3/W7, my F-03. One placement difference: pass B would record the obligation for
  ADR-0014; pass A and I put it in ADR-0013's own definition now. I hold to ADR-0013: the
  clause condition is part of the contract ADR-0013 defines, and leaving it to ADR-0014
  would make the step's meaning depend on a later record.
- The grant must be decided at each CCK after that CCK's participants have run, never
  computed ahead — pass A W1/W2/W9 (near-identical wording to mine), my F-02. Pass B did
  not raise this.
- A 32-bit access is two word bus cycles, each separately granted, and R0326 must count
  word cycles — pass A W8 and W5(d), my F-01. Pass B did not raise this. Pass A placed
  the correction in the architecture document §7 and the C3 obligations; I additionally
  require it in Decision 3 itself, because the A3/A1 equivalence claim depends on it.
- Only bus-master accesses are timed; seeding, observation and DMA participants' own
  accesses must not go through the CPU's timed path — pass A W5(a), my F-06. Pass B did
  not raise this.
- Per-instruction bus-cycle count needs one owner — pass A W5(g), my §8.

**Where I agree with a finding I had not made (they found something I missed)**

- Pass A 2.1(b): because the *number* of even-slot phase waits an instruction incurs
  depends on intra-instruction placement (H-2/H-3), the boundary CCK on a contended or
  phase-sensitive bus is event-accurate, not cycle-accurate, even though zero-wait totals
  are exact. I had noted that "missed cycles" emerge via H-3 but did not draw this
  accuracy consequence. I accept it; it strengthens my F-04/F-05 qualification and should
  be folded into required change 4.
- Pass A W4/W10: the *existence* of fetch-ahead is documented (Section 8 text; Table 8-9)
  and should be classified as a disclosed simplification under §17.6, with only
  *placement* remaining a §6.4 hypothesis. This is a better classification than my
  optional H-8 framing; my F-11 (the functional consequence as a verification trigger) is
  compatible and can be attached to that disclosed simplification.
- Pass A C7: the exact-CCK composed-machine assertions (`cck == 1000`; skeleton
  `0 → 1 → 3`) encode the idle clause and become false at R0327 because a reset CPU on
  zeroed interim memory executes opcode `0x0000` (a decoded ORI.B) every step. A real,
  LOW-severity declaration I missed; agree.
- Pass A R1: a Machine Configuration Baseline line (§10.2) in the Release Document, since
  this is the first release where a baseline parameter is validation-load-bearing. Agree
  as recommended.
- Pass B §7 nits: `frame` (`uint32_t`) wrap unspecified; stale "Roadmap Sec 8" comment
  in the placeholder header. Agree, trivial, Gate 3 housekeeping.
- Pass A R5: rule 13's heading ("across Gates 2–4") vs its bullets (Gates 2–3) is an
  inconsistency in the protocol document for Francesco to clarify. Agree; immaterial to
  ADR-0013.

**Where I found something neither pass raised**

- F-05: Table 8-14's Interrupt 44(5/3) rests on the footnoted four-clock IACK assumption;
  on the Amiga the acknowledge is autovectored (VPA), VPA cycles are E-synchronised, E is
  10 CPU clocks with an undefined power-on phase (User's Manual §3.7, §5), and Appendix B
  was not consulted. Interrupt-entry duration therefore cannot yet be classified
  cycle-accurate, and H-6 (IACK duration / E phase convention) and H-7 (IPL sample point,
  Figure 5-11) must be registered. Neither pass examined the Section 3/5 text on this.
- F-04's concrete failure case: STOP is 4(0/0) while the handler performs two reads, so
  "documented bus-idle clocks" (n − 4(r+w)) yields a negative remainder; DIVS/DIVU are
  tabulated as maxima. Pass A's W8 fixed the unit of the count but not the rule's failure
  modes or the maxima qualification.
- F-07's two additional reopen conditions (bus-originated exception; ADR-0011's Group 0
  pushed-PC convention as the one software-visible internal-PC exposure).
- F-09: `am_machine_reset` resets `cpu` before `timing`, and the reset sequence's own bus
  cycles (RESET 40(6/0)) need an ADR-0014 decision.
- The Memory → Bus → Chipset → Memory module dependency cycle C3 creates, to be broken
  explicitly by ADR-0014.
- F-10: R0327's bundling against Roadmap §10, for its own Gate 0 to weigh.

**Where I disagree, or would choose differently**

- Pass A W3 proposes sampling pending interrupts at the *start* of a step and making an
  exception-processing sequence its own step (so "smallest" survives); I proposed
  including the entry in the step that takes it and dropping "smallest/consistent"
  altogether. Both remove the present inconsistency; both make the clause a function of
  machine state. Pass A's form is cleaner for future Trace and exception-priority
  arbitration; mine keeps "one step = one observable CPU transition" simpler for callers.
  Since steps are contiguous, start-of-step and end-of-previous-instruction sampling are
  the same CCK, so the choice is purely about step granularity. I would accept pass A's
  form; Francesco should pick one and ADR-0013 must state it.
- Pass A W5 demotes Alternatives C from "decided in principle here" to "direction
  recorded here; decided by ADR-0014". I am neutral on the label (ADR-0013 already says
  "formalised by ADR-0014") but hold that the timed/untimed distinction (F-06) and the
  bus-cycle unit (F-01) are principles ADR-0013 must state, not leave to direction.
- Pass B's condition set is a strict subset of pass A's and of mine; on its own it would
  leave F-01, F-02, F-04, F-05 and F-06 unaddressed, and ADR-0014 would then be making
  decisions that belong to ADR-0013 — the outcome this review was asked to prevent.

**Suggested merged condition set for Francesco (union, de-duplicated, smallest form)**

My required changes 1–7, with: change 3 choosing between my Section 4 wording and
pass A's W3 three-clause form; change 4 absorbing pass A's 2.1(b) qualification
(boundary CCK on a contended bus is event-accurate); pass A's W4/W10 (prefetch existence
as a disclosed §17.6 simplification, placement as H-2); and pass A's C7 (declare the
idle-clause test fragility in `validation_strategy.md` and the new test's header).
Recommended but not required: pass A R1 (Machine Configuration Baseline line), pass B's
two header/doc nits, my §11 items.

Key file paths for the record:

- `/home/francesco/projects/Aminds/docs/adr/0013-cck-master-clock-and-machine-step.md`
- `/home/francesco/projects/Aminds/releases/R0325_Machine_Timing_Master_Clock/docs/machine_timing_architecture.md`
- `/home/francesco/projects/Aminds/releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`
- `/home/francesco/projects/Aminds/releases/R0325_Machine_Timing_Master_Clock/specs/master_clock_semantics.md`
- `/home/francesco/projects/Aminds/releases/R0325_Machine_Timing_Master_Clock/docs/gate2_architecture_review.md`
- `/home/francesco/projects/Aminds/releases/R0325_Machine_Timing_Master_Clock/docs/gate2_architecture_review_pass2.md`
- `/home/francesco/projects/Aminds/MACHINE_TIMING_MILESTONE_STATE.md`
- `/home/francesco/projects/Aminds/src/machine/am_cpu.c` (`am_cpu_raise_exception` line 76; `am_cpu_request_autovector_interrupt` line 180; `data_*` wrappers lines 400–446; `handle_stop` line 49739; `k_opcode_table[]` line 51743; `am_cpu_execute_instruction` line 52911)
- `/home/francesco/projects/Aminds/src/machine/am_machine.c` (reset order, lines 48–63)
