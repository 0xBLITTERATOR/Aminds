# Aminds Bare-Metal Multi-Core Execution Architecture

**Version 1.3 — revised 2026-08-26 against the repository state at R0398.**

## Status

**Proposed Architecture — not yet an ADR.**

This document defines a proposed multi-core execution architecture for Aminds on the Raspberry Pi 4 reference platform.

It is subordinate to:

1. Aminds Development Manifest;
2. accepted Architectural Decision Records;
3. the current Release Documents and their Technical Specifications.

Where a conflict exists, the higher-priority governing artifact prevails.

Per the project's own precedent (R0383: *"an ADR would be written by the
release that acts on it, not by the one that asks"*), the ADR
corresponding to Sec. 25 is authored by the first release that
implements any part of this architecture — and per the rule R0398
introduced, its **independent architecture review precedes its freeze**.

### Changelog

**v1.3 (2026-08-26).** Six corrections from a re-review of v1.2, four
of them to v1.2's own additions: Sec. 4.3 names the interim physical
reference and de-hardcodes the performance figure into a dated
citation; Sec. 4.5 added (thermal margin — the governor's own wait
time as the margin signal); Sec. 5.1 resolves the generic-timer
ambiguity against Sec. 4.3; Sec. 6.1 gains the reverse watchdog (who
watches Core 0); Sec. 9 gains the published-data-only observation
rule; Sec. 10.1 fixes the replay baseline at cold boot.

**v1.2 (2026-08-26).** Seven architectural additions, no removals:
Sec. 4.3 Real-Time Governor (who owns the rate of machine-time
advancement); Sec. 4.4 the two-physical-clocks problem (display vs
audio drift, adaptation never in machine time); Sec. 5.1 Core 0
platform-interrupt isolation; Sec. 6.1 the non-blocking invariant and
overrun accounting (R0387 S-5 discipline applied to workers); Sec. 10.1
deterministic replay (the event queue as a reproducible session log);
Sec. 21 worker introduction re-ordered by risk (diagnostic worker
first); Sec. 23 gains savestate quiesce, reference-configuration
permanence, and the shared-resource interference measurement — the
last of which corrects an overstatement in the v1.1 review: core
budgets are decoupled logically, not physically, because L2 and DRAM
remain shared.

**v1.1 (2026-08-26).** Baseline updated to R0398: Memory System closed,
Correctness Campaign closed, no Roadmap milestone open. Stages 1–4 of
Sec. 21 marked COMPLETE with release citations; Sec. 22 demonstrator
marked SATISFIED AND EXCEEDED by R0362 + R0374/R0375. Sec. 12.1 Fast
RAM example corrected against the settled A500 machine configuration.
Sec. 16 split between CIA-A and CIA-B TOD sources, flagged for source
verification. Sec. 18 gains the publication-boundary question
(machine-visible pixel effects, collision state). New Sec. 3.1 mapping
this document onto the ADRs and the post-R0398 prompt campaign
(Roadmap v1.4). Validation instruments named in Sec. 23.

**v1.0.** Original proposal, written while the Memory System milestone
was active.

---

# 1. Purpose

This architecture defines how Aminds may use the four ARM64 cores of the Raspberry Pi 4 without changing the fundamental execution model of the reconstructed Amiga machine.

The purpose is not to divide the Amiga into four independently executing machines.

The purpose is to use parallel ARM64 execution where it is safe while preserving:

- deterministic machine execution;
- a single authoritative machine timeline;
- deterministic event ordering;
- historical hardware relationships;
- reproducibility;
- clear separation between the Virtual Amiga Machine and the physical platform.

The governing principle is:

> **Aminds is one machine. Multi-core execution is an implementation resource.**

---

# 2. Architectural Context

Aminds is developed as a deterministic virtual reconstruction of the Amiga 500 OCS architecture.

The Raspberry Pi 4 is the reference bare-metal platform.

The Raspberry Pi 4 must remain below the Aminds machine architecture.

The ARM64 processor cores are not architectural equivalents of Amiga chips.

Therefore this architecture explicitly rejects the following model:

Core 0 = one part of the Amiga
Core 1 = another independently timed part
Core 2 = another independently timed part
Core 3 = another independently timed part

The correct model is:

                   AMINDS VIRTUAL MACHINE
                             |
                             v
                     MASTER MACHINE TIME
                             |
          +------------------+------------------+
          |                  |                  |
          v                  v                  v
       MC68000             CHIPSET          MACHINE I/O
          |                  |                  |
          +------------------+------------------+
                             |
                    DETERMINISTIC EVENTS
                             |
                             v
                    EXECUTION ARCHITECTURE
                             |
          +------------------+------------------+
          |                  |                  |
        Core 0             Core 1             Core 2/3
          |                  |                  |
   Primary Machine      Presentation       Peripheral /
      Execution          Workers           Diagnostic
                             |
                             v
                            HAL
                             |
                             v
                    Raspberry Pi 4 Hardware

No ARM64 core owns an independent Amiga timeline.

---

# 3. Architectural Baseline

This proposal builds on the architecture already implemented before this document.

The following completed architectural work is treated as existing and must not be replaced by this proposal:

- Machine Foundation (R0001);
- Machine Skeleton (R0002);
- CPU Architecture (R0003–R0324);
- Machine Timing (R0325–R0353);
- Memory System (R0354–R0358);
- the Correctness Campaign (R0359–R0398), closed — including the
  reference-corpus and MCL68 oracles, the direct dispatch index
  (ADR-0018), machine profiles (ADR-0020), and the bus trace
  instrument (R0396).

As of R0398 **no Roadmap milestone is open**. The Custom Chipset
milestone is prepared (R0397) and its opening is Francesco's decision.

This proposal does not reopen completed CPU Architecture, Machine
Timing, Memory System or Correctness Campaign decisions. In
particular, the prefetch decision of 2026-08-26 — prefetch **will** be
implemented, with its trigger placed before the Blitter release — is a
Core 0 machine-model matter and is entirely unaffected by this
architecture: the prefetch model, when it arrives, lives inside the
authoritative execution domain like every other CPU behaviour.

It defines only how already-established machine execution may later use the available ARM64 cores.

---

## 3.1 Relationship to the ADRs and to the post-R0398 planning

This document does not stand alone. Its place among the existing
decisions is:

- **ADR-0004 / ADR-0005 (deferred abstractions).** The project's
  standing precedent is that an abstraction is not built before a real
  caller exists. Sec. 21's staging conforms: no worker infrastructure
  is built before the release that needs it.
- **ADR-0008 (HAL boundary, interface deferred).** ADR-0008's own
  trigger designs the abstract HAL interface at the first release that
  gives a core component a reason to call a platform service — most
  likely Paula's audio output. **This document is an input to that
  Gate 2**: the HAL interface must be designed aware of whether frame
  and audio submission may cross a core boundary (buffer ownership,
  publication semantics, Sec. 11 and Sec. 13), even if its first
  implementation is single-core. Designing it single-core-only and
  reworking it later is exactly the rework ADR-0008 accepted for
  `uart0_*` and should not be repeated for a richer interface.
- **ADR-0013 / ADR-0014 / ADR-0015 (master clock, timing exposure,
  timed bus path).** Sec. 4 preserves their authority untouched.
  `am_machine_step` and the CCK remain the sole machine-time engine,
  on Core 0.
- **ADR-0020 (machine profiles).** Profiles are Core 0 machine-model
  configuration; nothing here interacts with them beyond Sec. 12.1's
  corrected memory examples.
- **Roadmap v1.4 (post-R0398 prompt campaign).** The planned Roadmap
  revision places a **Platform Output** capability before Denise and
  carries ADR-0008's trigger at Paula. Sec. 21's Stage 5 is the
  architecture for that Platform Output work; Stage 6 aligns with the
  Paula trigger. This document should be cited there as the
  architecture input.

---

# 4. Single Master Machine Time

## 4.1 Authority

Aminds has exactly one authoritative machine timeline.

The master timing model already established by Machine Timing remains authoritative.

The fundamental machine time reference remains the Amiga Colour Clock.

Conceptually:

                  CCK
                   |
                   v
             am_machine_step()
                   |
                   v
          Deterministic Machine State
                   |
       +-----------+-----------+
       v           v           v
      CPU         DMA       Devices
       |           |           |
       +-----------+-----------+
                   v
             Next Machine State

The introduction of multi-core execution must not introduce:

- a second master clock;
- display-driven machine timing;
- audio-driven machine timing;
- host scheduler-driven machine timing;
- Raspberry Pi timer-driven machine execution.

---

## 4.2 Physical Time

Physical Raspberry Pi timers may be used by the HAL for:

- presentation pacing;
- audio output;
- input sampling;
- physical peripheral communication;
- diagnostics.

Physical time must not redefine historical machine time.

The relationship is:

Virtual Machine Time
        |
        v
Machine State
        |
        v
HAL Output Scheduling
        |
        v
Physical Time

Never:

Physical Time
        |
        v
HAL
        |
        v
Machine Time

except where a historically external input must enter the machine through an explicitly defined deterministic event boundary.

---

## 4.3 Real-Time Governor (v1.2)

Manifest Sec. 17.7 makes real-time execution part of historical
fidelity. Sec. 4 of this document forbids every physical clock from
defining machine time. Between the two sat an omission: **nobody owned
the rate at which machine time advances.** Today the machine model runs
free of any pacing, at whatever multiple of real Amiga speed the most
recent run of the frozen R0375 method reports (7.45x **at that
release** — a dated provenance, not a standing figure; the current
value is whichever measurement the per-component cadence has produced
last). Real-time behaviour requires a governor, and this section
places it.

- **The governor lives on Core 0.** At a defined coarse boundary — per
  scanline or per frame, chosen and measured by the implementing
  release — Core 0 compares elapsed machine time against a HAL
  physical-time reference and **waits when ahead**.
- **Physical time gates the rate of advancement. It never defines
  machine-time semantics.** The CCK count of any machine event is
  identical with the governor on or off; only wall-clock placement
  changes. This is the precise reading of Sec. 4 that keeps Sec. 17.7
  satisfiable.
- **When behind — overload — machine time is never skipped.** No CCK is
  dropped, no event reordered. The machine falls behind real time;
  presentation and audio absorb the consequence under Sec. 6.1's
  overrun policies; and the shortfall is **counted and reported**, never
  silent.
- **Placement in the plan:** the governor becomes meaningful when the
  machine has externally observable time — the natural release is the
  one that gives Agnus its beam counter. Before that it has nothing to
  pace against.
- **Interim physical reference (v1.3).** Sec. 4.4 assigns the choice of
  the pacing reference to the Platform Output ADR — which, in the
  planned order, arrives *after* the beam-counter release. The governor
  therefore starts against an **interim reference: the ARM generic
  timer counter** (`CNTPCT_EL0`/`CNTFRQ_EL0`, the same source R0375's
  measurement already uses). The Platform Output ADR may later replace
  the reference; it may never change what the reference means — the
  rate is gated, the semantics are not.

---

## 4.4 The Two Physical Clocks (v1.2)

A named hard problem, stated now so no release discovers it late: the
display pixel clock and the audio DAC clock are **independent physical
oscillators**, and neither matches the machine's 1x rate exactly. A
system cannot phase-lock to both. Emulators historically resolve this
by letting one of them drive emulation speed — which Sec. 4 forbids in
both directions.

The admissible shape is therefore:

- the Real-Time Governor paces against **exactly one** physical
  reference, chosen by the Platform Output ADR;
- the other domain absorbs the relative drift through **bounded
  adaptation inside its own worker** — frame repeat/drop policy on the
  video side, resampling-ratio micro-adjustment on the audio side —
  and **never through machine time**;
- every adaptation event is counted and reported (Sec. 6.1).

A PAL nuance belongs with this: the Amiga's PAL field rate is close
to, and not guaranteed identical to, a modern display's exact 50.000
Hz. Whether the platform emits custom display timing derived from the
machine's own VSYNC, or converts with periodic frame repetition, is a
**preservation decision** (Manifest Sec. 1.5, "native refresh
synchronization where required") owned by the Platform Output ADR —
and the exact historical rate is to be taken from the AHRM at that
point, not asserted here.

---

## 4.5 Thermal Margin (v1.3)

The Raspberry Pi 4 reduces its clock under sustained thermal load. A
governor that paces to 1x **masks** shrinking headroom: the machine
keeps perfect time while the margin above it silently erodes, and the
first visible symptom is the worst one — falling below 1x.

Two rules close this:

- **The governor's own wait time is the margin signal.** How long
  Core 0 waits at each pacing boundary *is* the real-time margin,
  measured continuously and for free. It is published like any other
  Sec. 6.1 counter, and a fall below a declared threshold is a
  disclosed condition, not a surprise.
- **Thermal state is platform telemetry**, read through the HAL by a
  secondary core (Sec. 9), never by Core 0. Cooling requirements and
  clock policy are platform decisions for the Platform Output work;
  what this architecture requires is only that the erosion be
  **visible before it matters**.

---

# 5. Core 0 — Primary Machine Execution Domain

Core 0 is the authoritative execution domain of the Virtual Amiga Machine.

It owns progression of deterministic machine state.

Its responsibilities include:

- MC68000 execution;
- machine event dispatch;
- memory access through the established Memory System;
- DMA arbitration;
- chipset timing;
- Copper execution;
- Blitter execution;
- deterministic interrupt state;
- deterministic device state transitions;
- progression of the Master Machine Time.

Future device models such as:

- Agnus;
- Denise timing state;
- Paula register and DMA semantics;
- CIA behavior;

remain logically part of the machine model even when some derived processing is delegated to worker pipelines.

Core 0 remains authoritative for their historical state.

Core 0 is therefore:

> **the sole authority for advancing Aminds machine state.**

---

## 5.1 Core 0 Platform-Interrupt Isolation (v1.2)

On bare metal, physical interrupts are the one mechanism by which the
platform can consume Core 0 cycles at moments the machine did not
choose. Machine **determinism** is not at risk — machine time is
virtual — but the **real-time margin** becomes jittery and
unmeasurable, and Sec. 4.3's governor cannot honour a deadline whose
budget fluctuates invisibly.

Rule: **Core 0 services no physical device interrupts.** All platform
device IRQs are routed to secondary cores through interrupt-controller
affinity. Core 0 learns of external events only by consuming the
deterministic event queue at machine-chosen boundaries; if measurement
ever proves polling insufficient, a single explicitly specified
inter-core signal may be added by its own release, with its cost
measured.

**The one named exception (v1.3), resolving this section against
Sec. 4.3:** the **per-core ARM generic timer** is Core 0's own
architectural resource, not a platform device, and sits outside this
prohibition. The governor may wait either by polling the counter or on
the core's own timer event — the implementing release chooses by
measurement and states the choice. Nothing else is exempt.

The current single-core implementation (R0123 onward) predates this
rule; the rule binds from the first SMP release onward.

---

# 6. Worker Execution Principle

Secondary cores may perform work derived from an already-established machine state.

They must not independently advance machine time.

A worker may receive:

Machine State Snapshot

or:

Immutable Work Description

and produce:

Derived Output

The worker result must not retroactively alter the historical machine state from which it was produced.

The general model is:

                    CORE 0
          Authoritative Machine State
                         |
                         | publish
                         v
                 Immutable Work Item
                         |
            +------------+------------+
            v            v            v
          Core 1       Core 2       Core 3
            |            |            |
         Video        Audio/I/O    Diagnostic/
         Output                    Future Worker
            |            |            |
            +------------+------------+
                         v
                       HAL

Secondary cores consume machine state.

They do not become alternative machine authorities.

---

## 6.1 The Non-Blocking Invariant and Overrun Accounting (v1.2)

**Core 0 never waits for a worker.** Not for a buffer to free, not for
a consumer to catch up, not for a health check. Backpressure
terminates inside the worker domain as **defined degradation**: the
video worker drops the oldest published frame, the audio worker
applies its specified underrun policy, the diagnostic worker drops
trace records. A worker that misses its deadline degrades **output**;
it must be structurally impossible for it to degrade **history**.

Every degradation event is **counted, and the count reported
unconditionally — including when it is zero.** This is R0387's own
S-5 discipline (*"a dropped case leaves the denominator, so every
percentage above it is quietly wrong"*) applied to workers: a silent
frame drop makes every fluidity claim above it quietly wrong.

Worker health follows the same shape: each worker publishes a
liveness counter; Core 0 reads it at a machine boundary; a stalled
worker is a **disclosed platform fault** surfaced through diagnostics,
never a silent absence and never a reason for Core 0 to stall.

**The reverse watchdog (v1.3) — who watches Core 0.** Core 0 publishes
its own liveness counter at each machine boundary; the diagnostic
worker (Sec. 9) monitors it. On a stall, the diagnostic worker
**reports** — through UART and any available channel — and does **not**
reset or mutate machine state: a hung authoritative domain is
preserved for diagnosis, exactly as a frozen release preserves its
evidence. Whether the platform then restarts is a platform policy for
its own release; automatic destruction of the state that would explain
the hang is never that policy.

---

# 7. Core 1 — Presentation Pipeline

Core 1 may execute the presentation pipeline.

Its responsibilities may include:

- consuming completed or safely published video state;
- framebuffer generation;
- pixel conversion;
- display scaling;
- HDMI output preparation;
- presentation synchronization through the HAL.

Core 1 does not own:

- the Amiga beam position;
- the Amiga vertical timing;
- the Amiga horizontal timing;
- the machine VSYNC event;
- the machine Colour Clock.

Those remain machine concepts determined by Master Machine Time and the relevant device models.

Therefore:

Master Machine Timing
        |
        v
Video Device State
        |
        v
Published Presentation Work
        |
        v
Core 1
        |
        v
Video HAL
        |
        v
Physical Display

The physical display must follow the machine.

The machine must never follow the physical display.

---

## 7.1 Presentation Lag

The Presentation Pipeline may lag behind the authoritative machine by a bounded implementation-defined amount.

Such lag is acceptable only when:

- machine state remains deterministic;
- presentation does not modify historical machine state;
- input latency remains within project requirements;
- output buffering is explicitly defined;
- validation confirms reproducible behavior.

Presentation latency is a platform execution property.

It is not part of the historical machine model unless explicitly represented by the reconstructed hardware behavior.

---

# 8. Core 2 — Peripheral Processing Pipeline

Core 2 may execute peripheral processing work.

Potential responsibilities include:

- audio sample generation from authoritative Paula state;
- audio output buffering;
- physical input processing;
- serial communication support;
- storage transfer preparation;
- other HAL-facing processing.

Core 2 does not own Paula timing.

Core 2 does not independently generate Amiga DMA events.

Core 2 does not independently generate Amiga interrupts.

The correct relationship is:

Master Machine Time
        |
        v
Authoritative Device Model
        |
        v
Published Peripheral Work
        |
        v
Core 2
        |
        v
HAL Output / Input Processing

For example:

Paula Machine Semantics
        |
        v
Authoritative Sample Events
        |
        v
Audio Work Buffer
        |
        v
Core 2
        |
        v
Audio HAL
        |
        v
Physical Audio Device

The completion of a physical audio buffer must not itself create a historical Amiga interrupt.

Historical interrupts originate from historical machine semantics.

---

# 9. Core 3 — Platform and Diagnostic Worker

Core 3 is reserved for platform-support and diagnostic responsibilities.

Its initial use must remain minimal.

Possible responsibilities include:

- asynchronous physical input acquisition;
- UART diagnostic capture;
- trace output;
- logging;
- development instrumentation;
- future storage transfer assistance;
- future external peripheral communication.

Core 3 does not directly mutate the Virtual Amiga Machine.

External events are delivered through deterministic event queues.

The model is:

Physical Hardware
        |
        v
Platform Driver
        |
        v
HAL
        |
        v
Timestamped / Ordered External Event
        |
        v
Deterministic Machine Event Queue
        |
        v
Core 0
        |
        v
Virtual Amiga Machine

This preserves the distinction between:

- asynchronous physical reality;
- deterministic virtual machine execution.

**Observation is published-data-only (v1.3).** Manifest Sec. 15.7
permits inspection of machine state; Sec. 11 of this document forbids
unspecified access to owned memory. The resolution: a diagnostic
worker observes the machine **only through data Core 0 has published**
— trace records, counters, snapshots — and never by reading memory the
authoritative machine currently owns. Live cross-core reads of machine
memory would be unsynchronized by construction and would turn
observation into the hidden coupling Manifest Sec. 16.3 prohibits.

---

# 10. Deterministic Event Boundary

Every event crossing from a secondary core into the authoritative machine domain must pass through a deterministic event boundary.

Events must not directly modify:

- CPU registers;
- chipset registers;
- interrupt state;
- DMA state;
- CIA state;
- machine timing state.

Instead:

Worker / HAL
       |
       v
External Event
       |
       v
Ordered Event Queue
       |
       v
Defined Machine Boundary
       |
       v
Core 0
       |
       v
Machine State Transition

Every event must have a defined:

- source;
- event type;
- ordering rule;
- machine visibility rule;
- processing boundary.

Where physical arrival time cannot be reproduced exactly, the architecture must define when the event becomes visible to the virtual machine.

The virtual machine never depends directly on ARM64 scheduling order.

---

## 10.1 Deterministic Replay (v1.2)

The event boundary yields, almost for free, the single most valuable
capability this architecture can hand to the Historical Validation
milestone: **recording the ordered event queue — each event with its
machine-time visibility stamp — makes any interactive session exactly
reproducible.** Same initial machine state, same event log, same
machine history, bit for bit; to Core 0, a replayed queue is
indistinguishable from a live one by construction.

This turns interactive-software validation from anecdote into
regression: a session played once by a human becomes a frozen test
with a golden output (the R0375 method) and, where warranted, a golden
bus trace (R0396). A game that boots, plays and behaves today can be
proven to boot, play and behave identically after every future
release.

Requirements: the event-record format is versioned and frozen like any
other release artifact; recording must not alter machine execution
(Manifest Sec. 23.2); and replay fidelity is itself a Sec. 23
validation property from the first release that implements it.

**The replay baseline is cold boot (v1.3).** A recorded session starts
from machine reset with the log capturing every event from that point;
the pair (machine configuration, event log) is then complete and
self-contained, with no dependency on the savestate mechanism.
Savestate-anchored replay may be added once savestates exist — and the
anchoring savestate then becomes part of the frozen test artifact.

---

# 11. Inter-Core Communication

Inter-core communication must use explicitly defined ownership.

Shared mutable state is prohibited unless its ownership and synchronization semantics are explicitly specified.

The preferred communication model is:

Single Producer
       |
       v
Published Immutable Buffer
       |
       v
Single Consumer

or:

Single Producer
       |
       v
Ordered Ring Buffer
       |
       v
Single Consumer

The implementation must define:

- ownership before publication;
- publication barrier;
- consumer visibility;
- buffer reuse rules;
- overflow behavior;
- backpressure behavior.

No worker may write into memory currently owned by the authoritative machine without an explicitly specified ownership transfer.

---

# 12. Memory Architecture Separation

Three distinct memory concepts must remain separate.

## 12.1 Virtual Amiga Memory

Examples, per the settled reference configuration (A500 OCS, 512 KB
Chip RAM + 512 KB Slow RAM at $C00000, Kickstart 1.3):

- Chip RAM;
- Slow RAM (A501);
- ROM window and reset overlay;
- custom register address space;
- CIA pages.

These belong to the Virtual Amiga Machine.

Their addresses and semantics are historical machine concepts.

**Note (v1.1):** v1.0 listed Fast RAM as an example. The reference
machine profile deliberately has **no Fast RAM** — the 1 MB Fat Agnus
configuration was explicitly rejected, because software of the 1.3 era
assumes 512 KB of Chip RAM. Listing Fast RAM here contradicted the
Machine Profile Integrity Principle (Manifest Sec. 15.3). A future
profile that historically includes Fast RAM would add it through
ADR-0020's mechanism, not through this document.

---

## 12.2 Physical ARM64 Memory

Examples:

- ARM64 executable memory;
- bare-metal stacks;
- HAL buffers;
- worker queues;
- physical framebuffers;
- audio buffers.

These belong to the Raspberry Pi 4 implementation.

Physical ARM64 addresses must never define the architecture of Amiga memory.

---

## 12.3 Shared Execution Buffers

Examples:

- published video work;
- audio output buffers;
- input event queues;
- diagnostic buffers.

These belong to the execution architecture.

They are neither historical Amiga address space nor authoritative machine state.

Their ownership and cache behavior must be explicitly defined by implementation specifications.

---

# 13. Cache and Memory Coherency

Cache management is an ARM64 platform implementation concern.

This architecture does not prescribe individual ARMv8 cache instructions.

A platform-specific implementation specification must define the exact operations required for each supported communication mechanism.

The specification must establish:

- producer ownership;
- consumer ownership;
- memory ordering;
- publication semantics;
- cache maintenance requirements;
- buffer lifetime;
- reuse semantics.

No inline assembly cache sequence is architectural merely because it works on one implementation.

The required architectural property is:

> **A consumer must observe exactly the data published by the producer according to the defined ownership protocol.**

The Raspberry Pi 4 implementation may define the required ARMv8 instructions in a lower-level Platform Integration or HAL specification.

---

# 14. HAL Boundary

The HAL remains the exclusive boundary between Aminds and Raspberry Pi 4-specific hardware.

Platform-specific responsibilities include:

- UART;
- display output;
- audio output;
- physical input;
- timers;
- GPIO;
- storage access;
- peripheral communication.

The Emulation Core and Virtual Amiga Machine must not know:

- Raspberry Pi peripheral addresses;
- HDMI implementation details;
- I2S implementation details;
- ARM64 timer register details;
- GPIO register details;
- storage controller details.

The machine requests abstract platform services.

The HAL implements them for Raspberry Pi 4.

---

# 15. Input Architecture

Physical input is asynchronous.

Virtual Amiga input is deterministic.

Therefore input follows:

Physical Keyboard / Mouse / Joystick
                |
                v
           Platform Driver
                |
                v
               HAL
                |
                v
          Ordered Input Event
                |
                v
      Deterministic Event Boundary
                |
                v
          Virtual CIA / Input Model

No physical input driver directly changes CIA state.

The machine determines when an accepted input event becomes visible.

---

# 16. TOD Architecture

The CIA TOD mechanism remains a machine behavior.

**v1.1 replaces v1.0's single external-source model with a split,
because the two CIAs' TOD inputs are not the same kind of signal.**
The wiring stated below is recalled knowledge and MUST be verified
against the AHRM and A500 schematics by the CIA release before any
implementation (Manifest Sec. 6.4):

- **CIA-B TOD counts horizontal sync.** HSYNC is generated by the
  machine's own video timing — it is **machine-internal**, fully
  derivable from Master Machine Time, and must **never** arrive through
  the HAL. v1.0's diagram applied to it would have injected a platform
  source into a machine-internal signal.
- **CIA-A TOD counts the power-supply tick** (mains-derived 50/60 Hz).
  Historically this IS external to the machine and asynchronous to the
  28 MHz master clock. A deterministic reconstruction should model it
  as a **machine-time-derived fixed-period source** (a disclosed
  convention in the same register as H-1 and its siblings, with the
  phase convention stated), not as a live host-timer event — a live
  event would make TOD state depend on host timing and break
  determinism. The HAL path below remains available only for an
  explicitly configured external-reference mode, if one is ever
  wanted, entering through the deterministic event boundary:

Physical Timing Source
        |
        v
HAL
        |
        v
External TOD Event
        |
        v
Deterministic Event Boundary
        |
        v
CIA-A TOD Model (external-reference mode only)

The Raspberry Pi timer is not the CIA.

The CIA model remains responsible for historical TOD behavior, and the
default posture for both counters is: **derived from Master Machine
Time, disclosed as a convention where the historical source was
asynchronous.**

---

# 17. Storage Architecture

The Virtual Amiga Machine must not know:

- FAT;
- ext4;
- POSIX files;
- Raspberry Pi SD controller details;
- USB storage implementation details;
- `.ADF` host-file implementation details.

The machine-level architecture is:

Amiga Disk Device Model
          |
          v
Storage Media Abstraction
          |
          v
HAL Storage Service
          |
          +-- SD
          +-- USB
          +-- Physical Floppy
          +-- Other Platform Media

An ADF-backed implementation may exist below the machine abstraction.

An ADF file format must not become a property of the Virtual Amiga Machine.

MFM behavior belongs to the relevant historical device model.

Host or physical storage representation belongs below the machine boundary.

---

# 18. Video Architecture

The video architecture is divided into two responsibilities.

## 18.1 Machine Video Semantics

The Virtual Amiga Machine determines:

- historical beam state;
- display windows;
- bitplane behavior;
- sprite behavior;
- palette state;
- device timing;
- DMA-visible state.

## 18.2 Presentation

The execution and HAL layers determine:

- framebuffer representation;
- pixel conversion;
- scaling;
- HDMI output;
- physical display synchronization.

Therefore:

Historical Video Semantics
          |
          v
Presentation Work Description
          |
          v
Core 1
          |
          v
Video HAL
          |
          v
Physical Display

A resolution such as 1080p50 is a presentation decision.

It is not part of the Amiga machine architecture.

## 18.3 The Publication Boundary — a named open question for Denise's Gate 2

The single most consequential design question this architecture leaves
open is **where the machine/presentation boundary cuts through pixel
generation**. Two placements are coherent:

- **(a) Publish per-line device state** (bitplane data, palette change
  list, sprite state) and let Core 1 rasterize.
- **(b) Rasterize on Core 0 up to every machine-visible effect** and
  publish native-resolution pixel lines; Core 1 only converts and
  scales.

The constraint that decides it: **pixel generation has machine-visible
side effects.** Sprite/playfield collision state (the collision
registers) is computed from pixel-level overlap and is readable by
software; sprite priority resolution likewise feeds machine state.
Every effect software can observe must be computed in the
authoritative domain — otherwise a presentation worker's output would
feed back into history, violating Sec. 6. Option (b), or option (a)
with collisions and all software-visible effects still computed on
Core 0, are the admissible shapes. This is assigned to **the Denise
release's Gate 2**, with the register-level facts verified against the
AHRM at that point — the register names and exact semantics are
deliberately not asserted here (Manifest Sec. 6.4).

---

# 19. Audio Architecture

The audio architecture is divided into:

## 19.1 Machine Audio Semantics

The Virtual Amiga Machine determines:

- Paula register behavior;
- DMA semantics;
- channel timing;
- sample events;
- interrupt behavior.

## 19.2 Physical Audio Presentation

The execution and HAL layers determine:

- output buffering;
- sample format conversion;
- resampling where required;
- physical audio device output.

Therefore:

Paula Semantics
       |
       v
Machine Sample Events
       |
       v
Audio Work Buffer
       |
       v
Core 2
       |
       v
Audio HAL
       |
       v
Physical Output

48 kHz, I2S, HDMI audio or another output format are platform decisions.

They must not redefine Paula behavior.

---

# 20. Core Allocation Is Not Machine Architecture

The following allocation is an initial Raspberry Pi 4 execution proposal:

| Core | Initial Responsibility |
|---|---|
| Core 0 | Primary deterministic machine execution |
| Core 1 | Presentation worker |
| Core 2 | Peripheral processing worker |
| Core 3 | Platform/diagnostic worker |

This table is not part of the Virtual Amiga Machine definition.

It is a Raspberry Pi 4 implementation strategy.

It may be changed after measurement and validation without changing:

- CPU Architecture;
- Machine Timing;
- Memory System architecture;
- Virtual Amiga Machine behavior;
- historical device models.

Any allocation change must preserve deterministic behavior and be validated by the relevant Release — including a performance measurement by the frozen R0375 method, consistent with the per-component measurement cadence planned in Roadmap v1.4 (P1-d).

---

# 21. Initial Integration Strategy

Multi-core execution must not be introduced all at once.

The first objective is to execute the already implemented machine architecture correctly on the Raspberry Pi 4.

The initial sequence is below. **As of R0398, Stages 1–4 are COMPLETE**
— the deterministic single-authority path this document requires as a
precondition already exists and has been validated on physical
hardware:

Stage 1 — COMPLETE
Single-core authoritative machine execution
(R0359–R0362: real 68000 programs on the host machine model;
 R0362's timed guest: 26,916,013 instructions, 134,782,605 CCK)
        |
        v
Stage 2 — COMPLETE
Bare-metal Raspberry Pi 4 validation
(R0123 bring-up; R0374/R0375: the machine model on physical RPi4,
 UART output byte-identical to the host, validated by Francesco)
        |
        v
Stage 3 — COMPLETE
Minimal real MC68000 program execution
(R0359 onward; exceeded — see Sec. 22)
        |
        v
Stage 4 — COMPLETE
Memory System integration
(R0354–R0358: historical map, access classes, reset overlay,
 Slow RAM A501; exercised throughout the Correctness Campaign)
        |
        v
Stage 5 — OPEN
Introduce Presentation Worker where required
(architecture for the Platform Output work planned in Roadmap v1.4,
 P1-a; required before Denise is observable)
        |
        v
Stage 6 — OPEN
Introduce Peripheral Worker where required
(aligns with ADR-0008's HAL-interface trigger at Paula)
        |
        v
Stage 7 — OPEN
Measure and validate multi-core determinism
(instruments already exist: the R0375 golden-output method and the
 R0396 per-cycle bus trace; see Sec. 23)

Parallelism is therefore introduced only after a deterministic single-authority execution path exists — **a precondition now satisfied**.

The project must never make multi-core execution a prerequisite for proving basic machine execution. It has not been: Stages 1–4 were completed entirely single-core.

**Worker introduction ordered by risk (v1.2).** The lowest-risk first
worker is not presentation but the **Core 3 diagnostic consumer**:
draining the R0396 trace ring off-core proves SMP bring-up, the
Sec. 11 ownership protocol, the Sec. 13 coherency specification and
the Sec. 6.1 accounting — with **zero fidelity exposure**, because its
total failure loses diagnostics and nothing else. The recommended
order is therefore: SMP bring-up carried by the diagnostic worker;
then presentation (Stage 5); then audio (Stage 6). This revises
v1.0's implicit presentation-first ordering.

**A consequence of Stages 1–4 being complete:** the remaining decision
is not whether this architecture is feasible but when Stage 5 opens.
The recommended trigger is the Platform Output work of Roadmap v1.4,
before the Denise release — and the **principle** of Sec. 25 should be
ratified no later than ADR-0008's trigger at Paula, because the HAL
interface designed there must know whether submission crosses a core
boundary (Sec. 3.1).

---

# 22. Immediate Demonstrator — SATISFIED AND EXCEEDED (v1.1)

**This section is retained for the record. Its requirement has been
met and surpassed:** R0362's frozen guest (547 bytes, SHA-256
`b9137c74…`) executes 26,916,013 instructions over 134,782,605 colour
clocks on the virtual MC68000, and R0374/R0375 ran that exact binary
on the physical Raspberryry Pi 4 bare-metal target with UART output
**byte-identical** to the host run — 5.095 s wall clock for 38.000 s
of Amiga time, 7.45x real Amiga speed, validated by Francesco on
2026-08-25. Every property demanded below holds in that result. No
further demonstrator work is required before the Custom Chipset
milestone.

The original v1.0 text follows.

Before Custom Chipset implementation, Aminds should support a minimal integration demonstrator.

The demonstrator should prove:

Raspberry Pi 4 Bare Metal
            |
            v
        Aminds
            |
            v
     MC68000 Execution
            |
            v
       Memory System
            |
            v
 Real MC68000 Program
            |
            v
     Deterministic Result
            |
            v
         UART HAL
            |
            v
      Physical UART Output

An example program may calculate:

factorial(5) = 120

The result must be calculated by the virtual MC68000.

The ARM64 processor must not perform the factorial calculation on behalf of the virtual CPU.

This demonstrator is not a replacement for any Strategic Roadmap Milestone.

It is an integration proof connecting the completed CPU and timing architecture with the active Memory System and the Raspberry Pi 4 bare-metal platform.

---

# 23. Validation Requirements

Any multi-core implementation must demonstrate:

## Determinism

The same machine inputs and initial state produce the same observable machine result.

## Event Ordering

Secondary-core scheduling cannot alter historical event ordering.

## Core Independence

Moving a non-authoritative worker between available ARM64 cores must not alter machine behavior.

## Single-Core Equivalence

Where a single-core reference execution exists, multi-core execution must produce equivalent machine results.

**The instruments for this already exist and are frozen:** the R0375
golden-output method (same binary, same capture, diff against the
committed golden) proves end-result equivalence, and the R0396
per-cycle bus trace — whose comparison names the first divergent field
— proves that the authoritative Core 0 cycle stream is bit-identical
with and without workers attached. A multi-core release that does not
run both has not demonstrated this property.

## Worker Isolation

Failure or delay of a presentation or peripheral worker must not silently corrupt authoritative machine state.

## HAL Isolation

Raspberry Pi 4-specific code remains confined to the Platform Integration and HAL layers.

## Regression Safety

Existing CPU Architecture and Machine Timing validation must continue to pass.

## Savestate Quiesce (v1.2)

Machine-state serialization (Manifest Sec. 15.5) is taken only at a
machine boundary, with published-but-unconsumed work either drained or
captured alongside. A savestate contains **no worker-internal state**,
because none of it is machine state; restoration re-derives worker
output from the restored machine state. The precedent for
"serialized state must not smuggle process state" is ADR-0018
Decision 5, where the dispatch index is rebuilt rather than restored.

## Reference Configuration Permanence (v1.2)

The single-core configuration — the entire machine and all its output
paths on Core 0, workers disabled — is **never removed**. It remains
buildable and runnable in every future release as the reference
implementation against which Single-Core Equivalence is judged. This
is the same philosophy that keeps two independent oracles alive in the
CPU work: the fast path is trusted because the slow path exists to
check it.

## Shared-Resource Interference Measurement (v1.2)

An honesty correction to the simplest reading of this architecture:
core budgets are decoupled **logically, not physically**. The four A72
cores share the L2 cache and the DRAM controller, and the VideoCore
shares DRAM with all of them. A presentation worker streaming hundreds
of megabytes per second can slow Core 0 through that shared substrate
even with perfect logical isolation.

Therefore: every release that adds or changes a worker runs the frozen
R0375 measurement **twice — workers idle and workers at full load —
and reports the delta as the interference cost.** Framebuffer and
bulk-buffer writes should use memory policies that minimize
shared-cache pollution; the specific mechanisms belong to the Sec. 13
platform specification, chosen by measurement, not asserted here.

---

# 24. Non-Goals

This architecture does not:

- redesign the Amiga around four ARM64 cores;
- assign historical chips permanently to ARM64 cores;
- define final OCS implementation details;
- define a final HDMI resolution;
- define a final audio output format;
- require RP2040 integration;
- require physical floppy support;
- require an ADF filesystem implementation;
- prescribe ARMv8 cache instructions;
- replace the existing Machine Timing architecture;
- replace the existing Memory System specifications;
- modify the Strategic Roadmap.

Those decisions remain subject to their own Release specifications and, where architectural, to the ADR process.

---

# 25. Architectural Decision

The proposed architectural decision is:

> **Aminds shall use a single authoritative deterministic machine execution domain. Multi-core ARM64 execution may accelerate or offload derived presentation, peripheral and diagnostic work, but no secondary core may independently advance machine time or become an alternative authority for historical machine state.**

The corresponding implementation principle is:

> **Parallelize derived work, never the authority of the machine.**

---

# 26. Final Principle

The Raspberry Pi 4 has four ARM64 cores.

Aminds has one machine.

The four cores exist to serve that machine.

They must never redefine it.
