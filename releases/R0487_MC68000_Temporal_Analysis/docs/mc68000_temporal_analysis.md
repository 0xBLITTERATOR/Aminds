# R0487 — The MC68000 as a temporal subject

**Research artifact (Roadmap §6) recorded as a release (Manifest §28).
Revision 9 — FROZEN. Eight blind review attempts (`gate2_blind_review.md`:
6 B / 4 M / 11 C; 3 B / 11 C; 1 B / 2 M / 4 C; 2 B / 1 M / 3 C; 1 B / 3 M /
1 C; 2 B / 5 M / 3 C; 4 B / 4 M / 3 C; then PASS WITH CONDITIONS, 1 B / 4 M /
1 C — all verified and applied; the bus-cycle instrument rebuilt on the bus
trace after attempt 1 and given the access class after attempt 6).** The brief's §6 in full: A instruction-stream
decomposition, B execute/commit separation, C temporal windows, D CPU/chipset
separation, E CPU-internal parallelism, F the negative result with its
reasons — and the brief's §8.G three-way classification of every constraint
used. Evidence classes as in R0485/R0486 ([M] [D] [I] [E] [H]); every figure
carries its environment and its run (DTP-4). Sources read at the line before
review (DTP-3 and DTP-4 are register items of
`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §8) and cited below: ADR-0011;
ADR-0013 D2, D3, D5 (with its reopen trigger); ADR-0014 D1, D2, D5; ADR-0015 D4, D5 (iii), D12; ADR-0016;
ADR-0017 D4; ADR-0019 (WITHDRAWN), R0371's release document and its
`docs/research_side_effect_commit_order.md` (F-4); ADR-0035 D1, D2, D3, D4;
`am_machine.c`, `am_memory.c`, `am_bus.c`, `am_bus.h`, `am_cpu.c`,
`am_timing.h` at `63c8e47f`; R0485 §1, §3, §4, §6 (and its
`host_profile_after_r0484.md`), §7.1, E1, Consequence 1.6, 6.1, 6.2; R0486
S2; ADR-0024; `CORRECTNESS_CAMPAIGN_STATE.md` DS-1, DS-2 and DS-3;
`CUSTOM_CHIPSET_MILESTONE_STATE.md:13` (RTF-3's closure);
`PLATFORM_INPUT_MILESTONE_STATE.md` R-PERF3 and the benchmark row (`:208`);
R0486 §4 (the four-plane window); and the measurements of §7, instruments
preserved in `tools/`.

**Benchmark 1**, wherever named below: Francesco's 2026-09-21 criterion *"il
100% fisso sulla demo"* (`PLATFORM_INPUT_MILESTONE_STATE.md:208`) — the demo
at a fixed `ratio=100`, i.e. **1.0×**, on the board; its heaviest phase read
95 after R0481 and **98 with R0484 on the board** (the sitting of
2026-09-22, `PLATFORM_INPUT_MILESTONE_STATE.md:215`: 100, 98, 98, 98 over
t=185–200 s; the host had projected ~100, R0485 6.2), so **its remaining
margin is 2 %** [M, board]. RTF-3's 1.15× is a *different*
criterion — **closed at R0444 and read at 1.25× on the busy guest**
(`CUSTOM_CHIPSET_MILESTONE_STATE.md:13`); R0485 6.2 converts it into a 13.0 %
cost reduction *of the demo's host window*, a comparison RTF-3 was never
measured on — and the two are kept apart below.

---

## 1. What the model's 68000 is — the structure the questions meet

**1.1 [D] The step.** `am_machine_step` (`am_machine.c:219–603`; the IPL
sample at `:283`, presence at `:335–338`, the autovector attempt at `:340`,
the STOP elapse at `:406`): sample the IPL (`am_chipset_ipl`, a pure read of
the level `derive_ipl` last produced), OR the external line, decide presence;
if present, attempt the autovectored entry; else if `cpu.stopped`, **elapse
exactly one colour clock** (`am_bus_elapse(…, 1, …)`, `:406`); else execute
one instruction and settle its boundary. That is ADR-0013 D2's three clauses
in code. **Where in the last bus cycle the IPL is sampled is a convention
still recorded as a hypothesis** — H-7, `am_machine.c:256` (*"unchanged and
still a hypothesis: the sample point within the last bus cycle, Figure 5-11,
is not legible in the sources on hand"*).

**1.2 [D] The instruction.** `am_cpu_execute_instruction` (`am_cpu.c:55882`):
reads the opcode **fresh, with no bus cycle** (`am_memory_prefetch_read16`,
ADR-0035 D1's level-1 realisation), dispatches to one of 1,123 atomic
handlers (`grep -c "^static am_status_t handle_" am_cpu.c`), each of which
performs its operand reads and writes **inline** through
`am_memory_read16/write16` and commits register state as it goes; the
fetch-ahead is one **placement** bus cycle at the tail whose value is
discarded (ADR-0035 D2; one cycle in the level-1 realisation, `am_cpu.c:56043`,
where D4's text speaks of two — noted in §7.1). The handler publishes its
documented `n, r, w` on success (ADR-0014 D1–D2) and the boundary charges the
remainder (ADR-0015 D5). **The documented `r + w` is an upper bound on the
cycles performed, not their count** (ADR-0015 D5(iii): *"the model's real word
cycles never exceed the published `r + w` except for the pre-fault cycles of
a Group-0-consumed execution"*; ADR-0014 D5 class P; ADR-0035's X-P16/X-P6
PARTIAL) — which is why §7 counts granted cycles from the bus trace.

**1.3 [D] The bus cycle is the only place the CPU meets time.**
`am_memory_read16` (`am_memory.c:1062–1085`): `bus_cycle` →
`am_bus_cpu_cycle` (settle the previous cycle's debt; **for an ARBITRATED
access** — chip RAM, the custom registers, and the ratified slow RAM at
$C00000–$C7FFFF ("behind Agnus even though the custom chips cannot use it",
`am_memory.c:131`) — spin the grant loop one CCK at a time until the slot is
even and unclaimed (`am_bus.c:504–505`); an UNCONDITIONED access — the ROM,
the only such storage window (`am_memory.c:138`), and the device placeholders
— proceeds straight to its grant (`:493–499`); an ESYNC access — the CIAs —
derives its own E-cycle duration and settles it in full before the transfer
(`:611` ff.; ADR-0016 D3; ADR-0024); record the new debt — ADR-0015 D4),
**then** `path_word_read`. So the value a read returns
is memory or a register *as left by every participant up to and including
the grant clock's tick* (R0485 §4). A write lands at the same point and is
seen by the next clock's participants (R0485 §7.1).

**1.4 [D] Inside an instruction the CPU is unobservable.** ADR-0013 D5:
*"Under A3 no participant can observe the CPU between two accesses of the
same instruction; `pc` remains CPU-owned and is the architectural PC at every
machine-observable boundary"* — with one disclosed exception, the Group 0
frame's PC field (ADR-0011). **D5 carries a reopen trigger — *"Reopen if a
prefetch queue is ever modelled"* (`0013:301–304`) — and ADR-0035 has since
modelled one at level 1, without an annotation on D5.** The trigger's
substance is checked here rather than assumed: level 1 stores no queue and
reads the opcode fresh (ADR-0035 D1), so no participant can observe a
prefetched word that differs from memory; D5's sentence still holds for the
shipped model. That D5 lacks the annotation is a documentary gap for the CPU
track, noted and not this release's to close. And **the internal timeline is already
collapsed**: decode, effective-address arithmetic and ALU work take no colour
clocks of their own; they are charged as a count at the boundary (R0485
Consequence 1.6). Aminds has, in other words, already deferred the *whole* of
the CPU's internal time to the instruction boundary and pays for it there in
one arithmetic step.

**1.5 [D] What the CPU consumes and produces.** Consumes: its registers and
the prefetch state; **every memory word it reads, at the grant clock** — an
open set, since chip RAM is written by the blitter and the disk at any clock
(R0485 Fact 3.2); every custom register it reads; the IPL at each step's
start; the grant. Produces: register state (unobservable until a boundary);
memory writes and register writes, **each observable by any participant at
the very next colour clock**; the RESET line; and, while it executes, the
advance of time itself (R0485 E1).

---

## 2. Brief §6.A — instruction-stream decomposition, the seven stages

| brief's stage | where it lives in the model | separable from commit? |
|---|---|---|
| instruction fetch | ADR-0035 level 1: a placement cycle at the previous instruction's tail; the **value** read at consume with no bus cycle, overlay-aware, always current | the *placement* is already separated (a timed event); the *value* is deliberately NOT read early: an early read went stale across an overlay dismissal, exposed by the MCL68 suite (ADR-0035 D1) |
| instruction preparation | there is none as a stage: the opcode word goes straight to dispatch | nothing to separate |
| decode | a table dispatch at the handler's entry | it could precede the boundary only on an opcode read early — the same staleness (self-modifying code, DMA into the code stream, the overlay) |
| effective-address preparation | inline in the handler; the `-(An)`/`(An)+` register side effect is **committed by the EA layer immediately after its own access succeeds and never rolled back by a later failure in the same instruction** (ADR-0017 D4, ratified for the layer's forms; four handlers — `ADDX.L/SUBX.L/ABCD/SBCD -(Ay),-(Ax)` — keep the opposite all-or-nothing form, a registered §24.3 debt) | the register file at a fault is **architectural state at the exception-entry boundary** — the guest's **exception handler** reads it directly (the Group 0 frame itself carries SSW, access address, IR, PC and SR, not the registers; the manual documents the frame and is *silent* on the register file's state, R0371 F-4). Which side effects stand at that point is, per the R0371 corpus, **instruction-specific** — `MOVE.L -(An),Dn` commits on a faulting long read, `ADDX.L -(Ay),-(Ax)` does not — and *why* is **undecided**: real microcode divergence or a MAME inconsistency, *"Adopting either reading of why the two differ … would be fabricated knowledge (§6.4)"* (ADR-0019, withdrawn; the corpus is **MAME-microcode-derived**, R0371 §4 "Errors this release made", `:111–113`). A speculative executor would have to reproduce, per form, a pattern the project holds only as a disclosed convention |
| operand preparation | inline reads through the timed path | each read is a placed bus cycle (1.3) |
| execution | the handler body | atomic already |
| architectural commit | interleaved with the above | there is no single commit point to move |

**Finding A [D].** The model has no stage whose separation from commit would
be *new*: fetch placement is already a separate event; internal time is
already collapsed; and the two things a speculative front end would want to
do early — read the opcode, decode it — are exactly the two the record shows
going wrong when done early (ADR-0035 D1's stale lookahead). What remains
would be *validated speculation*: read early, compare at consume, redo on
mismatch — a cost on every instruction to save a table lookup.

---

## 3. Brief §6.B — execute / commit separation

The question is whether an instruction's effects can be computed before the
architectural observation point at which they become visible. In the model
that point is **the next colour clock after each bus cycle** (1.3, 1.5).

| dependency the brief names | in the model | what it does to speculation |
|---|---|---|
| register | handler-local, committed as it goes | a speculative copy would have to be re-committed in each form's own order if a later access faults — the fault decides which side effects stood, per form (ADR-0017 D4; R0371's matrix), and the guest's exception handler reads the register file at that boundary |
| condition codes | same | same |
| memory | every read is *placed*: its value is the memory as of the grant clock; **the blitter and the disk** write chip RAM between any two clocks (R0485 Fact 3.2) | a speculative read is wrong whenever a DMA write lands between the speculated and the granted clock — and on the demo the blitter's code is 14.3 % of host time (R0485 §6; a cost share, not a duty cycle — `blt_tick` runs every clock) and Agnus's claimants — bitplane, copper, blitter together, the instrument does not separate them — take at least 27 % of the heaviest phase's clocks from CPU-eligible slots (§7.1) [M, host] |
| address | EA computed from registers; the side effect committed by the layer after its access | already ordered by ADR-0017 D4 |
| exceptions | raised inside the handler at the faulting access; the register file at exception entry is the intermediate state, observable by the guest's exception handler | any speculation must reproduce the intermediate state at the fault — it may not reorder commits |
| interrupts | sampled once per step, at its start (ADR-0013 D2; `am_machine.c:283`; the exact sample point H-7, a hypothesis) | an instruction executed early would have been sampled against a different IPL: the level derived at the boundary depends on every chipset clock up to it |
| bus-visible operations | every access is a grant at a decided clock (ADR-0013 D3(b)) | the *time* of an access is a function of the chipset's claims at that clock; it cannot be known before the clock is reached |
| read-modify-write (TAS) | eight dispatch rows (`handle_tas` and its seven memory forms, `am_cpu.c:54677–54684`); **the memory forms do a plain read then a plain write** — the indivisible locked cycle is **DS-2**, a registered residual whose trigger ("the Custom Chipset arbiter") has since arrived and is not yet acted on (`CORRECTNESS_CAMPAIGN_STATE.md:410`) | as memory, and a disclosed gap: a locked cycle would bind the CPU to two consecutive grants |
| ordering | R0485 §3's thirteen stages between any two CPU cycles | fixed |

**Finding B [D].** Execute/commit separation would need one of two things
the record does not allow: **rollback** of architectural intermediate state
(the manual describes no rollback and is silent on the register file at
the fault; the guest's exception handler observes it; what stands there is, per form, a
convention this project holds over a MAME-derived corpus and may not
generalise), or **prediction of memory values and grant timing** across
colour clocks that other participants have not yet run. The second is the
CPU/chipset question (§5).

---

## 4. Brief §6.C — temporal windows

**Where the CPU is unobservable [D]:** between two bus cycles of one
instruction (ADR-0013 D5). **What the model already does with that window:**
everything — the whole internal timeline is collapsed into the boundary
charge (1.4). **What a further design could do with it:** nothing more on the
same core. What is charged rather than run is the CPU's *internal* time
(1.4); the window itself is full of clocks that ARE run — the previous
cycle's two owed clocks and every denied clock of the grant loop each enter
`enter_one_cck` with the whole chipset ticking (`am_bus.c:480–485`,
`:504–519`, `:592–594`), and §7.1 measures that **55.6 % of the heaviest
phase's colour clocks are spent inside that loop**, inside instructions. On
another core the window is the interval between two rendezvous with the
bus, and §5.2 measures how long it is.

**Where the CPU is idle [M, host]:** the **STOP state**. On the Kickstart
screen with `Wb13_1.adf` (frames 3500–4500) **99.2 % of steps are STOP
steps**, one colour clock each (§7.1), and the per-step machinery around them
— `am_machine_step`'s entry, `am_chipset_ipl`, the autovector attempt,
`am_bus_elapse` — is **15.6 % of host time** at line-level attribution
(19.1 % at function level, §7.3), while instruction execution proper is
**1.1 %** at either attribution level. That is a host cost of the model's step structure: under STOP the model
runs the whole step machinery once per colour clock to sample the IPL
(`am_machine.c:283`, `:406`) — the question it asks each clock is the one the
hardware also asks (a stopped 68000 still monitors IPL0–IPL2, User's Manual
Section 6 as carried by ADR-0013 D2), but the hardware pays no instruction-
dispatch machinery to ask it; the model does. It is not a lever for benchmark 1
(the demo's two measured phases have **0.0 %** STOP steps, §7.1) and it is not
parallelism; it is recorded because the brief asks where the CPU's idle time
is.

**Finding C [D; the figures M, host].** The CPU's only unobservable window is
already fully spent by the model (internal time collapsed to the boundary);
its only idle window, STOP, costs the model per-clock step machinery that the
real chip does not pay — a same-core cost, not slack.

---

## 5. Brief §6.D — CPU / chipset separation

Today the chipset's time *is* the CPU's debt being paid (R0485 1.5). The
dependency between the two, in colour clocks:

| direction | edge | distance |
|---|---|---|
| chipset → CPU | the **grant**: whether this clock's slot is even and unclaimed by bitplane, copper, blitter — decided after that clock's tick (ADR-0013 D3(b), `am_bus.c:271`) | **0** — the same clock |
| chipset → CPU | the **value**: memory as written by blitter/disk DMA, registers as written by the copper and sprite/audio DMA, up to the grant clock's tick | **0** |
| chipset → CPU | the **IPL** derived at stage m | **≤ 1 instruction** (sampled at the next boundary; the exact point H-7) |
| CPU → chipset | a **register write** (DMACON, BLTSIZE, COPJMP, INTREQ, AUDxDAT, DSKLEN, …) | **1** — every participant reads it at the next clock's stage |
| CPU → chipset | a **memory write** into a copper list, a blitter source, an audio buffer, a bitplane | **1** — the next DMA slot that reads it |
| CPU → machine | the advance of time (1.5) | — |

**5.0 [D] Exact ordering, the brief's sixth property.** Between any two CPU
bus cycles the thirteen stages of R0485 §3 run in their ratified order; a
CPU write lands after the grant clock's tick and before the next clock's
stage a; a CPU read sees everything up to and including that tick. Any
separation must reproduce that interleaving exactly — the same-clock edges
(§3's `bpl_claimed`, `dma_slot_taken`) show the order is decided within a
clock, not merely between clocks.

**5.1 [D] The dependency distance is zero in one direction and one clock in
the other** — the same-clock and next-clock distances R0485 §3 records between
the chipset's own stages (`bpl_claimed` written at h and read at i and j;
`dma_slot_taken` written at a and read at l), now between the CPU and all of
them. The coupling is **historical**: the 68000 and the custom chips share one
bus with slot-level arbitration (AHRM F-6; ADR-0013 D3), the chips are
memory-mapped, and DMA writes the memory the CPU reads.

**5.2 [M, host] How often the coupling is exercised.** Granted CPU bus
cycles, counted from the bus trace (`AM_BUS_TRACE_CYCLE` records, R0396's
instrument; zero dropped), over the colour clocks elapsed (§7.1):

| workload | CCK / step | granted cycles per CCK | per second (50 frames/s) | access class | of which custom-register reads | clocks stolen by Agnus claimants (`steal_wait`) / odd-slot grid clocks (`waits`) |
|---|---|---|---|---|---|---|
| Capricorn One, heaviest phase (9250–10250) | 13.32 | **one per 6.11** | **579,000** | 100.0 % ARBITRATED (2,500 ESYNC) | 14.4 % (VPOSR/VHPOSR 5.6 %, DMACONR 8.8 %) | **26.8 % stolen** / 28.8 % grid |
| Capricorn One, four-plane phase (7000–9000; the window's provenance is R0486 §4 — the last eight of twelve `$4000` windows) | 10.80 | **one per 4.07** | **871,000** | 100.0 % ARBITRATED (16,467 ESYNC) | 3.6 % (VPOSR/VHPOSR 3.5 %) | 17.1 % stolen / 18.3 % grid |
| Kickstart screen, `Wb13_1.adf` (3500–4500), 99.2 % STOP | 1.05 | one per 47.6 | 74,000 | **45.7 % ARBITRATED, 53.5 % UNCONDITIONED (ROM), 0.8 % ESYNC** — half its grants never enter the arbiter | 0.3 % | 0.05 % stolen / 0.16 % grid |

Two facts, both measured here and not inherited:

- On the demo **the CPU is granted the bus every four to six colour clocks
  — 580,000 grants per second of Amiga time in the heaviest phase (the one
  the board reads below 100) and 870,000 in the four-plane phase (which the
  board reads at 100).** About one grant in seven in the heaviest phase is a read of
  a chipset register (VHPOSR, DMACONR — the polls R-PERF3 disassembled for
  the *later* raster-wait phase, t = 315–500 s, are present here too but are
  not the majority); the rest are chip-RAM accesses.
- **At least a quarter of the heaviest phase's colour clocks are
  CPU-eligible slots taken by Agnus's DMA claimants while the CPU had an
  access pending** — 19.0 M `steal_wait` clocks out of 70.8 M; the counter
  runs only inside the grant loop (`am_bus.c:561–564`), so slots claimed while
  no CPU access was pending are not in it and 26.8 % is a lower bound on the
  claimed share; the claimant is bitplane, copper or blitter, which
  `steal_wait` counts together (*"PER-THIEF ATTRIBUTION IS DEFERRED"*,
  `am_bus.h:366`). The 20.4 M odd-slot clocks the grant loop also spins are
  **the grid, not a refusal** (`am_bus.c:583–586`) and are not counted as
  contention here. The CPU is DMA-contended exactly where the machine is
  slow.

For a CPU on another core each grant needs the chipset's state at that clock
(the value) and the chipset's claims at that clock (the grant); each CPU
write must be visible to the chipset at the next clock. Speculating a
register read is wrong precisely when the poll is about to succeed;
speculating a grant is wrong whenever a claim lands on a CPU-eligible slot,
which in this phase is more than a quarter of all clocks.

**5.3 [D] The two shapes a separation could take, and what each costs.**

- **Lockstep rendezvous** — the chipset core advances one clock, the CPU
  core asks for its grant and value, per bus cycle: one round trip per
  4–6 CCK, i.e. every **1.15–1.72 µs of Amiga time** (4.07 and 6.11 CCK at
  `AM_TIMING_CCK_HZ_PAL` = 3,546,895 Hz — a documentation constant the
  machine never uses in its own arithmetic, `am_timing.h:52–58`). A cross-core
  hand-off on the A72 is of the order of tens to a hundred nanoseconds each
  way [E — the class of the hardware; **Release E measures it**]; a round
  trip of 40–200 ns against an interval of 1,150–1,720 ns is **2–17 %** of
  the interval spent synchronising before any work is done (and both sides
  stall, since the dependency is bidirectional), and the chipset side would also *wait* for the
  CPU's writes (distance 1) before advancing the next clock — the dependency
  is bidirectional, so neither side runs ahead.
- **Speculation with rollback** — run the CPU ahead on a snapshot of memory
  and registers, replay the chipset, detect conflicts. The conflict set is
  every DMA write to a word the CPU read, every register the CPU read that
  changed, and every grant that would have fallen on a different clock (which
  moves *every later* placement); with claims stealing 27 % of all clocks (more than half of the
  CPU-eligible even slots) and a poll in one grant of seven, a conflict is the
  *expected* outcome. And the CPU's own
  writes feed the chipset at distance 1: the copper list, the blitter's
  source, the audio buffer — the chipset cannot be replayed until the CPU's
  writes for those clocks are final, which is the lockstep again.

**Finding D [D].** CPU/chipset separation fails on the dependency *distance*
(0/1 clock, historical) and on the dependency *density* on the workload that
matters (a grant every 4–6 clocks, a quarter of all clocks stolen from the
CPU by DMA claimants — measured), before any platform cost is counted. The
strongest counterexample (brief §13) is the demo's own heaviest phase: a CPU
that is granted the bus 580,000 times a second and loses a quarter of the
clocks between to DMA.

---

## 6. Brief §6.E — CPU-internal parallelism

**What the CPU's host cost is [M, host].** Demo heaviest phase: the "68000
side" group ≤ 10.5 % of host time (R0485 §6 / `host_profile_after_r0484.md`)
— a group that includes `am_machine_step`, `am_bus_elapse` and
`am_chipset_ipl` (the symbols of §4's STOP loop, though on the demo they run
no STOP steps: the 10.5 % is the demo's, the 15.6–19.1 % the Kickstart
screen's — two workloads, not one figure counted twice) and the memory
accessors the DMA engines share. Kickstart screen: instruction execution **1.1 %** (§7.3). Inside the
instruction: a table dispatch, a handler of a few dozen operations, one to
four bus cycles. There is no per-cycle internal state to pipeline (1.4), no
queue to drain, no micro-operation stream: **the model's 68000 is already
the cheapest form it can take — one function call per instruction whose
only time is its bus cycles.**

**The bound [D from M, host; I for the board].** By Amdahl, an infinitely
fast CPU side would shorten the demo's heaviest phase by **at most 10.5 % on
the host** (1 / (1 − 0.105) = 1.117×), and that only if the group's whole
share were the CPU's, which it is not. The host→board proxy is ~5.2 with the
board compute-bound inside L1 (R0485 6.1), so the share is expected to
transfer approximately [I] — not exactly, and the bound is a host bound.
Against the two criteria: benchmark 1's remaining margin is **2 %** [M,
board], so a CPU-side lever is *not* excluded by the ceiling alone — it is excluded by
§§1–5, which find no CPU-side work that is deferrable or parallelisable at
all: the group's cost *is* the bus-cycle path and the step machinery, not a
computation that could move. RTF-3's 1.15× needs 13.0 %, above the ceiling.

**Finding E [D; the bounds M, host].** There is no CPU-internal parallelism
to have: the model's 68000 is one call per instruction with no per-cycle
internal state. Its host share is workload-bound and the two figures use two group
definitions: **≤ 10.5 % on the demo** (R0485's "68000 side" group, an upper
bound that includes the shared memory accessors; benchmark 1's workload),
where §§1–5 leave nothing that could be moved; **16.7–20.2 % on the Kickstart
idle screen** (§7.3's STOP loop + instruction execution only — under R0485's
wider group it would be higher), of which 13.5 % of host time is the STOP-step
machinery (`am_machine_step` + `am_chipset_ipl` +
`am_cpu_request_autovector_interrupt`, §7.3) — a same-core cost on a workload
already at 1.15–1.26× (R-PERF1), and the one CPU-side lever this release
finds, registered under C6, not parallelism.

---

## 7. Measurements made for this release [M, host]

Instruments in `tools/` (a harness over the public machine API and the bus
trace; no `src/` change; base commit `63c8e47f`). Kickstart 1.3, the demo
and `Wb13_1.adf` read in place; host build `-O2`.

**7.1 Steps, STOP steps, granted bus cycles, register reads, grant-loop
clocks** (`run_cpucnt.c`). A STOP step is a step that advanced exactly one
CCK with the CPU stopped before and after it (the waking interrupt-entry
step is therefore not counted as one). Granted cycles are `AM_BUS_TRACE_CYCLE`
records, drained after every step, zero dropped. *(Revision 1 counted the
documented `r + w` instead and over-counted by 3–11 %, ADR-0015 D5(iii)'s
upper bound — the review caught it. The gap is the known **level-2
residual** of the prefetch model: the documented counts include
fetch-ahead reads a two-word queue would perform and level 1 — one tail
placement cycle, `am_cpu.c:56043`, no stored queue — does not: DS-1's list is
**X-P1** (Bcc taken), **X-P8/X-P9** (BRA.B/BSR.B), **X-P11** (JMP/JSR),
**X-P15** (the reset read gap — discharged by ADR-0035 D3 and outside every
measured window, so no part of this gap) and **X-P16** (interrupt entry,
where the shipped model does not refill — ADR-0024 A1's annotation,
`0035:141–148`); RTS/RTR/RTE are in ADR-0035 D4's taken-control-flow enumeration without a
DS-1 number; DBcc's expired-loop third read is D4's own **X-P10**, *"NOT a
generic target flush"* (`0035:158–163`), not in DS-1's list; the members
that produce the measured gap are X-P1/8/9/11 and X-P16, plus DS-3 and
X-P10;
Francesco's scope decision, `CORRECTNESS_CAMPAIGN_STATE.md:409` DS-1,
ADR-0014 D5 class P. MOVEM's extra documented word is a *separate* residual,
**DS-3 / X-P12, "NOT prefetch"** — the transfer loop's own behaviour
(`CORRECTNESS_CAMPAIGN_STATE.md:411`; ADR-0035 `:31–35`) — and contributes to
the same gap for a different reason. Attempt 2's reviewer confirmed the gap
per opcode. Nothing new is opened here.)*

| window | CCK | steps | CCK/step | STOP steps | granted cycles | per CCK | ARBITRATED / UNCONDITIONED / ESYNC | custom reads | VPOSR/VHPOSR | DMACONR | custom writes | parity waits | steals |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| demo 9250–10250 | 70,824,015 | 5,318,016 | 13.32 | 0 (0.0 %) | 11,588,315 | 1 / 6.11 | 11,585,815 / 0 / 2,500 | 1,664,200 (14.4 %) | 649,428 | 1,014,772 | 614,747 | 20,381,381 | 19,014,189 |
| demo 7000–9000 | 141,648,020 | 13,117,777 | 10.80 | 0 (0.0 %) | 34,827,167 | 1 / 4.07 | 34,810,700 / 0 / 16,467 | 1,239,765 (3.6 %) | 1,226,298 | 0 | 137,431 | 25,967,660 | 24,215,466 |
| KS screen 3500–4500 | 70,824,000 | 67,611,200 | 1.05 | 67,102,032 (99.2 %) | 1,487,608 | 1 / 47.6 | 679,676 / 796,108 / 11,824 | 5,008 (0.3 %) | 1,000 | 0 | 12,572 | 114,711 | 36,297 |

Per second at 50 frames/s: 579,416 / 870,679 / 74,380 granted cycles.

**7.2 The demo's CPU share** is R0485 §6's / `host_profile_after_r0484.md`:
68000 side ≤ 10.5 % of 14.32 s sampled (the group's definition there).

**7.3 The Kickstart screen's host profile** (`run_guest_perf` at `-O3 -g
-pg`, frames 3500–4500, two merged passes, **556 samples of 10 ms, 5.56 s
sampled including `_init`**; the full `gprof -p` and `gprof -l` outputs are
in `tools/`). Two attributions are given because they differ where a callee is
inlined: function level charges the inlined code to the caller, line level to
its source function — **except** that the memory-accessor rows are split by
inlining site at both levels (`resolve_cycle @6e1c0` and `path_word_read
@6e26c` sit inside `am_memory_storage_read16`, the engines' accessor;
`resolve_cycle @6bc8c` inside the CPU's `timed_byte_read`), which is why the
storage and instruction rows read the same at both levels. That moves the engines out of `am_chipset_tick`
(27.2 % → 6.5 %) and, for the STOP-loop row, `enter_one_cck` out of
`am_bus_elapse` (0 % → 3.4 % at line level; `am_bus_elapse` 5.6 % → 2.2 %),
which is the whole of that row's 19.1 % → 15.6 % difference.

| group | line level (5.57 s) | function level (5.56 s) |
|---|---|---|
| Denise (`den_*`) | 35.0 % | 36.5 % |
| **the STOP-step loop** (`am_machine_step`, `am_bus_elapse`, `am_cpu_request_autovector_interrupt`, `am_chipset_ipl`) | **15.6 %** | **19.1 %** |
| — of which the step machinery alone (`am_machine_step` + `am_chipset_ipl` + `am_cpu_request_autovector_interrupt`, without `am_bus_elapse`) | 13.5 % | 13.5 % |
| `am_chipset_tick` self + `derive_ipl` | 6.5 % | 27.2 % (engines inlined) |
| `enter_one_cck` + timing (without `settle_debt`) | 7.4 % | 4.0 % |
| bitplane DMA | 9.9 % | (inlined) |
| disk (drive idle) | 4.8 % | (inlined) |
| sprite DMA | 3.2 % | (inlined) |
| copper | 2.3 % | (inlined) |
| `am_memory_storage_*` (the DMA engines' accessor, with `resolve_cycle` and `path_word_read` inlined into it — gprof's call counts for the SAME window, frames 3500–4500 over the two merged passes: 41.4 M from the engines against 3.0 M `am_bus_cpu_cycle` = 2 × 1,487,612, against §7.1's 1,487,608 granted cycles — four more per pass, the difference not analysed here (a window-edge effect of the two instruments' different start points is the likely reason [H]); `moncontrol(0)` stops arc recording as well as sampling, so the counts are windowed too — revision 7 said otherwise and was wrong) | 2.3 % | 2.3 % |
| **instruction execution** (`am_cpu_execute_instruction`, `handle_*`, `am_cpu_set_a7`, `am_bus_cpu_cycle`, `am_bus_instruction_boundary`, `settle_debt`, the CPU-side memory entry points) | **1.1 %** | 1.1 % |
| sprite helpers outside `spr_tick` (`spr_slot_owner`, `spr_vstart`) | 0.7 % | (inlined) |
| CIA, audio, serial, blitter | 2.1 % | 1.1 % |
| `_init`, `main`, libc (outside the model) | 8.8 % | 8.6 % |
| unclassified | 0.2 % | 0.2 % |

---

## 8. Brief §6.F — the negative result, and the three-way classification

**The 68000 offers no useful deterministic temporal parallelism, inside or
around it.** The brief's §9 questions for the CPU:

| § 9 | answer |
|---|---|
| 1 input event | every bus cycle's grant clock; the IPL at every step |
| 2 consumes | registers; memory at the grant clock (open set); the IPL; the grant |
| 3 produces | memory and register writes; register state; time |
| 4 first observed | a write: the next colour clock, by any participant |
| 5 earliest deadline | **the next colour clock** |
| 6 safe work before the deadline | none beyond what is already collapsed into the handler |
| 7 what invalidates pending work | any DMA write to a word the CPU will read; any register change; any claim that moves a grant |
| 8 what forces observation | every bus cycle |
| 9 what forces synchronisation | every bus cycle (grant + value), every CPU write (distance 1) |
| 10 an immutable history? | no: the CPU's inputs are the machine's live state at each clock |
| 11 a deterministic function of that history? | of the *whole* machine's history, yes — which is the serial model |
| 12 atomic publication? | writes are already atomic per bus cycle |
| 13 worst-case slack | **zero** (the grant is decided at its own clock) |
| 14 does the HAL preserve it | there is no CPU-side slack for the HAL to preserve or destroy. What Release E receives from this release are two **costs** the execution boundary would meet — the grant cadence (5.2) and the STOP-step loop (§4) — and one **estimate** to replace with a measurement (the cross-core hand-off, 5.3) |

**Classification of every constraint used (brief §8.G):**

| constraint | class | source |
|---|---|---|
| one bus, slot-level arbitration, the grant decided at its clock | **historical** | AHRM F-6 as carried by ADR-0013 D3; the model's grant loop |
| memory-mapped custom registers read and written by both sides at any clock | **historical** | the address map, ADR-0016 |
| DMA (blitter, disk) writes memory the CPU reads; Agnus claimants take CPU-eligible slots (≥ 26.8 % of the heaviest phase's clocks while an access is pending) | **historical** | R0485 Fact 3.2; ADR-0016; `steal_wait`, `am_bus.h:366`, `am_bus.c:561–564` |
| interrupts sampled between instructions | **historical**, with the sample point inside the last bus cycle a **hypothesis (H-7)** | User's Manual 6.3.2 as carried by ADR-0013 D2; `am_machine.c:256` |
| the register file at an exception entry is architectural state the guest's exception handler observes (no rollback exists) | **historical** | R0371 `research_side_effect_commit_order.md:92–95, 108–112` (the manual documents the frame, is silent on the registers, and states the processor cannot in general recover from an address error) |
| **which** side effects stand at a fault, per form | **Aminds convention** over a MAME-derived corpus; the historical reading undecided | ADR-0017 D4; ADR-0019 (withdrawn); R0371 |
| TAS performed as a plain read then a plain write | **Aminds residual** (DS-2), trigger arrived, not acted on | `CORRECTNESS_CAMPAIGN_STATE.md:410`; ADR-0015 D12 |
| the CPU's internal time collapsed to the boundary | **Aminds architectural** — it *removes* CPU-internal work | ADR-0013 D3 (A3); R0485 1.6 |
| the opcode value read at consume, never early | **Aminds architectural**, chosen against a measured staleness defect | ADR-0035 D1 |
| the CPU driving time — *"the CPU initiates clock advance … while Timing owns the clock — initiation is not ownership"* (D3(d)) | **Aminds architectural** — a structure, not a constraint: a chipset-driven loop with the CPU as a participant would carry the same zero-distance edges | ADR-0013 D3(d) |
| the STOP state stepped once per clock through the full step machinery | **Aminds architectural** — a same-core host cost (15.6–19.1 % of host time on the idle screen; the IPL sampling itself is historical, the per-clock dispatch machinery is the model's), not a coupling; not on benchmark 1's path | §4, §7.3; ADR-0013 D2 |
| *(not a constraint of the three-way but a bound on them all)* the Amdahl ceiling on any CPU-side lever: ≤ 10.5 % of host time on the demo, 16.7–20.2 % on the Kickstart screen | **a measured bound, host**, outside the historical / Aminds / execution classification; transfers to the board approximately [I] | §6; §7.3; R0485 §6, 6.1, 6.2 |
| cross-core round-trip cost at a 1.15–1.72 µs cadence | **execution** — reached only after the historical constraints have decided the outcome; the figure an estimate for E | 5.3 [E] |

**Why the stronger readings were rejected.** *"Run the CPU on one core and
the chipset on another"* fails on distance and density (§5); *"decode
ahead"* fails on ADR-0035's staleness and buys a table lookup; *"execute
ahead and roll back"* fails on the 68000's visible intermediate state — held
here as a per-form convention — and on a workload where a conflict is the
expected case. None is an execution or HAL limitation.

**What this release hands on.** To D: the CPU's zero-distance edges are the
*other end* of every chipset participant's edges to it — a participant is
separable only if its edges to the CPU are the coarse ones (R0486 S2), and
this release supplies the CPU side of that test. To E: the grant cadence (5.2), the STOP-step cost (§4) and the
hand-off estimate to measure (5.3). To G: **the CPU is Class A — immediate
causal — on the historical constraints alone**, with the host Amdahl bound as
the ceiling on any CPU-side lever whatever its class.
