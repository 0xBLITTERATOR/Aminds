# Aminds Bare-Metal Multi-Core Execution Architecture

**Version 1.4 — revised 2026-08-26 against the repository state at
R0403, applying all 22 conditions of the R0403 blind independent
review.**

## Status

**Proposed Architecture — not yet an ADR.**

This document defines a proposed multi-core execution architecture for Aminds on the Raspberry Pi 4 reference platform.

It is subordinate to:

1. Aminds Development Manifest;
2. accepted Architectural Decision Records;
3. the current Release Documents and their Technical Specifications.

Where a conflict exists, the higher-priority governing artifact prevails.

### Custodianship (v1.4, resolving review condition 21)

Every committed version of this document is **immutable**: a revision
is a new versioned file, the prior version stays in the tree, and the
git history is the changelog's witness. v1.3 remains in the repository
as the exact artifact the R0403 blind review examined (SHA-256
`94331719…`, reviewed 2026-08-26). Revisions are made **only on
Francesco's instruction**.

**This document is an *advisory* input to other Gates, never a binding
one.** Where an earlier revision said the HAL-interface Gate 2 "must"
design with this document's awareness, the binding requirement on any
Gate is whatever that Gate itself adopts, reviewed on its own evidence
(Manifest §11.1 — this document has no place in the authority
hierarchy until an ADR adopts its content).

### The ADR: two separate acts (v1.4, resolving condition 9)

Earlier revisions stated one rule in two conflicting forms. There are
two acts, with two triggers:

1. **Ratifying the principle** (Sec. 25's single-authority decision)
   — due **no later than ADR-0008's HAL-interface Gate 2 at Paula**,
   because that interface should be designed knowing whether frame and
   audio submission may ever cross a core boundary. Ratifying the
   principle commits no implementation.
2. **Authoring the implementation ADR** — by **the first release that
   implements any part of this architecture** (the R0383 precedent:
   the ADR is written by the release that acts, not the one that
   asks), with its independent architecture review **preceding its
   freeze** (the R0398 rule).

### Companion annexes

- `ANNEX_Latency_Budget_Platform_Output.md` — the input-to-photon
  latency budget (closes what §7.1 left unbounded).
- `ANNEX_Reactivity_Mechanisms.md` — mechanism candidates for the
  Platform Output ADR and the Denise Gate 2.

Both are inputs with their own VERIFY obligations, not normative text.

### Changelog

**v1.4 (2026-08-26).** Applies all 22 conditions of the R0403 blind
independent review (`releases/R0403_Blind_Review_MultiCore_Architecture/docs/blind_review.md`),
which found zero blocking defects in the architecture and forty
findings in the document. Highlights: Manifest §13.5 conformance added
(Sec. 2.1); every introduced timing mechanism classified under §17.6
(Sec. 4.6); the Real-Time Governor assigned to a layer (Sec. 4.3); the
determinism claim corrected to machine-internal events (Sec. 4.3, with
the consequence propagated to Sec. 23); Sec. 5.1 made conditional on
the SMP configuration; savestate quiesce made non-blocking
("captured", never "drained"); the replay promise bounded to releases
that do not change machine timing; the counters brought under Sec. 11;
the SMP bring-up substrate named and owned (Sec. 21.1); the
event-visibility rule proposed and owned (Sec. 10); Roadmap v1.4's
actual Platform Output placement restored — the before-Denise
alternative is Francesco's open call, not this document's premise; the
trace-buffer claim corrected (linear, not a ring); the bus-trace
equivalence proof bounded to a stated window; the interference
workload separated from the machine-side cadence and owned; the
baseline restated at R0403 with the Correctness Campaign marked open;
all diagrams fenced; the governor's placement re-derived; citations
fixed (ADR-0018 Decision 8; ADR-0004/0008; Sec. 12.1 re-grounded on
the ratified configuration and ADR-0016); custodianship decided
(above); Sec. 16's TOD wiring registered as hypothesis **H-9** in the
live register with the CIA release as its trigger. Prior conversational
reviews (v1.1–v1.3) are not repository artifacts; every corrected
claim now stands on its own text, and R0403 is the first archived
review of this document.

**v1.3 (2026-08-26).** Six corrections from a re-review of v1.2, four
of them to v1.2's own additions: Sec. 4.3 names the interim physical
reference and de-hardcodes the performance figure into a dated
citation; Sec. 4.5 added (thermal margin); Sec. 5.1 resolves the
generic-timer ambiguity against Sec. 4.3; Sec. 6.1 gains the reverse
watchdog; Sec. 9 gains the published-data-only observation rule;
Sec. 10.1 fixes the replay baseline at cold boot.

**v1.2 (2026-08-26).** Seven architectural additions, no removals:
Sec. 4.3 Real-Time Governor; Sec. 4.4 the two-physical-clocks problem;
Sec. 5.1 Core 0 platform-interrupt isolation; Sec. 6.1 the
non-blocking invariant and overrun accounting; Sec. 10.1 deterministic
replay; Sec. 21 worker introduction re-ordered by risk; Sec. 23 gains
savestate quiesce, reference-configuration permanence, and the
shared-resource interference measurement.

**v1.1 (2026-08-26).** Baseline updated to R0398; Stages 1–4 marked
COMPLETE with citations; Sec. 22 demonstrator marked SATISFIED;
Sec. 12.1 Fast RAM example corrected; Sec. 16 split between CIA-A and
CIA-B TOD sources; Sec. 18 gains the publication-boundary question;
new Sec. 3.1.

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

```
Core 0 = one part of the Amiga
Core 1 = another independently timed part
Core 2 = another independently timed part
Core 3 = another independently timed part
```

The correct model is:

```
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
```

No ARM64 core owns an independent Amiga timeline.

---

## 2.1 Manifest §13.5 conformance (v1.4, resolving condition 1)

Manifest §13.5 *Multi-Core Execution Strategy* is the section that
authorises and constrains this document, and it is engaged here item
by item rather than by gist.

**Its four "must never compromise" items:**

| §13.5 requires multi-core never compromise | where this document guarantees it |
|---|---|
| machine timing | Sec. 4: one master timeline, no second clock; the governor gates rate, never semantics (Sec. 4.3) |
| event ordering | Sec. 10: every external event passes the deterministic event boundary with a defined visibility rule |
| reproducibility | Sec. 10.1: cold-boot replay; Sec. 23: determinism and single-core equivalence validations |
| hardware fidelity | Sec. 5: every machine-visible effect computed in the authoritative domain; Sec. 18.3's constraint |

**Its enabling clause** — *"Parallel execution is allowed only when
architectural boundaries guarantee deterministic behavior"* — is the
whole of Sec. 6: workers receive published immutable work and cannot
write into machine-owned memory (Sec. 11).

**Its per-platform validation clause** — *"the exact core allocation…
must be validated through release specifications, on a per-platform
basis"* — is Sec. 20's status as an implementation strategy plus
Sec. 23's validation regime.

**One deliberate divergence from §13.5's pipeline grouping, stated as
such:** §13.5's illustrative split places physical input acquisition
with the Peripheral Pipeline. This document places **acquisition on
Core 3** (the platform/diagnostic worker, which also takes platform
interrupts — Sec. 5.1) and machine-facing peripheral processing on
Core 2. The divergence is permitted — §13.5 says "may include" — and
is made for a stated reason: acquisition is asynchronous platform work
that belongs with the other asynchronous platform work, and giving the
event queue a **single producer** keeps it inside Sec. 11's preferred
model.

---

# 3. Architectural Baseline

This proposal builds on the architecture already implemented before this document.

The following completed architectural work is treated as existing and must not be replaced by this proposal:

- Machine Foundation (R0001);
- Machine Skeleton (R0002);
- CPU Architecture (R0003–R0324);
- Machine Timing (R0325–R0353);
- Memory System (R0354–R0358).

**The Correctness Campaign (R0359 onward) is OPEN, not closed** (v1.4,
resolving condition 17 — an earlier revision misstated both its range
and its status). Its state file, `CORRECTNESS_CAMPAIGN_STATE.md`, is
the live active state file named by `CLAUDE.md`; its work through
**R0403** — including the reference-corpus and MCL68 oracles, the
direct dispatch index (ADR-0018), machine profiles (ADR-0020), the bus
trace instrument (R0396), the Illegal Instruction fallback (ADR-0021)
and the R0403 blind review of this very document — is baseline; and
**two of its debts remain open with triggers** (the exception priority
arbiter; H-M4's CIA E clock).

As of R0403 **no Roadmap milestone is open**. The Custom Chipset
milestone is prepared (R0397) and its opening is Francesco's decision.

This proposal does not reopen completed decisions. In particular, the
prefetch decision of 2026-08-26 — prefetch **will** be implemented,
with its trigger placed before the Blitter release — is a Core 0
machine-model matter: the prefetch model, when it arrives, lives
inside the authoritative execution domain like every other CPU
behaviour. (What prefetch does affect is the stability of replay
goldens — see Sec. 10.1, as bounded at v1.4.)

It defines only how already-established machine execution may later use the available ARM64 cores.

---

## 3.1 Relationship to the ADRs and to the post-R0398 planning

This document does not stand alone. Its place among the existing
decisions is:

- **ADR-0004 / ADR-0008 (deferred abstractions).** The project's
  standing precedent is that an abstraction is not built before a real
  caller exists — ADR-0004 deferred the machine bus until R0352's
  caller, and ADR-0008 deferred the abstract HAL interface until a
  component has a reason to call it. Sec. 21's staging conforms: no
  worker infrastructure is built before the release that needs it.
  *(v1.4: ADR-0005 is no longer cited for this precedent — its status
  is Superseded, which made it the weakest possible support.)*
- **ADR-0008 (HAL boundary, interface deferred).** ADR-0008's own
  trigger designs the abstract HAL interface at the first release that
  gives a core component a reason to call a platform service — most
  likely Paula's audio output, or a hardware tick source. This
  document is an **advisory input** to that Gate 2 (see Custodianship
  above): the HAL interface benefits from being designed aware of
  whether frame and audio submission may cross a core boundary (buffer
  ownership, publication semantics, Sec. 11 and Sec. 13), even if its
  first implementation is single-core. The binding requirement is what
  that Gate itself adopts.
- **ADR-0013 / ADR-0014 / ADR-0015 (master clock, timing exposure,
  timed bus path).** Sec. 4 preserves their authority untouched.
  `am_machine_step` and the CCK remain the sole machine-time engine,
  on Core 0.
- **ADR-0016 (historical address map)** *(v1.4)*: the authority behind
  Sec. 12.1's memory taxonomy — the map, the access classes, the reset
  overlay, and the `DEVICE_PLACEHOLDER` window where Fast RAM's
  historical space is reserved-not-excluded.
- **ADR-0018 (direct dispatch index).** Decision 8 — the index is *"a
  pure function of a `static const` table… identity, not state"* — is
  the precedent Sec. 23's savestate rule builds on. Decision 5's
  registered restore-hole hazard becomes live the moment savestates
  arrive, and the savestate release must engage it. *(v1.4: corrected
  from citing Decision 5 as the precedent — Decision 5 registers the
  hazard; Decision 8 states the principle.)*
- **ADR-0020 (machine profiles).** Profiles are Core 0 machine-model
  configuration; nothing here interacts with them beyond Sec. 12.1.
- **ADR-0021 (Illegal Instruction fallback)** *(v1.4)*: makes
  `am_cpu_execute_instruction` total over the opcode space. Its
  consequence for this architecture: an undecoded opcode no longer
  fails a step — decode gaps are detected by the instruments, which is
  where Sec. 23's regression-safety requirement points.
- **Roadmap v1.4 (a proposal awaiting Francesco's approval).** Its
  §*Platform Output* places that work **as a milestone between Custom
  Chipset and Historical Boot**, and records the alternative — an
  explicit framebuffer release inside Custom Chipset, before Denise —
  as **Francesco's call, deliberately not chosen** *(v1.4, resolving
  condition 13: an earlier revision of this document asserted the
  before-Denise placement as the Roadmap's; it is not, and this
  document's observability argument for the early alternative — Denise
  is not validatable without a framebuffer — is an INPUT to
  Francesco's decision, not its outcome)*. Its §*Performance
  measurement cadence* is the cadence Sec. 20 and Sec. 23 cite.
  Sections are cited by name; the prompt-campaign identifiers
  ("P1-a", "P1-d") do not appear in the Roadmap and are not used here.

---

# 4. Single Master Machine Time

## 4.1 Authority

Aminds has exactly one authoritative machine timeline.

The master timing model already established by Machine Timing remains authoritative.

The fundamental machine time reference remains the Amiga Colour Clock.

Conceptually:

```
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
```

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

```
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
```

Never:

```
Physical Time
        |
        v
HAL
        |
        v
Machine Time
```

except where a historically external input must enter the machine through an explicitly defined deterministic event boundary.

---

## 4.3 Real-Time Governor

Manifest Sec. 17.7 makes real-time execution part of historical
fidelity. Sec. 4 of this document forbids every physical clock from
defining machine time. Between the two sat an omission: **nobody owned
the rate at which machine time advances.** Real-time behaviour
requires a governor, and this section places it.

**The governor's layer (v1.4, resolving condition 3):** the governor
is **execution-architecture code, not machine-model code**. It lives
beside `am_machine_step`'s caller on Core 0 — the same layer that
already decides *when* to call the step function — and never inside
the Virtual Amiga Machine. Consequences, derived from the assignment
rather than declared as exceptions:

- the machine model continues to know nothing of ARM64 timers
  (Sec. 14 stands untouched);
- the execution architecture MAY read the per-core ARM generic timer
  directly (`CNTPCT_EL0`/`CNTFRQ_EL0` — the same source R0375's
  measurement uses, enabled at `boot.S`'s `CNTHCTL_EL2` setup), or
  through a HAL tick service once ADR-0008's interface exists; the
  implementing release chooses by measurement and states the choice;
- Sec. 5.1 needs no timer exception: its prohibition concerns
  *machine-uncontrolled platform interrupts*, and the execution
  architecture polling its own core's counter — or waiting on its own
  core's timer event at a boundary it chose — is neither.

**The rules:**

- At a defined coarse boundary — per scanline or per frame, chosen and
  measured by the implementing release — Core 0 compares elapsed
  machine time against the physical-time reference and **waits when
  ahead**.
- **Physical time gates the rate of advancement. It never defines
  machine-time semantics.** For every **machine-internal** event, the
  CCK count is identical with the governor on or off; only wall-clock
  placement changes. **For externally-sourced events this is
  deliberately NOT claimed** (v1.4, resolving condition 4): an
  external event's machine-time visibility stamp depends on how far
  the machine has advanced when it arrives, so the stamp is
  governor-dependent by construction. Replay is unaffected — the stamp
  is recorded (Sec. 10.1) — but any equivalence test between
  configurations must control for it (Sec. 23, *Single-Core
  Equivalence*).
- **When behind — overload — machine time is never skipped.** No CCK is
  dropped, no event reordered. The machine falls behind real time;
  presentation and audio absorb the consequence under Sec. 6.1's
  overrun policies; and the shortfall is **counted and reported**, never
  silent.
- **Placement in the plan (v1.4, re-derived, resolving condition 19).**
  The pacing boundaries the governor needs — scanline and frame — have
  existed since R0325 (`hpos`, `vpos`, `frame` on `am_timing_t`), and
  the machine already produces externally observable time (R0362's
  frozen guest emits a UART line every two seconds of Amiga time). So
  the governor is **buildable today**; the earlier claim that it "has
  nothing to pace against" before Agnus was false. What Agnus adds is
  not paceability but **worth**: paced UART output proves little,
  while paced presentation is the product. The recommended placement
  is therefore **the Platform Output work** (whenever Francesco places
  it — see Sec. 3.1), with earlier introduction at his option; what
  needs the beam counter is only the machine-visible beam *registers*,
  which are Agnus's regardless.
- **Interim physical reference.** The pacing-reference choice belongs
  to the Platform Output ADR (Sec. 4.4). Until that ADR exists, the
  interim reference is the ARM generic timer counter. The current
  free-running speed figure is the dated R0375/R0377 measurement
  (7.45× on the reference target, 2026-08-25); the per-component
  cadence proposed in Roadmap v1.4 — a proposal, with zero
  measurements produced yet, and execution Francesco's alone — will
  supersede it measurement by measurement once adopted *(v1.4,
  resolving the earlier forward reference to a cadence that has not
  yet run)*. *Annotation 2026-09-04 (Francesco's ADR-0040 ratification
  note): the cadence has now run twice and its entries supersede the
  7.45× figure — R0426, 1.82× (20.788 s, 154.2 ns/CCK); 2026-09-03,
  ~0.80× (~47.5 s, ~352 ns/CCK) on a build without Denise. The table
  lives in `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d.*

---

## 4.4 The Two Physical Clocks

A named hard problem, stated now so no release discovers it late: the
display pixel clock and the audio DAC clock are **independent physical
oscillators**, and neither matches the machine's 1× rate exactly. A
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
**preservation decision** (Manifest Sec. 1.5) owned by the Platform
Output ADR — and the exact historical rate is to be taken from the
AHRM at that point, not asserted here.

*(v1.4)* `ANNEX_Reactivity_Mechanisms.md` §A.2 develops the two
admissible branches — own the scan-out, or lock the governor to the
display clock — and §A.3 the elastic-audio mechanism. Both are inputs
to that ADR, decided by measurement of what the Pi 4 display path
actually accepts.

---

## 4.5 Thermal Margin

The Raspberry Pi 4 reduces its clock under sustained thermal load. A
governor that paces to 1× **masks** shrinking headroom: the machine
keeps perfect time while the margin above it silently erodes, and the
first visible symptom is the worst one — falling below 1×.

Two rules close this:

- **The governor's own wait time is the margin signal — a COMPOSITE
  one** *(v1.4, resolving F15)*. How long Core 0 waits at each pacing
  boundary is the real-time margin, measured continuously and for
  free; it is published like any other Sec. 6.1 counter, and a fall
  below a declared threshold is a disclosed condition, not a surprise.
  But wait time falls both when the SoC throttles and when the guest
  workload rises — a Blitter-heavy frame and a thermally-throttled
  core produce the same signal — so **attributing a fall to thermal
  cause requires the telemetry of the second rule**. The composite
  signal detects erosion; the telemetry explains it.
- **Thermal state is platform telemetry**, read through the HAL by a
  secondary core (Sec. 9), never by Core 0. Cooling requirements and
  clock policy are platform decisions for the Platform Output work;
  what this architecture requires is only that the erosion be
  **visible before it matters**.

---

## 4.6 Timing-mechanism accuracy classification (v1.4, resolving condition 2)

Manifest §17.6 requires every timing requirement to carry an accuracy
classification. The mechanisms this document introduces, classified —
with the key distinction stated first: **most of them are wall-clock
properties, not machine-time properties**, and §17.6's historical
categories apply to machine time. Where a mechanism is wall-clock, the
classification below says what IS guaranteed about machine time.

| mechanism | machine-time guarantee | wall-clock property | classification |
|---|---|---|---|
| Real-Time Governor (4.3) | machine-internal CCK placement unchanged, governor on or off — **cycle-accurate by inheritance** (it never touches the ADR-0013 engine) | rate gated to ≈1×; margin counted | wall-clock; outside §17.6's historical categories, bounded by measurement |
| Event visibility boundary (10) | events quantized to a **stated machine boundary** — deterministic and replayable; the boundary's grain is the latency price | arrival time physical | **event-accurate** in §17.6's sense: order and boundary guaranteed, sub-boundary placement not historical |
| CIA TOD sources (16) | derived from Master Machine Time under hypothesis **H-9** — deterministic convention until discharged | none (external-reference mode excepted) | **convention**, in the register's sense; discharge at the CIA release |
| Presentation lag (7.1) | none — presentation is outside machine time by construction | bounded by the latency budget annex | wall-clock; bounded, measured at Gate 4 |
| Replay stamps (10.1) | bit-exact reproduction of the recorded session | none | **cycle-accurate with respect to the recording** |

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
- progression of the Master Machine Time;
- **the Real-Time Governor** (execution-architecture code on this
  core — Sec. 4.3) *(v1.4: added so this enumeration stays complete)*.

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

## 5.1 Core 0 Platform-Interrupt Isolation

On bare metal, physical interrupts are the one mechanism by which the
platform can consume Core 0 cycles at moments the machine did not
choose. Machine **determinism** is not at risk — machine time is
virtual — but the **real-time margin** becomes jittery and
unmeasurable, and Sec. 4.3's governor cannot honour a deadline whose
budget fluctuates invisibly.

**Rule (v1.4, resolving condition 5 — conditional, not absolute): in
any SMP configuration, Core 0 services no physical device
interrupts.** Platform device IRQs are routed to **Core 3** — the
platform/diagnostic worker, whose deadlines are the softest *(v1.4,
resolving F14: "secondary cores" was unnamed, and routing them to the
presentation or audio worker would import the same jitter this rule
exists to remove)*. Core 0 learns of external events only by consuming
the deterministic event queue at machine-chosen boundaries; if
measurement ever proves polling insufficient, a single explicitly
specified inter-core signal may be added by its own release, with its
cost measured.

**In the permanent single-core reference configuration (Sec. 23), this
rule cannot apply and does not**: there is no other core to route to.
That configuration **polls** all platform devices at machine-chosen
boundaries — which imposes a real, recorded constraint on ADR-0008's
HAL interface: **every HAL service must have a poll-mode
implementation**, because the reference configuration against which
equivalence is judged has no interrupts at all. *(This constraint is a
design input the earlier absolute rule would have left the Platform
Output ADR to discover.)*

The governor's use of the per-core generic timer needs no exception
here: Sec. 4.3's layer assignment already places it — the prohibition
concerns machine-uncontrolled platform interrupts, and a boundary-
chosen wait on the core's own timer is not one.

The current single-core implementation (R0123 onward) predates this
rule; on the reference target today interrupts have never been enabled
at all (DAIF masked from boot — see Sec. 21.1). The rule binds from
the first SMP release onward.

---

# 6. Worker Execution Principle

Secondary cores may perform work derived from an already-established machine state.

They must not independently advance machine time.

A worker receives an:

**Immutable Work Description**

and produces:

**Derived Output**

*(v1.4, resolving F22: earlier revisions also offered a whole
"Machine State Snapshot" as a first-class input. At 1,310,928 bytes
per `am_machine_t` — measured at R0398 — a per-frame snapshot is
~65 MB/s of Core 0 copying, which is exactly the shared-substrate
load Sec. 23's interference measurement exists to catch. Every diagram
in Sec. 7, 8 and 18 already shows work descriptions, not snapshots.
A bounded, explicitly-specified snapshot remains available to a future
release that justifies its cost by measurement; it is no longer a
default.)*

The worker result must not retroactively alter the historical machine state from which it was produced.

The general model is:

```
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
         Video        Audio/       Platform/
         Output       Peripheral   Diagnostic
            |            |            |
            +------------+------------+
                         v
                       HAL
```

Secondary cores consume machine state.

They do not become alternative machine authorities.

---

## 6.1 The Non-Blocking Invariant and Overrun Accounting

**Core 0 never waits for a worker.** Not for a buffer to free, not for
a consumer to catch up, not for a health check. Backpressure
terminates inside the worker domain as **defined degradation**: the
video worker drops the oldest published frame, the audio worker
applies its specified underrun policy, the diagnostic worker drops
trace records. A worker that misses its deadline degrades **output**;
it must be structurally impossible for it to degrade **history**.

The one operation that might look like an exception is not one:
savestate capture **copies** published-but-unconsumed work into the
savestate and never waits for consumers (Sec. 23, *Savestate Quiesce*,
as corrected at v1.4).

Every degradation event is **counted, and the count reported
unconditionally — including when it is zero.** This is R0387's own
S-5 discipline — *"a dropped case leaves the denominator and makes
every percentage above it wrong"* *(v1.4: quoted as recorded)* —
applied to workers: a silent frame drop makes every fluidity claim
above it quietly wrong.

**Counter semantics (v1.4, resolving condition 8 — these counters are
themselves shared state and must satisfy Sec. 11, so their protocol is
stated rather than implied):** every liveness and degradation counter
is a **single-writer monotonic counter with exactly one reader**;
ownership never transfers; the only required property is eventual
visibility (a reader may observe a stale value, never a torn or
decreasing one); width and the publication barrier are fixed by the
Sec. 13 platform specification. They are the one sanctioned instance
of always-shared state, and this paragraph is their Sec. 11
specification.

Worker health follows the same shape: each worker publishes a
liveness counter; Core 0 reads it at a machine boundary; a stalled
worker is a **disclosed platform fault** surfaced through diagnostics,
never a silent absence and never a reason for Core 0 to stall.

**The reverse watchdog — who watches Core 0.** Core 0 publishes its
own liveness counter at each machine boundary; the diagnostic worker
(Sec. 9) monitors it. On a stall, the diagnostic worker **reports** —
through UART and any available channel — and does **not** reset or
mutate machine state: a hung authoritative domain is preserved for
diagnosis, exactly as a frozen release preserves its evidence. Whether
the platform then restarts is a platform policy for its own release;
automatic destruction of the state that would explain the hang is
never that policy.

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

```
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
```

The physical display must follow the machine.

The machine must never follow the physical display.

---

## 7.1 Presentation Lag

The Presentation Pipeline may lag behind the authoritative machine by a bounded implementation-defined amount.

Such lag is acceptable only when:

- machine state remains deterministic;
- presentation does not modify historical machine state;
- input latency remains within project requirements — **which are
  numeric**: the proposed budget and its measurement protocol are
  `ANNEX_Latency_Budget_Platform_Output.md` *(v1.4, resolving F20 —
  until the Platform Output ADR adopts, amends or rejects that budget,
  this clause is bounded by the annex's proposal instead of being
  unbounded in practice)*;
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
- **processing of already-acquired input events** *(v1.4: acquisition
  itself is Core 3's — Sec. 2.1's stated divergence and Sec. 10's
  single-producer rule)*;
- serial communication support;
- storage transfer preparation;
- other HAL-facing processing.

Core 2 does not own Paula timing.

Core 2 does not independently generate Amiga DMA events.

Core 2 does not independently generate Amiga interrupts.

The correct relationship is:

```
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
```

For example:

```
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
```

The completion of a physical audio buffer must not itself create a historical Amiga interrupt.

Historical interrupts originate from historical machine semantics.

---

# 9. Core 3 — Platform and Diagnostic Worker

Core 3 is reserved for platform-support and diagnostic responsibilities.

Its initial use must remain minimal.

Possible responsibilities include:

- **asynchronous physical input acquisition** (the event queue's
  single producer — Sec. 10);
- **platform device interrupts** (Sec. 5.1, SMP configurations);
- UART diagnostic capture;
- trace output;
- logging;
- development instrumentation;
- future storage transfer assistance;
- future external peripheral communication.

Core 3 does not directly mutate the Virtual Amiga Machine.

External events are delivered through deterministic event queues.

The model is:

```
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
```

This preserves the distinction between:

- asynchronous physical reality;
- deterministic virtual machine execution.

**Observation is published-data-only.** Manifest Sec. 15.7 permits
inspection of machine state; Sec. 11 of this document forbids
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

```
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
```

**The visibility rule and queue topology (v1.4, resolving condition
11).** Proposed, with its confirming owner named:

- **Topology: one ordered event queue, single producer, single
  consumer.** The producer is Core 3 (Sec. 9), which merges all
  external sources — input, platform notifications — into one total
  order at acquisition. The consumer is Core 0. This keeps the queue
  inside Sec. 11's preferred model with no multi-producer merge rule
  to invent.
- **Visibility rule: an event becomes visible to the machine at the
  first SCANLINE boundary after Core 0 observes it.** The scanline
  (64 µs of machine time) is proposed over the frame (20 ms) because
  the boundary's grain is the latency price of determinism —
  `ANNEX_Latency_Budget_Platform_Output.md` §4.1 develops the
  argument (≈300× cheaper at the line) — and replay is indifferent to
  the choice: the log records the stamped boundary either way.
- **Capacity and overflow** follow Sec. 11's buffer rules: stated
  capacity, and overflow as counted, reported degradation (Sec. 6.1) —
  an overflowing input queue drops with a count, never blocks Core 0.
- **Confirming owner:** the first SMP release's Gate 2 confirms or
  amends this rule by measurement, and **Sec. 10.1's replay guarantee
  is conditional on the rule being fixed** — whatever rule that Gate
  adopts is versioned into the event-record format.

The virtual machine never depends directly on ARM64 scheduling order.

---

## 10.1 Deterministic Replay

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
bus trace (R0396).

**The guarantee's bound (v1.4, resolving condition 7).** A replay
golden is stable **across releases that do not change machine
timing**. A release that changes when machine time advances — the
decided prefetch implementation, and by construction every Custom
Chipset release — legitimately moves where recorded stamps land
relative to machine state. That is Manifest §24.2's controlled
evolution, not a regression, and the procedure is: **re-record the
golden, naming the causing release in the recording's provenance** —
exactly as R0375's golden output would be re-recorded if machine
timing changed. A Gate 4 that finds a replay divergence first asks
"did this release change machine timing?", and only a *no* makes the
divergence a defect.

Requirements: the event-record format is versioned and frozen like any
other release artifact; recording must not alter machine execution
(Manifest Sec. 23.2); and replay fidelity is itself a Sec. 23
validation property from the first release that implements it.

**The replay baseline is cold boot.** A recorded session starts
from machine reset with the log capturing every event from that point;
the pair (machine configuration, event log) is then complete and
self-contained, with no dependency on the savestate mechanism.
Savestate-anchored replay may be added once savestates exist — and the
anchoring savestate then becomes part of the frozen test artifact.

---

# 11. Inter-Core Communication

Inter-core communication must use explicitly defined ownership.

Shared mutable state is prohibited unless its ownership and synchronization semantics are explicitly specified. *(The Sec. 6.1
counters carry their specification in Sec. 6.1 itself.)*

The preferred communication model is:

```
Single Producer
       |
       v
Published Immutable Buffer
       |
       v
Single Consumer
```

or:

```
Single Producer
       |
       v
Ordered Ring Buffer
       |
       v
Single Consumer
```

The implementation must define:

- ownership before publication;
- publication barrier;
- consumer visibility;
- buffer reuse rules;
- overflow behavior;
- backpressure behavior.

No worker may write into memory currently owned by the authoritative machine without an explicitly specified ownership transfer.

**Owner (v1.4, resolving condition 12):** the concrete ownership
protocol is specified by **the first SMP release** (the SMP Bring-Up
release of Sec. 21.1), whose Gate 2 reviews it against this section,
and it is validated by that release's Sec. 23 obligations before any
worker consumes it.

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

Their addresses and semantics are historical machine concepts, and
their authority is **ADR-0016's historical address map** (v1.4).

**Note (re-grounded at v1.4, resolving condition 20):** v1.0 listed
Fast RAM as an example, and the correction stands — but on the right
ground. What excludes Fast RAM is the **ratified reference machine
configuration** (2026-08-24: 512 KB Chip + 512 KB Slow, **no Fast
RAM** — the 1 MB Fat Agnus option was explicitly rejected because
1.3-era software assumes 512 KB of Chip RAM), not the Machine Profile
Integrity Principle, whose text governs profiles rather than concept
taxonomies. ADR-0016 keeps Fast RAM's historical window
($200000–$9FFFFF) as a `DEVICE_PLACEHOLDER` — architecturally
*reserved*, deliberately *unpopulated*. A future profile that
historically includes Fast RAM would add it through ADR-0020's
mechanism, not through this document.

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

**Owner and preconditions (v1.4, resolving condition 12):** this
platform specification is authored by **the SMP Bring-Up release**
(Sec. 21.1) and reviewed at its Gate 2. Two facts are registered as
**to be established from the Authorized sources** — the Arm ARM
(DDI 0487) and the BCM2711 peripherals document, both admitted for
host-platform questions by the Manifest §4.3.1 amendment of
2026-08-25 — rather than assumed:

- whether the A72 cores participate in cluster coherency at the point
  Aminds gains control (a property of the firmware armstub, and
  `CPUECTLR_EL1` is currently written nowhere in this tree);
- the exact publication-barrier sequence the chosen buffer policies
  require.

The starting point is real: `mmu.c` already maps normal memory
Inner-Shareable, Normal-WB. `ANNEX_Reactivity_Mechanisms.md` §B.2's
two-policy split (cacheable inner-shareable for publication buffers;
write-combining for the ARGB framebuffer) is a candidate input,
**chosen by measurement, never asserted**.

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

*(The Real-Time Governor is execution-architecture code, not machine
code, so its timer access is governed by Sec. 4.3's layer assignment,
not by this list — which continues to bind the machine model
absolutely.)*

---

# 15. Input Architecture

Physical input is asynchronous.

Virtual Amiga input is deterministic.

Therefore input follows:

```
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
```

No physical input driver directly changes CIA state.

The machine determines when an accepted input event becomes visible —
by the Sec. 10 visibility rule (scanline-boundary quantization as
proposed, confirmed by the first SMP release's Gate 2).

*(v1.4)* `ANNEX_Reactivity_Mechanisms.md` §A.4 develops the candidate
input paths — GPIO-native base with the RP2040 offload as an optional
variant — against the latency budget. Inputs to the input-related
releases, chosen by measurement.

---

# 16. TOD Architecture

The CIA TOD mechanism remains a machine behavior.

**The two CIAs' TOD inputs are not the same kind of signal**, and the
wiring stated below is recalled knowledge — **registered at v1.4 as
hypothesis H-9 in the live register** (`CORRECTNESS_CAMPAIGN_STATE.md`
§5.4), with the **CIA release as its discharge trigger** against the
AHRM and A500 schematics, per Manifest Sec. 6.4 *(resolving condition
22: the earlier revision marked the wiring VERIFY and then built on it
anyway; the register entry is what makes the dependency explicit and
the HAL path below conditional)*:

- **CIA-B TOD counts horizontal sync** *(H-9, first limb)*. HSYNC is
  generated by the machine's own video timing — it is
  **machine-internal**, fully derivable from Master Machine Time, and
  must **never** arrive through the HAL.
- **CIA-A TOD counts the power-supply tick** (mains-derived 50/60 Hz)
  *(H-9, second limb)*. Historically this IS external to the machine
  and asynchronous to the master clock. A deterministic reconstruction
  models it as a **machine-time-derived fixed-period source** (a
  disclosed convention alongside H-1 and its siblings, with the phase
  convention stated), not as a live host-timer event — a live event
  would make TOD state depend on host timing and break determinism.

**The HAL path below is CONDITIONAL on H-9's discharge** and exists
only for an explicitly configured external-reference mode, if one is
ever wanted, entering through the deterministic event boundary. If
verification finds CIA-A's source machine-internal too, this path has
no historical justification and is removed:

```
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
```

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

```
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
```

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

```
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
```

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

*(v1.4)* `ANNEX_Reactivity_Mechanisms.md` §A.1 develops option (a)'s
strongest form — the planar/colour cut, with collisions resolved in
the planar domain on Core 0 and its three fidelity conditions of
admission — as an **input** to that Gate 2. The Gate decides.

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

```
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
```

48 kHz, I2S, HDMI audio or another output format are platform decisions.

They must not redefine Paula behavior.

*(v1.4)* `ANNEX_Reactivity_Mechanisms.md` §A.3 develops the
elastic-audio candidate (shallow ring, damped fill-level resampling,
every adjustment counted) for the owning release.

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

Any allocation change must preserve deterministic behavior and be
validated by the relevant Release — including a performance
measurement by the frozen R0375 method, consistent with the
per-component cadence proposed in Roadmap v1.4 (§*Performance
measurement cadence*). **That method is Bare-Metal Target Validation
and is therefore executed by Francesco alone** (the standing
exception) — a per-change human-gated cost this architecture states
rather than leaves to be discovered *(v1.4, resolving F39)*.

---

# 21. Initial Integration Strategy

Multi-core execution must not be introduced all at once.

The first objective is to execute the already implemented machine architecture correctly on the Raspberry Pi 4.

**As of R0403, Stages 1–4 are COMPLETE** — the deterministic
single-authority path this document requires as a precondition already
exists and has been validated on physical hardware. The list below is
a **dependency record, not a strict release sequence** *(v1.4,
resolving F16: in release order, R0374/R0375 followed R0359–R0362, and
Stages 1 and 3 cite overlapping work; what matters is that every
dependency of Stage 5+ is satisfied)*:

```
Stage 1 — COMPLETE   Single-core authoritative machine execution
                     (R0359–R0362; the timed guest: 26,916,013
                      instructions, 134,782,605 CCK)
Stage 2 — COMPLETE   Bare-metal Raspberry Pi 4 validation
                     (R0123 bring-up; R0374/R0375: byte-identical
                      UART output on hardware, validated by Francesco)
Stage 3 — COMPLETE   Real MC68000 program execution
                     (R0359 onward; exceeded — see Sec. 22)
Stage 4 — COMPLETE   Memory System integration
                     (R0354–R0358; exercised through the campaign)

Stage 5 — OPEN       Presentation Worker
                     (the architecture for the Platform Output work —
                      WHEREVER Francesco places it: Roadmap v1.4
                      proposes a milestone after Custom Chipset, and
                      records the before-Denise alternative as his
                      open call. Denise's observability is this
                      document's argument FOR the early alternative,
                      offered as input — Sec. 3.1)
Stage 6 — OPEN       Peripheral Worker
                     (aligns with ADR-0008's HAL-interface trigger at
                      Paula)
Stage 7 — OPEN       Multi-core determinism measured and validated
                     (instruments: the R0375 golden-output method and
                      the R0396 per-cycle bus trace — see Sec. 23)
```

Parallelism is therefore introduced only after a deterministic single-authority execution path exists — **a precondition now satisfied**.

The project must never make multi-core execution a prerequisite for proving basic machine execution. It has not been: Stages 1–4 were completed entirely single-core.

## 21.1 The SMP Bring-Up release (v1.4, resolving condition 10)

**The substrate every stage above 4 presupposes does not exist yet,
and now has an owner.** On the reference target today: cores 1–3 are
parked in an unwakeable `wfe` loop with no release address; one 16 KiB
stack exists ("core 0 only"); `VBAR_EL1` is never set, so no core has
an exception vector table; DAIF is masked from boot and nothing
unmasks it; no interrupt controller is configured anywhere.

**Owner: the SMP Bring-Up release — the first release of any
multi-core work, triggered by Francesco's Stage-5 decision (or
earlier, at his option, to de-risk).** Its scope, each item reviewed
at its Gate 2:

- secondary-core release protocol (spin-table/mailbox wake);
- per-core stacks and per-core `VBAR_EL1` vector tables, **including
  per-core fault handling** — a data abort on a worker core must be a
  disclosed platform fault, not a silent hang *(resolving F21)*;
- coherency enablement, against the Authorized-source facts Sec. 13
  registers;
- interrupt-controller bring-up and routing (Sec. 5.1);
- the Sec. 11 ownership protocol and Sec. 13 platform specification;
- the bounded-window trace validation of Sec. 23.

**Worker introduction ordered by risk.** The lowest-risk first worker
is not presentation but the **Core 3 diagnostic consumer**: draining
the R0396 trace buffer off-core proves SMP bring-up, the Sec. 11
ownership protocol, the Sec. 13 coherency specification and the
Sec. 6.1 accounting — with **zero fidelity exposure, non-zero BRING-UP
exposure, and the bring-up exposure shared with Core 0** *(v1.4,
restated as the review required: the worker's total failure loses
diagnostics and nothing else, but the change it requires — core
release, stacks, vectors, coherency, routing — sits in the boot path
Core 0 itself executes)*. A further correction *(resolving condition
14)*: **the R0396 trace buffer is linear, not a ring** — it drops
when full, has no read index, and its counters are Core-0-written
plain integers. The first SMP release must give it a ring or hand-off
discipline under Sec. 11, and the cost of that discipline **on the
grant path** (measured at R0396: 19.52 ns/cycle traced-off against
20.85 traced-on) is measured, not assumed away.

The recommended order remains: SMP bring-up carried by the diagnostic
worker; then presentation (Stage 5); then audio (Stage 6).

**When the principle is ratified and when the ADR is authored** are
two separate acts with two triggers — see *Status: The ADR* above
*(resolving condition 9)*.

---

# 22. Immediate Demonstrator — SATISFIED AND EXCEEDED

**This section is retained for the record. Its requirement has been
met and surpassed:** R0362's frozen guest (547 bytes, SHA-256
`b9137c74…`) executes 26,916,013 instructions over 134,782,605 colour
clocks on the virtual MC68000 (134,782,603 since R0425 discharged
X-C1 — STOP performs no bus read, and this guest terminates on STOP;
the instruction count is unchanged), and R0374/R0375 ran that exact binary
on the physical Raspberry Pi 4 bare-metal target with UART output
**byte-identical** to the host run — 5.095 s wall clock for 38.000 s
of Amiga time, 7.45× real Amiga speed, validated by Francesco on
2026-08-25. Every property demanded below holds in that result. No
further demonstrator work is required before the Custom Chipset
milestone.

The original v1.0 text follows.

Before Custom Chipset implementation, Aminds should support a minimal integration demonstrator.

The demonstrator should prove:

```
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
```

An example program may calculate:

factorial(5) = 120

The result must be calculated by the virtual MC68000.

The ARM64 processor must not perform the factorial calculation on behalf of the virtual CPU.

This demonstrator is not a replacement for any Strategic Roadmap Milestone.

It is an integration proof connecting the completed CPU and timing architecture with the Memory System and the Raspberry Pi 4 bare-metal platform.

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

**Specification (v1.4, resolving conditions 4 and 15):** the test runs
**with the governor off and no external input** — external-event
stamps are governor-dependent (Sec. 4.3), so a fair equivalence
comparison controls for both. Two instruments, both frozen:

- **the R0375 golden-output method** (same binary, same capture, diff
  against the committed golden) proves end-result equivalence over the
  full workload;
- **the R0396 per-cycle bus trace** proves the authoritative Core 0
  cycle stream is bit-identical with and without workers attached —
  **over a bounded window, stated here** *(a full-run trace of the
  reference workload measures 1,540 MiB, which no configuration of the
  1 GB reference board can hold, and the compare refuses dropped
  traces by design)*: **one full PAL frame of machine time (70,824
  CCK) per window — on the order of 1 MiB of records — captured at a
  minimum of two offsets, cold boot and a steady-state point the
  implementing release names.** More windows are better; the window
  size is what is fixed.

A multi-core release that does not run both has not demonstrated this
property. Both run at Bare-Metal Target Validation and are therefore
**executed by Francesco alone** *(resolving F39)*.

## Worker Isolation

Failure or delay of a presentation or peripheral worker must not silently corrupt authoritative machine state.

## HAL Isolation

Raspberry Pi 4-specific code remains confined to the Platform Integration and HAL layers.

## Regression Safety

Existing CPU Architecture and Machine Timing validation must continue to pass.

## Savestate Quiesce

Machine-state serialization (Manifest Sec. 15.5) is taken only at a
machine boundary, with published-but-unconsumed work **captured
alongside — never drained** *(v1.4, resolving condition 6: "drained"
meant waiting for consumers, which Sec. 6.1 forbids; published work is
immutable data the capturing core can copy without waiting for
anyone)*. A savestate contains **no worker-internal state**, because
none of it is machine state; restoration re-derives worker output from
the restored machine state. The principle is ADR-0018 **Decision 8**'s
— the dispatch index is *"a pure function of a `static const` table…
identity, not state"*, recomputed rather than restored — and the
savestate release must also engage ADR-0018 **Decision 5**'s
registered restore-hole hazard, which becomes live the moment
savestates exist *(v1.4, citation corrected)*.

## Reference Configuration Permanence

The single-core configuration — the entire machine and all its output
paths on Core 0, workers disabled — is **never removed**. It remains
buildable and runnable in every future release as the reference
implementation against which Single-Core Equivalence is judged. This
is the same philosophy that keeps two independent oracles alive in the
CPU work: the fast path is trusted because the slow path exists to
check it.

**Workers are a BUILD-TIME configuration** *(v1.4, resolving F23)*:
the reference configuration is a build with no worker code, so its
permanence is a buildability guarantee. The interference measurement
below compares *runs* of the worker build (idle vs loaded), which
needs a run-time load switch inside the worker build — two different
knobs, now named.

**This permanence is also the §13.6 portability guarantee** *(v1.4,
resolving F5)*: the architecture is well-defined at any core count,
because N=1 is not a degraded mode but the permanent reference.

## Shared-Resource Interference Measurement

An honesty correction to the simplest reading of this architecture:
core budgets are decoupled **logically, not physically**. The four A72
cores share the L2 cache and the DRAM controller, and the VideoCore
shares DRAM with all of them. A presentation worker streaming hundreds
of megabytes per second can slow Core 0 through that shared substrate
even with perfect logical isolation.

Therefore: every release that adds or changes a worker measures the
interference cost — **but the frozen R0375 method cannot produce the
load** *(v1.4, resolving condition 16)*: its guest emits twenty UART
lines and no video, audio or input, so "workers at full load" is
undefined against it. The split is:

- **machine-side figure:** the frozen R0375 method, unchanged — the
  cadence's own instrument;
- **interference delta:** the same machine workload run twice, workers
  idle and workers under a **defined synthetic load** — a worker-load
  workload that does not exist yet and is **owned by the release that
  introduces the first worker** (the SMP Bring-Up release), defined
  there, frozen there, and reused by every later worker release.

Framebuffer and bulk-buffer writes should use memory policies that
minimize shared-cache pollution; the specific mechanisms belong to the
Sec. 13 platform specification, chosen by measurement, not asserted
here.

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
- modify the Strategic Roadmap — **the document that schedules Stages
  5–7, when they are scheduled, is the Roadmap (or its successor
  revision), not this one** *(v1.4, resolving F40)*.

Those decisions remain subject to their own Release specifications and, where architectural, to the ADR process.

---

# 25. Architectural Decision

> **RATIFIED by Francesco, in writing, 2026-08-28** ("OK ratifico il
> principio Exec-Architecture (v1.4 §25)") — the schedule mark "no
> later than ADR-0008's Gate 2 at Paula" is discharged; recorded
> here in place and in the milestone state file.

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
