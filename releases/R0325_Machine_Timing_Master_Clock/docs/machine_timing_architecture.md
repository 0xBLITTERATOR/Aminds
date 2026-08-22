# Machine Timing — Architecture Design

**Scope:** the whole Machine Timing milestone (Roadmap v1.3, Sec 9:
"Reconstruct the historical timing model of the Amiga. This milestone
establishes deterministic execution based on historical timing rather
than processor frequency."). R0325 implements its first slice.
**Status:** DRAFT for Gate 2 — Architecture Review (Fable, per the
design-phase model override in `CLAUDE.md`). Becomes the milestone's
reference design on Francesco's approval; its normative decisions are
carried by ADR-0013 (and by the per-Release ADRs it schedules).
**Ground truth:** `research_machine_timing_ground_truth.md` (same folder);
findings are cited as F-n, hypotheses as H-n.
**Date:** 2026-08-22

---

## 1. What this design must achieve, in the Manifest's own words

- "Aminds uses the Amiga Color Clock (CCK) as the fundamental timing
  reference for machine execution. [...] The host processor clock does
  not define Amiga time. The Amiga timing model defines execution."
  (Sec 17.2)
- "A CCK event represents a fundamental machine timing transition.
  Higher-level hardware events must be derived from this timing model."
  (Sec 17.3)
- "When multiple hardware events occur, their ordering must be explicitly
  modeled. [...] Event priority and synchronization rules must be
  documented." (Sec 17.5)
- "Memory behavior includes: address mapping; access rules; timing;
  hardware visibility; contention behavior." (Sec 18.1)
- "Chip RAM access must respect historical Agnus arbitration behavior.
  [...] Bus contention must be calculated deterministically according to:
  chipset configuration; DMA enable state; machine profile." (Sec 18.3)
- "The CPU subsystem must expose timing information required by: bus
  arbitration; DMA scheduling; interrupt handling. Instruction execution
  must not advance independently from the global machine timing model."
  (Sec 20.3)
- "The CPU does not own the bus permanently. Aminds must model: CPU bus
  access; DMA stealing; chipset priority; unavailable bus cycles."
  (Sec 20.4)
- "The HAL must never contain Amiga hardware behavior. It only provides
  access to the physical platform." (Sec 14.4) — and "hardware tick
  retrieval" is listed there as a HAL responsibility.
- Accuracy must be classified — cycle / event / functional — and
  justified (Sec 17.6). Decisions follow the priority order Historical
  Fidelity → Architectural Correctness → Maintainability →
  Reproducibility → Performance → Development Convenience (Sec 7.3).

Two ADRs already bind this milestone's first move:

- **ADR-0003:** "The Machine Timing milestone must produce a new ADR
  redefining what `am_machine_step` means once the CCK-based clock
  (Manifest Sec 17.2) exists."
- **ADR-0006:** the first Machine Timing Release that defines the machine
  tick "must either (a) make `am_machine_step` call
  `am_cpu_execute_instruction` (or its timing-aware successor) under
  explicit clock control, or (b) introduce a differently-named
  machine-level function for 'advance by one instruction' while leaving
  `am_machine_step` to mean something else."

And ADR-0004/ADR-0005 left the Machine Bus deferred "no later than the
first Release in the Custom Chipset milestone that gives Agnus/DMA a
genuine reason to also access Memory, or to contend with the CPU for it" —
a trigger this design reaches *earlier* than they expected, for a reason
they did not anticipate (Sec 6 below).

## 2. Where the codebase actually stands (read, not assumed)

- `am_timing_t` and `am_chipset_t` are `{ int initialized; }` placeholders
  (R0002). `am_machine_t` owns `cpu`, `memory`, `timing`, `chipset` and a
  placeholder `unsigned long step_count` that `am_machine_step` increments;
  its only consumer is `tests/machine/test_machine_skeleton.c`.
- The CPU is complete for this milestone's purposes: 1,165 dispatch rows,
  every handler an atomic C function `(cpu, memory, opcode)` that performs
  its Memory accesses inline and returns `am_status_t`; exception entry
  (`am_cpu_raise_exception`, `am_cpu_raise_address_error`), and the
  interrupt-entry primitive `am_cpu_request_autovector_interrupt`
  (R0324/ADR-0012) all exist, **none wired into any loop** (ADR-0006's
  deliberate isolation).
- `am_cpu.c` makes 1,273 direct `am_memory_read8/16/32`/`write8/16/32`
  calls on code lines (269 / 630 / 180 reads, 185 / 5 / 4 writes; 1,292
  when comment mentions are counted), plus ≈900 calls through ADR-0011's
  four `data_*` wrappers. Only computed-address
  word/long *data* accesses go through ADR-0011's four `data_*` wrappers;
  opcode fetches, extension words, vector reads and exception-frame
  pushes call `am_memory_*` directly — by ADR-0011's own design (they can
  never fault on alignment).
- `am_memory_t` is a flat 1,024-byte interim store (R0003) with no map;
  the Memory System milestone (after Machine Timing in the Roadmap) adds
  the real map. The only region that exists is historically chip RAM.
- `src/hal/rpi4/main.c` (R0123) prints a banner and echoes UART input; it
  has "no connection of any kind to aminds_machine". No HAL interface
  header exists yet.
- Host tests: 88 suites, 19,169 checks, all driving `am_cpu_t` /
  `am_memory_t` directly on the bench (never through `am_machine_t`).

## 3. The time model

### 3.1 One clock, one unit

The machine has exactly one clock: a monotonic **CCK counter** owned by
`am_timing_t` (Sec 15.6: timing state needs one owner; the timing
subsystem is the one ADR-0003 created for it). Its unit is the colour
clock (F-1). All other time is *derived*:

- 68000 clock periods = 2 × CCK, exactly (F-1). The CPU's documented
  timings (F-10) are even numbers of clocks in every table, so every
  instruction's duration is an integral number of CCK; a single 4-clock
  bus cycle is 2 CCK; a single wait state is 1 clock = ½ CCK but, because
  Agnus' slot grid moves in CCK, waits only ever come in whole CCK (F-9,
  H-3).
- Beam position: `hpos` (0 … line length − 1), `vpos` (0 … lines per
  frame − 1), `frame`, advanced by the tick from two constant tables:

  | | PAL | NTSC |
  |---|---|---|
  | line length | 227 | 227 (short) / 228 (long), alternating — phase per H-1 |
  | lines per frame (non-interlaced) | 312 | 262 |
  | CCK per frame | 70,824 | 59,605 |
  | CCK Hz (documentation constant) | 3,546,895 | 3,579,545 |

- Interlace (long fields of 313/263 lines) is Agnus state (LOF) and is
  *not* modelled until the Custom Chipset milestone; the timing subsystem
  will then gain an explicit, documented line-count override — not a
  hidden hook now (Sec 4.6: no speculative generality).

### 3.2 No frequencies inside the machine

Nothing in `src/machine/` ever multiplies or divides by a frequency. The
Hz values are documentation constants (and tests assert them as such) so
that the platform layer can later pace the machine (Sec 11); the machine's
own behaviour is purely a function of CCK counts (Sec 17.2's "the host
processor clock does not define Amiga time" holds by construction — there
is no path for it to).

### 3.3 Video standard is a machine-profile parameter

The Manifest puts "timing characteristics" in the machine profile
(Sec 15.2) and names neither PAL nor NTSC anywhere; the Roadmap's scope is
"Amiga 500 OCS", which shipped in both. The timing subsystem therefore
takes the standard as an explicit `am_timing_init` parameter, carries
**both** AHRM constant sets, and is tested for both. Until the machine
profile mechanism exists, `am_machine_init` selects one through a single
named machine-level constant, **PAL**, recorded as provisional — see ADR-
0013 and "Open decisions" (Sec 14). Changing it is a one-line edit; the
constant exists precisely so the choice is visible and owned rather than
buried.

## 4. The execution model — how the CPU participates in CCK time

This is the milestone's central decision. Three models were compared.

**Model A — machine-driven per-CCK loop with a resumable CPU.** The
machine ticks CCK by CCK; the CPU is a bus-cycle state machine that can
suspend inside an instruction while waiting for DTACK. Mirrors the
hardware literally.
*Against:* every one of the 1,165 handlers would have to be rewritten as a
micro-operation sequence — a rewrite of the validated core, the opposite
of Smallest Correct Change (Sec 6.5). And it buys no fidelity the sources
can support: the placement of bus cycles inside an instruction is exactly
what Section 8 does not give (H-2), so Model A would be executing
*invented* micro-schedules at great cost.

**Model B — instruction-granular, chipset advanced per instruction.** The
CPU executes an atomic instruction, reports its clock count, the machine
then advances the chipset by that many CCK.
*Against:* a CPU write to a chipset register that happens at clock 14 of a
20-clock instruction is applied at clock 0 (or 20); a read of a beam
counter is likewise mis-timed by up to an instruction. That is a fidelity
defect the Manifest's first priority forbids choosing for convenience
(Sec 4.2).

**Model C — CPU-driven, bus-synchronised, with lazy chipset catch-up.**
The CPU executes an atomic instruction *exactly as today*, but every CPU bus cycle it makes (a 16-bit word transfer; a 32-bit access is
two) is a **timed bus cycle**: the machine advances one CCK at a time —
Timing first, then every clocked participant in AHRM priority order, the
68000 last — and at each CCK asks the arbiter, with the chipset's state as
of that CCK, whether the access may complete there; the first such CCK is
the grant, and only then is the access performed. A grant is a per-CCK
decision, never a prediction. The
instruction's remaining bus-idle clocks (n − 4(r+w), F-10) are charged at
its end. The chipset is always *at or behind* the CPU's current CCK and
is caught up to it at every bus access and at every instruction boundary,
so every chipset-visible CPU effect (a register write, a register read)
is applied at the CCK of the bus cycle that carries it — the same
observable timeline Model A would produce, at the granularity the sources
actually support.
*For:* Historical Fidelity equal to Model A for everything the primary
sources define; Architectural Correctness — a single ordered timeline,
every participant observes every CCK (Sec 17.5), no accidental ordering
(Sec 16.4); Maintainability — zero handler changes; Reproducibility —
purely sequential, deterministic; Performance — no per-CCK polling of an
idle CPU. Its one approximation is H-2 (placement of internal cycles, no
prefetch queue), which is a *data* limitation of the sources, refinable
later as CPU-internal per-instruction schedule data without touching the
machine, bus, or chipset architecture.

**Decision: Model C.** This is the architecture the rest of this document
assumes.

### 4.1 What "an instruction" means to the machine under Model C

The CPU's registers have architectural meaning only at instruction
boundaries; mid-instruction they are transient. Model C makes that
transient state *structurally* unobservable to the machine — no
participant can run "between" two accesses of the same instruction except
through the bus, and the bus hands participants only `(cck, address,
direction, size)`, never CPU state. This settles the deferred registry
item "PC ownership / transient state (`instruction_pc`/`next_pc`)" whose
trigger is "the Release that opens the Machine Timing milestone": **no
such fields are needed.** `pc` stays CPU-owned and, thanks to the
handlers' commit-only-on-success discipline, is always the architectural
PC at every boundary the machine can observe. Recorded in ADR-0013.

It also discharges ADR-0012's re-examination trigger ("a per-access cycle
or bus-cycle accounting model (Machine Timing)"): the intermediate SR
inside `am_cpu_request_autovector_interrupt` remains unobservable, because
the bus path carries no CPU state and the frame push's bus cycles only
ever see address/data. Recorded in ADR-0013.

## 5. The machine step (ADR-0003's mandated redefinition)

Under Model C the machine has three kinds of moments: CCKs in which the
CPU is not executing (not yet driven by the step, in the stopped state
after STOP, or halted — the 68000's own processing states; there is no
"idle between instructions" state on a running 68000), exception-
processing sequences, and instructions — each of the latter two spanning
an integral number of CCK. Therefore:

> **`am_machine_step` advances the machine by the smallest amount of
> machine time after which the whole machine is again in a consistent,
> observable state. A step begins at an instruction boundary, or with no
> CPU executing, and is exactly one of: (i) one CCK, when the CPU is not
> executing — not yet driven by the step, in the stopped state, or
> halted; (ii) the CCK-exact duration of one exception-processing
> sequence (User's Manual Table 8-14), when an exception is recognised at
> the boundary at which the step begins — pending interrupts are sampled
> at the start of a step (Section 6.3.2), never left recognised-but-
> unprocessed between steps, and a stopped CPU leaves the stopped state
> through exactly this clause; (iii) otherwise, the CCK-exact duration of
> one instruction, bus waits included. In every case time advances only
> through one-CCK ticks, and which clause applies is a function of
> machine state, never of the caller.** (ADR-0013, Decision 2.)

Properties, all of which R0325 already satisfies in the degenerate (no
CPU wired) case and later Releases preserve:

- Time only ever advances through `am_timing_tick` — one CCK at a time,
  every participant seeing every CCK in order. A step spanning 20 CCK is
  20 ticks, not one jump.
- After every step the machine is quiescent: chipset caught up to the
  clock, CPU at an instruction boundary; the next step begins by sampling
  pending interrupts.
- Which clause applies is a function of machine state (not driven /
  stopped / halted / executing), never of the caller.
- One single one-CCK advance point — the timing tick followed by every
  participant in a fixed, documented order — serves both clause (i) and
  the bus's catch-up loop; that is the mechanism by which Sec 17.5 is
  met, and R0325's `am_machine_step → am_timing_tick` is its first
  incarnation.
- `step_count` disappears: `timing.cck` is the historical count of machine
  time. A "steps taken" count would have no historical meaning and is
  deliberately not kept.
- Frame-driven consumers (display, audio, the real-time pacer) never use
  the step as their unit; they derive from `timing` (frame/line
  boundaries) — Sec 17.3's "higher-level hardware events must be derived
  from this timing model."

This is ADR-0006's option (a) — `am_machine_step` drives the execute
primitive under clock control — with the clarification that one step is
not always one instruction. A convenience `am_machine_run_until_cck` /
`am_machine_run_frame` may be added by the Release that first needs one
(Sec 4.6); R0325 adds none.

## 6. The timed bus path — where time attaches to a Memory access

Every CPU access must be timed, including the ~1,000 that do not go
through ADR-0011's `data_*` wrappers (opcode and extension-word fetches,
vector reads, frame pushes). Three placements were considered:

- **Convert every `am_memory_*` call site in `am_cpu.c` to a bus call**
  (≈1,300 sites, plus the handler signature). Rejected: a campaign the
  size of the Address Error rollout to rename a call, with no behavioural
  gain over the chosen option.
- **Hook only the four ADR-0011 wrappers.** Rejected: misses the majority
  of bus cycles; a model that times operand accesses but not opcode
  fetches is not a bus model.
- **An explicit bus attachment on `am_memory_t`, consulted by the CPU's
  bus-cycle accesses before the storage access.** Chosen. The machine
  attaches its bus at `am_machine_init` (asserted by a test); a
  `am_memory_t` with no bus attached (every existing bench test) behaves
  exactly as today. The attachment times CPU bus-cycle accesses only: an
  untimed storage path exists for DMA participants (whose slot the
  arbiter has already granted), for test seeding, and for observation
  (Sec 15.7) — ADR-0014 decides its form.

Why the third is architecturally *right*, not merely cheap: the Manifest
itself lists "timing" and "contention behavior" under *memory* behaviour
(Sec 18.1), and on the real machine the stall *is* a property of the
memory region being accessed — Agnus withholds DTACK for chip/slow RAM
and never for ROM/fast (F-8). The address decode that will one day know
the region (Memory System milestone) is in exactly this layer. The CPU
keeps calling Memory directly, so ADR-0005's CPU↔Memory boundary is
preserved; what changes is that Memory now *delegates the timing of each
access* to an attached bus — an explicit, documented relationship
(Sec 16.3), not a hidden one. Host tests that drive `am_memory_t` with no
bus attached are the bench-test posture ADR-0006 established, not a
validation mechanism inside the machine model (Sec 15.7).

The attached bus exposes one operation to Memory:

```
grant_cck = am_bus_cpu_cycle(bus, address, is_write, size)
```

which (1) advances the machine clock one CCK at a time — Timing first,
then every clocked participant in historical priority order, the 68000
last — (2) asks the arbiter at each CCK, with the chipset's state as of
that CCK, whether the access may complete there, stopping at the first
CCK at which it may (the grant), and (3) returns. Memory then performs the
storage access. The timed unit is the 16-bit bus cycle; a 32-bit access
is two calls to this operation, each separately granted. The bus therefore owns:
the **arbiter** (slot-class table + dynamic DMA state, Sec 18.3 — empty of
DMA channels until the Custom Chipset milestone populates it; initially
only the 68000's even-slot rule, H-3), and the **catch-up loop** that
advances the chipset. State ownership stays clean: Timing owns the clock,
Memory owns storage and (later) the map, Chipset owns DMA/register state,
the Bus owns arbitration policy and the CPU's "time debt" bookkeeping.

This is the Machine Bus ADR-0004/ADR-0005 deferred. Its trigger arrives
earlier than they predicted because the first contended resource turned
out to be *time*, not data: even with a single actor, every access needs
a grant CCK. ADR-0014 (R0327) decides the mechanisms under ADR-0013's
principles, and must settle the obligations (a)–(i) listed in ADR-0013's
Alternatives C: the form of the timed/untimed distinction; the meaning of
`const am_memory_t *`; the full per-CCK participant order; the word order
of a 32-bit access's two cycles (Figure 2-6); the step's contract on a
mid-instruction handler failure; the always-attached composed machine;
the single owner of the per-instruction bus-cycle count; breaking the
Memory → Bus → Chipset → Memory module cycle explicitly; and the reset
sequence's own bus cycles, subsystem reset order and initial slot phase.

Not in scope of the bus path: data routing (Memory keeps it), the 68000's
BR/BG/BGACK protocol (the Amiga does not use it — F-6), and TAS's
indivisible cycle (the AHRM says it cannot fit; modelling what Agnus does
with it is Custom Chipset research).

## 7. CPU timing exposure (Sec 20.3)

The CPU must state what each instruction costs. The source gives `n(r/w)`
per instruction form (F-10). Design:

- `am_cpu_t` gains **execution-state** fields (Sec 15.6 lists "execution
  state" under the CPU's ownership) describing the *last executed
  instruction*: its documented `n`, `r`, `w`. The handler (or the table
  row) supplies them; `am_cpu_execute_instruction` publishes them.
- Reconciliation with the bus path: each *word* bus cycle the handler
  actually makes (a 32-bit access is two) has already advanced the clock
  by 2 CCK + waits when it happened. At instruction end the machine
  charges the documented remainder, `n − 4·(word bus cycles actually
  made)`, as bus-idle CCK, so the total charged is exactly the documented
  `n`. A negative remainder (STOP: 4(0/0) documented, two reads performed)
  is a per-form data defect R0326 must resolve and disclose, never clamp
  silently; tabulated maxima (DIVS/DIVU) are charged as a recorded
  convention. Host tests for R0326 assert per instruction that the word
  bus cycles actually made equal the documented `r + w`, with a disclosed
  per-form exception list — turning Section 8 into a second, independent
  check on every handler's Memory-access discipline (an instruction that
  reads a word twice would fail it).
- Flow-control instructions are where the real CPU's prefetch shows (a
  taken `Bcc.B` is 10(2/0): two reads at the new target, where our model
  fetches one opcode word and no extension word). The *total* `n` is
  still charged exactly; only placement differs — H-2 applies, and the
  totals-level claim stays exact.
- Exceptions use Table 8-14 the same way; the interrupt entry's
  acknowledge-cycle duration is carried as H-6.

**Accuracy classification this yields (Sec 17.6):** instruction *totals*
(where the tables give an exact value; maxima are a recorded convention)
and the *placement* of boundary events — **cycle-accurate** per the
documented tables; the placement of bus cycles and idle clocks inside an
instruction — and therefore the number of even-slot phase waits an
instruction incurs on a contended bus and the exact CCK of its boundary
there — and exception-entry duration (Table 8-14's Interrupt figure
assumes a four-clock acknowledge; the Amiga's autovectored acknowledge is
VPA/E-clock synchronised — H-6) — **event-accurate** (order preserved,
exact CCK approximate) pending bus-trace evidence (H-2, H-3, H-6, H-7).
Stated in every affected Release's `accuracy_classification.md`.

## 8. Interrupts (closing what ADR-0012 left to this milestone)

At the start of every step — the same CCK as the previous instruction's
boundary, after its time is charged and the chipset caught up — the
machine:

1. reads the interrupt level the chipset currently presents on IPL2–IPL0
   (the placeholder chipset presents 0 until Paula exists — F-11's
   "pending" semantics are a chipset-side fact, since the request *is*
   the level being held);
2. calls `am_cpu_request_autovector_interrupt` with it, honouring
      `out_taken`; a taken interrupt is its own step (clause ii), charged per
   Table 8-14 through the same bus path (its frame pushes and vector read
   are bus cycles already; the remainder is charged as idle; the
   acknowledge cycle's duration is H-6);
3. implements STOP's "halt until interrupt" half: a CPU in the stopped
   state is not offered an instruction; each step samples first and is
   then either one CCK (clause i) or the exception entry that leaves the
   stopped state (clause ii) — exactly the Release ADR-0012 said must
   "close both halves together";
4. level-7 transition detection needs the previously presented level —
   owned by the **bus/poll**, not by `am_cpu_t` (ADR-0012 left the choice
      open; the sampler is the machine's, so the sample history is too);
   the sample point relative to the instruction's last bus cycle
   (User's Manual Figure 5-11) is H-7.

Exception priority arbitration (Table 6-3) is scheduled with the interrupt
wiring Release, since that is the first moment two exceptions can be
simultaneously pending.

## 9. Chipset participation (interface only; Custom Chipset fills it)

A clocked participant is anything advanced by `am_timing_tick` through the
bus's catch-up loop. Agnus (DMA channels, Copper, blitter), Denise and
Paula will each be one. The interface they need from this milestone is
fixed now and small: the current CCK, `hpos`/`vpos`/line-length/frame
from Timing; and, for the arbiter, the per-slot owner class for the
current `hpos` plus the dynamic enables (DMACON/BLTPRI) — F-4/F-5/F-6/
F-7 as data. Nothing in Machine Timing presumes the chipset's internals.

## 10. Determinism and observability

- All timing state is plain integers in `am_machine_t`; two machines fed
  the same inputs are `memcmp`-identical after any number of steps (the
  skeleton suite already asserts this property for init/reset and will
  for steps).
- A bus-cycle trace hook (Sec 23.2 — must not alter timing) is the
  natural home for the Visual68000-style validation track; it is *not*
  added by this milestone (Sec 4.6), but the bus path is designed so that
  adding it later touches one function.

## 11. The HAL boundary and real-time pacing

The machine never reads a host clock. "50Hz/60Hz display timing" (Sec
17.7) is met by the **platform integration layer** pacing calls to
`am_machine_step` against a HAL "hardware tick" (Sec 14.4 names "hardware
tick retrieval" as a HAL responsibility; on the reference board that is a
BCM2711 timer, per ADR-0002's datasheet reference). The pacer uses the
documentation constants of Sec 3.2 to convert "one PAL frame = 70,824
CCK" into a deadline; the machine's *behaviour* is identical whether it is
paced or run flat-out on a host (Sec 17.2). Consequently:

- `src/machine/` contains no HAL include, no host-time call — in this
  milestone and forever (Sec 14.3).
- No HAL interface is introduced by Machine Timing; the pacer and the
  HAL tick belong to the Release that first connects `am_machine_t` to
  the board (Historical Boot territory, or an explicit bare-metal
  Release), which is also the first Release since R0123 whose validation
  is Target-Side-applicable.
- Performance (Sec 7.3, fifth priority) will matter then, not now;
  nothing in this design precludes batching the catch-up loop later
  behind the same interface.

## 12. Release sequence (proposal; each gets its own Gate 0)

| Release | One new architectural concept | Scope |
|---|---|---|
| **R0325 — Master Clock (CCK)** | The CCK master clock and `am_machine_step`'s historical meaning (ADR-0013). | `am_timing_t` real (counters, standards, tick); `step_count` removed; `am_machine_step` = one CCK (idle case); **no CPU wiring**; zero diff on CPU/Memory/Chipset/HAL. |
| R0326 — CPU Instruction Timing Exposure | The CPU publishes `n(r/w)` per executed instruction (Sec 20.3). | Section 8 data attached to handlers/rows; host tests per form against the tables *and* the actual-access-count check; still no wiring (ADR-0006 posture). Likely batched per family under the Optimization Protocol; the mechanism Release is a singleton. |
| R0327 — Timed Bus Path and CPU Wiring | The Machine Bus as the timed access path (ADR-0014, resolving ADR-0004/0005), and `am_machine_step`'s clauses (ii)–(iii). | Bus attachment on Memory; arbiter with the even-slot rule only (H-3); catch-up loop; CPU runs under the step; interrupt boundary poll with level 0; STOP state — its Gate 0 to weigh splitting STOP state + poll semantics into R0328 (one concept per Release). |
| R0328+ | Interrupt wiring details (level-7 edge, priority arbitration), `am_machine_run_*` helpers, and whatever Gate 0 of each finds. | Where the Custom Chipset milestone begins is the slot-class table with real DMA channels. |

## 13. ADR plan

- **ADR-0013** (this design phase; Proposed → Accepted on approval): the
  CCK master clock as sole time source; `am_machine_step`'s definition;
  Model C as the execution model; video standard as a profile parameter
  with the provisional PAL reference; closure of the transient-PC item;
  ADR-0012's re-examination.
- **ADR-0014** (R0327): the timed bus path and Memory's bus attachment —
  resolving ADR-0004/ADR-0005's deferred Machine Bus.
- **R0326's Gate 0** decides whether CPU timing exposure needs its own ADR
  (new CPU *state* is introduced — Gate Model Policy rule 13 applies
  regardless).

## 14. Open decisions for Francesco — resolved at Gate 2 (2026-08-22)

1. **Reference video standard = PAL** (Sec 3.3) — **confirmed** as the
   provisional reference configuration; both standards remain implemented
   and tested.
2. **Placement of milestone-wide documents** — **confirmed**: this design
   and the research record stay in R0325's `docs/` (the project's
   "cite the originating Release" convention; no repository-structure
   change, Sec 6.3).
3. **Gate 3 model for R0325** — **decided: Opus via
   `gate-new-mechanism-implementation`** (ordinary Gate Model Policy rule
   13; the design-phase override ends at Gate 2).

## 15. Traceability (design element → Manifest)

| Element | Manifest |
|---|---|
| CCK counter as sole time source; no host time in the machine | 17.2, 17.3, 14.3 |
| Every participant sees every CCK in order; explicit priorities | 17.5, 16.4 |
| Timing of an access delegated by Memory to the bus | 18.1, 18.2, 18.3, 20.4 |
| CPU publishes n(r/w); instruction never advances on its own | 20.3 |
| Accuracy: totals cycle-accurate, placement event-accurate | 17.6, 4.2, 6.4 |
| Timing owns clock/beam; CPU owns execution state; Bus owns arbitration | 15.6, 16.2, 16.3 |
| Bench tests with no bus attached are not part of the machine model | 15.7 |
| Pacing in the platform layer against a HAL tick | 14.4, 17.7 |
| Video standard as a machine-profile parameter | 15.2, 15.3 |
| Research before Release; hypotheses recorded, never promoted silently | Roadmap 6; 6.4, 7.2 |
