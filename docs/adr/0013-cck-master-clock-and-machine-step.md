# ADR-0013: The CCK Master Clock, the Historical Meaning of `am_machine_step`, and the CPU-Driven Bus-Synchronised Execution Model

**Status:** Accepted (Gate 2 approved by Francesco, 2026-08-22, after three
independent Fable 5 architecture reviews under the design-phase model
override — two `gate-architecture-review` passes and the independent
structured review Francesco specified, all PASS WITH CONDITIONS; their
merged set of ten required textual changes is applied below; the reviews
are recorded verbatim in `releases/R0325_Machine_Timing_Master_Clock/docs/`)
**Release:** R0325_Machine_Timing_Master_Clock
**Date:** 2026-08-22

> **Editorial note (2026-08-23, added at R0326's Gate 2 under Francesco's
> standing autonomy grant of the same date; no decision of this ADR is
> altered, and this note is subject to his ratification.)** The
> timed-bus-path ADR this document cites throughout as "ADR-0014
> (R0327)" is renumbered **ADR-0015**, because R0326's own Gate 0
> concluded that CPU instruction timing exposure needs an ADR of its own
> — a decision this ADR's Future Implications explicitly left to that
> Gate — and ADR numbers are assigned in creation order, so R0326's
> record took ADR-0014 (see its numbering note, which is the
> authoritative mapping). The bus-wiring Release is likewise no longer
> bound to the identifier R0327: R0326's data-rollout campaign is
> recommended to precede it (R0326's Release Document, Sec 15). **Every
> obligation this ADR assigns to "ADR-0014" or to "R0327" transfers
> intact to ADR-0015 and to the bus-wiring Release, whatever its
> identifier.** R0325's own frozen documents and the three verbatim Gate
> 2 reviews are deliberately left unedited (Manifest Sec 11.2 *[R0455, 2026-09-11: the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze]*).

## Context

ADR-0003 (R0002) defined `am_machine_step` as a deliberately abstract
placeholder — a `step_count` that "has no historical meaning" — and bound
a future obligation: "The Machine Timing milestone must produce a new ADR
redefining what `am_machine_step` means once the CCK-based clock (Manifest
Sec 17.2) exists." ADR-0006 (R0004) then kept `am_cpu_execute_instruction`
out of `am_machine_step` for the whole CPU Architecture milestone and
named the two shapes the eventual answer could take: (a) the step calls
the execute primitive "under explicit clock control", or (b) a
differently-named "advance by one instruction" function is introduced and
the step means something else, "e.g. one CCK tick, which may not
correspond 1:1 with one instruction once wait states/DMA-stealing exist".

The CPU Architecture milestone is now complete to the extent possible
without a clock (CPU_MILESTONE_STATE.md, closing state after R0324):
1,165 dispatch rows, every named exception mechanism, and the interrupt-
entry primitive all exist as isolated, host-tested primitives. Three
deferred items name this moment as their trigger: ADR-0003's step
redefinition; the Known Architectural Gaps Registry's "PC ownership /
transient state (`instruction_pc`/`next_pc`)" item ("Trigger: the Release
that opens the Machine Timing milestone"); and ADR-0012's re-examination
of its composed interrupt entry under "a per-access cycle or bus-cycle
accounting model (Machine Timing)".

The Research phase (`releases/R0325_Machine_Timing_Master_Clock/docs/
research_machine_timing_ground_truth.md`) established, from the Amiga
Hardware Reference Manual and the M68000 User's Manual only: the colour
clock is the machine's fundamental cycle and the 68000 clock is exactly
twice it (F-1); line and frame structure per video standard (F-2, F-3);
the DMA slot model and the 68000's even-cycle rule (F-4…F-7); that the
CPU experiences contention purely as wait states, never as loss of bus
mastership (F-6, F-9); and that the 68000's instruction timings are
documented as per-instruction totals `n(r/w)` but not as intra-instruction
placement (F-10, hypothesis H-2).

The constraints: Manifest Sec 17.2/17.3 (CCK is the master reference; the
host clock never defines Amiga time), 17.5 (explicit event ordering),
18.1/18.3 (timing and contention are memory behaviour; Agnus arbitration
must be deterministic), 20.3/20.4 (the CPU exposes timing and never
advances independently of the machine clock; it does not own the bus),
14.3/14.4 (no platform leakage; HAL holds no Amiga behaviour), 15.6 (one
owner per state element), 6.4 (no fabricated knowledge), 6.5 (smallest
correct change), and the priority order of Sec 7.3.

## Alternatives Considered

### A. The execution model — how an atomic-handler CPU lives in CCK time

- **A1. Machine-driven per-CCK loop with a resumable, bus-cycle-granular
  CPU.** The most literal mirror of the hardware. Rejected: it requires
  rewriting all 1,165 validated handlers as micro-operation sequences,
  and the micro-schedules it would execute are not in the primary
  sources (H-2) — maximal cost for invented precision. Violates Sec 6.5
  without serving Sec 4.2.
- **A2. Instruction-granular: execute an instruction, then advance the
  chipset by its clock count.** Rejected: CPU writes/reads of chipset
  registers inside the instruction would be applied at the wrong CCK (up
  to one instruction off). A fidelity defect chosen for convenience —
  exactly what Sec 4.2 forbids.
- **A3. CPU-driven, bus-synchronised, lazy chipset catch-up.** Handlers
  unchanged; every CPU bus cycle (a 16-bit word transfer — a 32-bit Memory
  access is two of them) is timed: the machine advances one CCK at a time
  — Timing first, then every clocked participant in the AHRM's priority
  order (F-6), the 68000 last — and at each CCK asks the arbiter, with the
  chipset's state as of that CCK, whether the access may complete there;
  the first such CCK is the grant, and the access is performed at it. The
  instruction's documented total is then completed at its end (Decision
  3). Chosen. Produces the same observable timeline as A1 for every
  timing relationship the primary sources define — instruction totals,
  the order of bus cycles, and the placement of every boundary event;
  intra-instruction placement is unspecified by the sources and is a
  convention under either model (H-2); a prefetch queue, if ever
  modelled, adds CPU-internal state and changes the order in which the
  CPU presents bus cycles without changing the bus path, the step
  contract, or any other machine-level interface. Zero handler changes;
  single deterministic timeline.

### B. What `am_machine_step` means

- **B1. Strictly one CCK per call.** Impossible under A3 without A2's
  fidelity loss (an atomic instruction cannot be split across calls).
- **B2. One instruction per call.** Rejected: meaningless while the CPU
  is idle/stopped/not wired, and it would make the *instruction* the
  machine's unit, contradicting Sec 17.3 (events derive from CCK).
- **B3. Keep the placeholder and add a separate run function.** Rejected:
  ADR-0003 explicitly requires the placeholder to be retired by a real
  definition.
- **B4. The smallest consistent-state advance, conditioned on machine
  state: one CCK when the CPU is not executing (stopped, halted, or not
  yet driven by the step); one exception-processing sequence when one is
  recognised at the boundary the step begins at; otherwise one
  instruction, CCK-exact.** Chosen. Time still advances only through
  one-CCK ticks; a step is a *quiescence* boundary, not a jump, and which
  clause applies is never the caller's choice. This is ADR-0006's option
  (a), with the 1:1 instruction/step correspondence ADR-0006 already
  doubted explicitly not assumed.

### C. Where an access acquires its time (direction recorded here; decided
by ADR-0014 at R0327, which may refine it without superseding this ADR)

- **C1. Convert ≈1,300 `am_memory_*` call sites in `am_cpu.c` to bus
  calls.** Rejected: an Address-Error-campaign-sized change to rename a
  call, with no behavioural gain.
- **C2. Hook only ADR-0011's four `data_*` wrappers.** Rejected: ≈1,000
  bus cycles (opcode/extension fetches, vector reads, frame pushes) would
  go untimed.
- **C3. An explicit bus attachment on `am_memory_t`, consulted by the
  CPU's bus-cycle accesses; bench-tested Memory with nothing attached
  behaves as today.** Adopted as the design direction. Manifest Sec 18.1
  itself places "timing" and "contention behavior" under memory
  behaviour, and on the real machine the stall *is* a property of the
  region accessed (chip/slow vs ROM/fast — F-8). ADR-0005's CPU→Memory
  direct call is preserved; Memory merely delegates each access's timing
  to an explicitly attached bus (Sec 16.3: explicit, traceable). Two
  principles are fixed here, not left to ADR-0014: the attachment times
  **CPU bus-cycle accesses only** — an untimed storage path exists for
  DMA participants (whose slot the arbiter has already granted), for test
  seeding, and for observation (Sec 15.7: "observation must not modify
  execution behavior"); and the timed unit is the 16-bit bus cycle
  (Decision 3). ADR-0014 decides the mechanisms, and must in particular
  settle: (a) the form of the timed/untimed distinction (separate entry
  point or caller-supplied discriminator); (b) the meaning of
  `const am_memory_t *` once a read can advance the machine; (c) the
  sub-CCK ordering between participants' tick and the CPU's access at the
  grant CCK (Sec 17.5), as a full documented order list; (d) the word
  order of a 32-bit access's two bus cycles (User's Manual Figure 2-6,
  transcribed from the page image); (e) the step's contract when a
  handler fails mid-instruction (time already charged stays charged; the
  CPU is untouched; the machine is in an error state, not a historical
  one); (f) that a composed machine has its bus attached from
  `am_machine_init` onward, asserted by a test, so the no-bus posture
  exists only on the bench; (g) which single component owns the
  per-instruction count of bus cycles made; (h) how the Memory → Bus →
  Chipset → Memory module dependency cycle is broken explicitly; (i)
  whether the reset sequence's own bus cycles (RESET, 40(6/0)) are timed,
  the subsystem reset order (`am_machine_reset` currently resets `cpu`
  before `timing`), and the CPU's initial slot phase (H-3).

### D. Video standard

- **D1. Hard-code PAL.** Rejected: the Manifest names neither standard;
  "timing characteristics" belong to the machine profile (Sec 15.2);
  NTSC's alternating line length is a real, documented difference.
- **D2. An `am_timing_init` parameter carrying both AHRM constant sets,
  both tested; `am_machine_init` selects one through a single named
  machine-level constant — PAL — recorded as provisional until the
  machine-profile mechanism exists.** Chosen. (Francesco may overturn the
  default; it is one line.)

### E. Representation

- **E1. Floating-point time or Hz inside the machine.** Rejected: non-
  reproducible across compilers/targets (Sec 4.4), and unnecessary — every
  documented quantity is an integer number of CCK.
- **E2. A 64-bit monotonic CCK counter plus derived beam counters, with
  Hz values as documentation constants only.** Chosen.

## Decision

1. **The master clock is a monotonic 64-bit CCK counter owned by
   `am_timing_t`**, advanced only by `am_timing_tick` (one CCK per call),
   with beam counters `hpos`/`vpos`/`frame` derived by the tick from per-
   standard historical constants (PAL: 227-CCK lines, 312 lines; NTSC:
   alternating 227/228-CCK lines, 262 lines — non-interlaced; interlace is
   Agnus state for the Custom Chipset milestone). The 68000 clock is
   defined as exactly 2 × CCK. No frequency is used inside the machine.

   > **Annotated in place by R0431 (ADR-0040 D1/D2, RATIFIED WITH
   > CONDITIONS 2026-09-04) — this Decision is not rewritten.** The
   > milestone the parenthesis names arrived. The counters are now
   > derived from "per-standard historical constants **and the field
   > flop**": the per-standard constants are re-documented as the SHORT
   > field's, a long field is base + 1 (313 PAL / 263 NTSC, node004D),
   > and the NTSC line length comes from a free-running LINE FLOP rather
   > than from `vpos`'s parity — node004D's four-field pattern is
   > reproducible only by a flop (F-IL3). Interlace is NOT "Agnus state"
   > held in the chipset: the beam counters are this clock's, so the
   > flops are too, and what crosses from the chipset is one INPUT BIT
   > (BPLCON0's LACE), published by the bus at a new step (0) of the
   > per-CCK order. Under LACE = 0 every figure in this Decision is
   > unchanged, bit for bit.
2. **`am_machine_step` advances the machine by the smallest amount of
   machine time after which the whole machine is again in a consistent,
   observable state. A step begins at an instruction boundary, or with no
   CPU executing, and is exactly one of: (i) one CCK, when the CPU is not
   executing — not yet driven by the step (R0325–R0326), in the stopped
   state (User's Manual Section 6, STOP), or halted (double bus fault;
   not modelled); (ii) the CCK-exact duration of one exception-processing
   sequence (User's Manual Table 8-14), when an exception is recognised
   at the boundary at which the step begins — pending interrupts are
   sampled at the start of a step (Section 6.3.2, "between instruction
   executions"), never left recognised-but-unprocessed between steps,
   and a stopped CPU leaves the stopped state through exactly this
   clause; (iii) otherwise, the CCK-exact duration of one instruction,
   bus waits included. In every case time advances only through one-CCK
   ticks, and which clause applies is a function of machine state, never
   of the caller.** ADR-0003's `step_count` is removed; `timing.cck` is
   the count of machine time; a count of steps has no historical meaning
   and is not kept. R0325 implements clause (i)'s not-yet-driven case;
   R0327 adds the rest.

   > **AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563, RATIFIED by Francesco 2026-11-18).** The poll still starts the step and still runs once per boundary, so "sampled at the start of a step" stands as the place of the poll. What it samples changes: the level read is the one the 68000 sees at the request CCK of its last bus cycle (CC-41), not the level at the boundary CCK, for changes a register write caused.

3. **The execution model is A3**: atomic instruction handlers; every CPU
   bus cycle timed through the Memory access path; the chipset caught up
   lazily, one CCK at a time, at each bus cycle and each instruction
   boundary. Four principles bind ADR-0014: (a) **the timed unit is the
   16-bit bus cycle** — a 32-bit Memory access is two bus cycles, each
   obtaining its own grant, in the order the User's Manual's Figure 2-6
   gives; byte accesses are one cycle; R0326 counts bus cycles, not
   accessor calls; (b) **a grant is decided at the CCK it applies to,
   never predicted**: the machine advances one CCK at a time — Timing
   first, then every clocked participant in the AHRM's historical
   priority order (F-6: fixed DMA channels, Copper, blitter), the 68000
   last — and the access is granted at the first CCK at which, after that
   CCK's participants have run, the slot is free and CPU-eligible; (c)
   **the total machine time charged for an instruction is exactly its
   documented `n`** (User's Manual Section 8; `n/2` CCK): bus cycles are
   charged when they occur and the remainder at instruction end; a
   negative remainder (STOP is documented as 4(0/0) while its handler
   performs two reads) is a per-form data defect for R0326 to resolve and
   disclose, never silently clamped; where the tables give a maximum
   rather than an exact value (DIVS 158, DIVU 140 — "less than 10%
   difference"), charging the maximum is a recorded convention; (d) the
   CPU *initiates* clock advance during an instruction, through Memory
   and the bus, while Timing *owns* the clock — initiation is not
   ownership. Accuracy classification (Sec 17.6): instruction totals
   (where the tables give an exact value) and the *placement* of boundary
   events are *cycle-accurate*; the placement of bus cycles and idle
   clocks inside an instruction — and therefore the number of even-slot
   phase waits an instruction incurs on the Amiga bus and the exact CCK
   at which its boundary falls on a contended bus — and exception-entry
   duration (Table 8-14's Interrupt 44(5/3) assumes a four-clock
   acknowledge; the Amiga's autovectored acknowledge is a VPA-terminated,
   E-clock-synchronised cycle — H-6) are *event-accurate* (order
   preserved, exact CCK approximate) pending bus-trace evidence (H-2,
   H-3, H-6, H-7).

   > **Annotation, 2026-11-18 — ADR-0023 A2 (R0563, ratified 2026-11-18).** H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.

   > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** Exception-entry duration
   > stays **event-accurate** (§17.6), but its ground changes. It no
   > longer rests on H-6: the Amiga's autovectored acknowledge is now
   > performed, as one E-synchronized cycle whose excess composes on top
   > of Table 8-14's 44(5/3) (the manual's 40 + L). It rests instead on
   > **C-IA1** (the acknowledge's placement at the entry's start, a
   > convention against Figure 5-11's unresolved pre-acknowledge step),
   > **HYP-VPA1** (when the A500 asserts VPA, unsourced) and **CC-11**
   > (the even-clock grid), together with **H-3** (the slot-parity CCK
   > the entry can carry after the acknowledge's anchor) and **H-7**
   > (the poll boundary it starts at), which remain from ADR-0015's list.
   > "H-6 DISCHARGED" is therefore **not** a claim that the entry is
   > cycle-accurate.
   >
   > **Annotation, 2026-11-18 — ADR-0023 A2 (R0563, ratified 2026-11-18).** On "**H-7** (the poll boundary it starts at)": H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.
4. **The video standard is an explicit `am_timing_init` parameter**; the
   machine selects **PAL** through `AM_MACHINE_VIDEO_STANDARD` — confirmed
   by Francesco on 2026-08-22 as the provisional reference configuration
   — until machine profiles (Sec 15.2) absorb it.

   > **DISCHARGED by ADR-0020 (R0394); note added R0398.** Machine
   > profiles arrived and absorbed it: `AM_MACHINE_VIDEO_STANDARD` no
   > longer exists, and the machine selects PAL through
   > `am_machine_profile_a500_pal`. PAL as the reference configuration
   > is unchanged — only the mechanism named here is. This is recorded
   > in ADR-0013 rather than only in ADR-0020 because this project's
   > convention is that an amendment is written in the amended
   > document, and because a ratified decision naming a deleted symbol
   > would otherwise read as false.
5. **The transient-PC registry item is closed at design level, without
   new CPU state; structural confirmation is owed at R0327.** Under A3 no
   participant can observe the CPU between two accesses of the same
   instruction; `pc` remains CPU-owned and is the architectural PC at
   every machine-observable boundary (the one software-visible exposure
   of the internal PC — the Group 0 frame's PC field under ADR-0011's
   disclosed convention — is unchanged by this model and not covered by
   this sentence). ADR-0014's own Gates must confirm, against the
   implemented bus path and traced in code, that no participant reachable
   from the catch-up loop has any path to `am_cpu_t`. Reopen if a
   prefetch queue is ever modelled, if any bus-originated exception (Bus
   Error) is ever modelled, or if ADR-0011's Group 0 pushed-PC convention
   is ever changed.
   [Amended by ADR-0035 A1 (R0586), RATIFIED 2026-12-12 ("a: ratifico (Recommended)"); placed 2026-12-12; FROZEN 2026-12-13 (R0586, his "a: congela e unisci (Recommended)"): the reopen trigger is met for the VALUE half of the queue. Re-read: the held words are CPU-owned state, written and read only inside the bus process in program order; the sentence 'no participant can observe the CPU between two accesses of the same instruction' stands, because no held word is read or written by any other participant and no bus cycle is added or moved (ADR-0035 A1 D7). DMA writes into the words a held queue covers are not tracked (A1, named).]
6. **ADR-0012's composed interrupt entry is re-examined at design level
   and stands; structural confirmation is owed at R0327.** The bus path
   carries no CPU state — participants see bus cycles (time, address,
   direction, size and, if a trace hook is later attached, data), never
   registers; the intermediate SR is never pushed and never read back
   (verified at Gate 2 against `am_cpu_raise_exception` and
   `am_cpu_request_autovector_interrupt`: the pushed value is the
   pre-exception copy, `sr` is modified only after the last push, and no
   call of any kind lies between the composed call's return and the mask
   update). ADR-0014 must re-establish this against the implemented bus
   path, R0324-style, before it ships — ADR-0012's own revisit trigger
   honoured to the letter rather than retired. The "shared internal
   helper" fix ADR-0012 pre-named is not expected to be needed.

## Consequences

- R0325's code change is small and isolated: `am_timing.h/.c` become real;
  `am_machine.h/.c` lose `step_count`, pass the standard, and tick the
  clock; `test_machine_skeleton.c`'s step test reads `timing.cck`; one
  new test suite. Zero diff on `am_cpu.*`, `am_memory.*`, `am_chipset.*`,
  `am_status.h`, `src/hal/**`.
- Every later Machine Timing Release inherits a fixed vocabulary: time is
  CCK; the step is a quiescence boundary; a bus cycle is a grant at a CCK;
  the CPU reports `n(r/w)`.
- `am_timing_init`'s signature changes (it gains the standard); its only
  caller is `am_machine_init`.
- Two bench-test postures coexist deliberately: subsystems tested alone
  (no bus attached — every existing suite) and the composed machine
  (R0325's new suite and later). Neither is a validation mechanism inside
  the model (Sec 15.7).
- The Hz constants exist for documentation and for the future platform
  pacer; a test asserting their values guards against silent edits
  (Sec 7.2).
- What this forecloses: a per-CCK-resumable CPU core (A1). If bus-trace
  evidence ever shows A3's placement convention (H-2) to be insufficient
  for a historically important behaviour, the remedy is CPU-internal —
  per-instruction schedule data and, if the evidence demands it, a
  modelled two-word prefetch queue as CPU execution state (the reopen
  trigger Decision 5 names) — not a change to this ADR's machine-level
  contract: every CPU bus cycle, prefetch included, would still be a
  timed access through the same path. (R0586: realized as ADR-0035 A1, value
  half; every CPU bus cycle, prefetch included, is still a timed access through
  the same path.) The 68000's fetch-ahead is
  documented to exist (Section 8's totals "include instruction fetch";
  Table 8-9's taken `Bcc.B` = 10(2/0) for an instruction with no extension
  word); its omission is a disclosed simplification under Sec 17.6 (S-1
  in the Research record), not a hypothesis under Sec 6.4 — only
  placement is H-2.
- The composed-machine exact-CCK assertions R0325's tests make (one CCK
  per `am_machine_step`) encode clause (i)'s not-yet-driven case and are
  expected to be revised by the Release that implements clauses
  (ii)–(iii); `validation_strategy.md` and the test file's header say so.
- The Research record and the milestone architecture design live in
  R0325's own `docs/` — the project's cite-the-originating-Release
  convention, no repository-structure change (Sec 6.3) — confirmed by
  Francesco at Gate 2.

## Future Implications

- **ADR-0014 (R0327)** decides the timed bus path (C3) under the
  principles fixed in Decision 3 and Alternatives C: Memory's bus
  attachment and its timed/untimed distinction, the arbiter interface
  (even-slot rule only, H-3 — taking the slot parity from Figure 6-9's
  structure, not from the AHRM's inconsistent labels, F-13), the full
  per-CCK participant order, the catch-up loop, the owner of the CPU's
  per-instruction bus-cycle count, `am_machine_step`'s clauses
  (ii)–(iii), the interrupt boundary poll (level 0 until Paula; sample
  point per H-7; autovector acknowledge duration per H-6), the STOP
  state, and obligations (a)–(i) of Alternatives C — closing ADR-0012's
  "both halves together" requirement and performing the structural
  confirmation Decisions 5 and 6 owe. R0327's own Gate 0 should weigh
  splitting the STOP state and poll semantics into R0328 (Roadmap Sec
  10, one concept per Release): ADR-0012 requires STOP exit and polling
  to arrive together, not that they arrive with the bus.
  > **Annotation, 2026-11-18 — ADR-0023 A2 (R0563, ratified 2026-11-18).** On "sample point per H-7": H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.
- **H-6 and H-7** (autovectored interrupt-acknowledge duration and the
  E-clock phase convention — User's Manual Sec 3.7, Sec 5, Appendix B to
  be consulted; the IPL sample point — Figure 5-11) are registered now
  for ADR-0014 to carry; neither affects R0325.
  > **Annotation, 2026-11-18 — ADR-0023 A2 (R0563, ratified 2026-11-18).** H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.
- **R0326** (CPU timing exposure) introduces new CPU execution state
  (`n`, `r`, `w` of the last instruction); its Gate 0 decides whether that
  needs an ADR of its own, and it is a singleton under Gate Model Policy
  rule 13 regardless. It inherits Decision 3(a) (count bus cycles, not
  accessor calls) and 3(c) (a disclosed per-form exception list for
  negative remainders and for tabulated maxima).
- **Interlace** (313/263-line long fields, the LOF bit) and the **NTSC
  long-line phase (H-1)** are revisited by the Custom Chipset milestone's
  Agnus/beam-counter work, through an explicit line-count interface on
  `am_timing_t`, never a hidden flag. — **SATISFIED at R0431 (ADR-0040
  D3/D4), 2026-09-04.** The interface is explicit in all three
  directions: the INPUT is a named setter (`am_timing_set_interlace`);
  the LINE COUNT is the existing §15.7 query `am_timing_lines_per_frame`,
  re-documented as "the CURRENT FIELD's line count"; and the FIELD TYPE
  is a new §15.7 query, `am_timing_field_is_long`, so a caller asks
  instead of inferring. `lof` is therefore not a hidden flag — it has a
  public reader, and the chipset's VPOSR composition uses that reader
  rather than the struct field. **H-1 is NOT discharged**: its phase is
  unchanged and only its carrier moved (a flop, reset 0 — convention
  C-IL4), and under LACE = 0 the flop and the parity are
  indistinguishable because 262 is even, so no beam-counter observation
  this milestone can make reaches the phase. Its trigger narrows to a
  primary-source statement of the phase, or hardware evidence.
- **Machine profiles (Sec 15.2)** absorb `AM_MACHINE_VIDEO_STANDARD` when
  they arrive; the standard then becomes profile data. — **This happened
  at R0394/ADR-0020.** The standard is profile data; the macro is gone.
- **Real-time pacing** against a HAL hardware tick (Sec 14.4, 17.7) is a
  platform-layer Release (first Target-Side-applicable Release since
  R0123); it must consume `timing` and the Hz constants, and must never
  be reachable from `src/machine/`.
- **Bus-cycle tracing** for the Visual68000-style validation track (Sec
  23.2) attaches to the single bus-cycle function ADR-0014 defines.
- **Supersession note:** this ADR supersedes the placeholder definition
  of `am_machine_step` in ADR-0003 and resolves the choice ADR-0006 left
  open; both remain Accepted for everything else they decided.
