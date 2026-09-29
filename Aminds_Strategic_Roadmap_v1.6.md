# Aminds Strategic Roadmap — v1.6 (PROPOSED)

> **WITHDRAWN 2026-09-29, never in force.** This draft was built on a reading
> Francesco corrected the same day — *"Forse sono stato poco chiaro e mi
> scuso. Devo rivedere interamente l'architettura di Aminds. Rendendo
> indipendenti tutte le elaborazioni e trascurando il determinismo a ciclo di
> cck."* He then confirmed the shape: **not a second edition beside a living
> Reference, but a re-architecture of Aminds itself** — every component an
> independent process, synchronised **per scanline**, cycle-level determinism
> dropped; the deterministic machine **frozen as a measurement reference**;
> correctness judged by **perceptual equivalence** to it at VBLANK (±1
> scanline, spectral audio); the acceptance set *State of the Art*,
> *Capricorn One*, *Workbench 1.3*. That is a **Manifest v2.0**, drafted
> separately. This file is kept as history of what was proposed and refused,
> including three blind Gate 2 reviews whose findings remain instructive.

## Companion Document to the Aminds Development Manifest

> **APPROVED by Francesco 2026-09-10 ("approvo Roadmap v1.4").** v1.4 is
> the Roadmap in force from that date; v1.3 is superseded and kept for
> history. The Roadmap is **non-normative** — it provides direction, and
> the commitment lives in releases (Manifest §28.2).
>
> What changed against v1.3, and why, is in
> `docs/roadmap_v1_4_covering_note.md`. Between the proposal (2026-08-26)
> and the approval the project executed under it: the Custom Chipset
> milestone closed 2026-09-10 with every component of its order shipped,
> the Platform Output milestone's items shipped inside it (R0436–R0447),
> and the Historical Boot milestone opened the same day.
>
> **v1.5 adds the Platform Input milestone**, on Francesco's instruction
> of 2026-09-13. It also repairs a v1.4 defect found in the same edit:
> Section 7's sequence diagram never listed Platform Output, although
> Section 8's table did. A document that names its milestones in two
> places will eventually disagree with itself, and this one did.

**Document Version:** 1.6 (PROPOSED 2026-09-29, awaiting Francesco's approval)
**Status:** Living Document (non-normative)
**Companion To:** Aminds Development Manifest v1.4 (Living Document, PROPOSED 2026-09-29)

### Revision History

- **v1.0** — Initial issuance. Reconciled with Manifest v1.1: removed the "Release Catalogue" as a separate document (detailed release planning lives inside each Release Document instead, per Section 13); reduced Development Levels from four to three; clarified the relationship between the high-level lifecycle in Section 4 and the authoritative Release Lifecycle Model in the Manifest; updated the Engineering Philosophy to reflect the project's actual team composition; added a Human-Scale Increments policy; corrected the Definition of Done to point to the Manifest instead of restating it.
- **v1.1** — Resolved the open point on ARM64 platform portability (Section 12): validation is deferred, not scheduled within this Roadmap; portability is treated as an opportunity the disciplined HAL boundary leaves open for other developers, not a milestone this project commits to executing.
- **v1.2** — Reconciled with Manifest v1.2: the reference target platform changed from Raspberry Pi 5 to Raspberry Pi 4 (ADR-0002); references updated in Section 3 and Section 12, which now also names Raspberry Pi 5 as the leading candidate for the deferred ARM64 portability opportunity, consistent with the Manifest.
- **v1.3** — Renamed the project from "AMinds" to "Aminds" throughout, matching Manifest v1.3. Editorial change only.
- **v1.4** — Proposed 2026-08-26, approved by Francesco 2026-09-10. Adds the Platform Output milestone between Custom Chipset and Historical Boot, the Custom Chipset component order (CIA A/B → Agnus → Copper → Paula → Blitter → Denise), the prefetch trigger before the Blitter, the per-component performance measurement cadence and the held performance reserve. Details and rationale: `docs/roadmap_v1_4_covering_note.md`.
- **v1.5** — 2026-09-13, on Francesco's instruction. Adds the **Platform
  Input** milestone after Historical Boot and before Historical
  Validation:
  keyboard, mouse, joystick, and floppy drives, the last of these
  virtual, backed by ADF files. Repairs Section 7's sequence diagram,
  which had never listed Platform Output.
- **v1.6** — **PROPOSED 2026-09-29, on Francesco's instruction.** Adds a
  **second track: Aminds Fast**, the Performance Edition that Manifest
  v1.4's Part VI introduces — a machine that abandons determinism
  absolutely and asks how fast an Amiga 500 emulation can run on the
  Raspberry Pi 4 using every core and the GPU. The track's acceptance
  milestone is **State of the Art**: Spaceballs' demo of that name runs
  fluidly and correctly on Aminds Fast. The Reference Edition's track
  (Machine Foundation … Historical Validation) is unchanged in its
  milestones; Historical Validation gains one item, the *State of the Art*
  run Fast depends on. Sections 7,
  8, 9, 12 and 14 are extended; nothing existing is removed. What changed
  and why is in `docs/roadmap_v1_6_covering_note.md`.

---

# 1. Purpose

The Aminds Strategic Roadmap defines the long-term engineering direction of the Aminds project.

Unlike the Development Manifest, this document is **not normative**.

The Manifest defines the immutable engineering principles governing the project.

The Roadmap defines the current strategic direction and may evolve as engineering knowledge grows.

It answers one question:

> **Where is the project going?**

It intentionally does **not** describe the implementation details of individual Releases. Those live inside each Release's own Release Document, as described in Section 13.

---

# 2. Relationship with the Manifest

The Development Manifest is the constitutional document of Aminds.

This Roadmap exists entirely within the architectural boundaries established by the Manifest.

Whenever a conflict exists:

**The Manifest always prevails.**

The Roadmap may evolve.

The Manifest changes only to resolve verified architectural inconsistencies, or — as with v1.4 — on Francesco's deliberate instruction, recorded in its Revision History and ratified by him.

---

# 3. Engineering Philosophy and Team Composition

Aminds is developed by a single human project owner in structured collaboration with an AI Engineering Partner (Claude, operating in an agentic coding role).

This team composition is a deliberate constraint on how the project is planned, not an incidental detail:

- the human owner is **not** a professional software developer and has **no prior embedded systems programming experience**;
- the AI Engineering Partner therefore carries the primary responsibility for producing implementation detail, explaining embedded-specific concepts as they arise, and proposing technical approaches for the human to evaluate;
- final authority remains with the human owner — architectural decisions, Release approval, and vision — exactly as defined in the Manifest's Human and AI Collaboration principle. This authority is exercised through AI-provided explanations, not independent embedded expertise;
- **Bare-Metal Target Validation is necessarily performed by the human directly**, since only the human has physical access to the Raspberry Pi 4 and any future target hardware. Every Release must therefore keep its hands-on validation steps small, clearly sequenced, and independently followable by someone without an embedded background;
- every Release must remain understandable to the project's own human owner today, not only reproducible by a future engineer — an immediate, present-tense application of the Manifest's Future Generations Principle (§8.3), rather than a purely long-term one.

The human owner is responsible for:

- architectural decisions (with AI-provided analysis and options);
- engineering strategy and Release approval;
- hands-on validation on physical target hardware;
- long-term coherence of the project.

The AI Engineering Partner assists implementation, produces specifications and documentation drafts, explains technical trade-offs, and proposes validation procedures — but never defines architecture unilaterally and never holds final approval authority.

---

# 4. Development Lifecycle

Every engineering activity follows the same high-level flow, from open-ended exploration to a permanent artifact:

```text
Research
        │
        ▼
Milestone
        │
        ▼
Release
        │
        ▼
Technical Specification
        │
        ▼
Implementation
        │
        ▼
Validation
        │
        ▼
Freeze
```

This is a simplified, strategic-level view. It guarantees that implementation always follows engineering decisions rather than preceding them.

It is not the authoritative Release lifecycle. The complete lifecycle a Release follows once opened — Release Planning, Specification, Architecture Review, Implementation, Validation, Freeze, Preservation — together with the Engineering Gates 0–5 that formally verify each transition, is defined in the Manifest, Part V (*Release Lifecycle Model* and *Engineering Gates*). This Roadmap does not restate it.

---

# 5. Development Levels

The project is organized into three hierarchical engineering levels.

## Level 1 — Manifest

Defines immutable engineering principles. Normative.

## Level 2 — Strategic Roadmap

Defines long-term project direction and the sequencing of Milestones. Non-normative. This document.

## Level 3 — Release (RXXXX)

Defines a single planned engineering increment, entirely within its own Release folder as structured by the Manifest (§30.2). A Release consists of:

- **Release Document** (`RXXXX_ShortName.md`) — the entry point, where the Release is planned: objective, scope, rationale, acceptance criteria, Gate tracking;
- **Technical Specifications** (`specs/`);
- **Test Assets** (`tests/`, `host/`, `target/`);
- **Validation Reports** (evidence under `host/` and `target/`, summarized in `docs/`).

Each level has a unique responsibility. No level duplicates the responsibility of another.

---

# 6. Research

Research activities exist to acquire engineering knowledge.

Research:

- has no Gates;
- has no Freeze;
- may fail;
- may be discarded.

Research produces knowledge. Releases produce permanent engineering artifacts.

Typical research topics include:

- ARM64 Bare Metal
- Raspberry Pi hardware
- MC68000 architecture
- Amiga custom chipset
- Timing models
- DMA behavior
- Hardware abstraction
- Execution strategies

Given the team composition described in Section 3, Research is also where the AI Engineering Partner builds and shares the embedded-systems context the human owner does not yet have, before that knowledge is committed to a Release.

Research informs future Releases but never replaces them.

---

# 7. Strategic Milestones

The roadmap is organized into major engineering milestones.

Each milestone represents a coherent stage in the construction of the virtual Amiga machine.

```
Research
        │
        ▼
Machine Foundation
        │
        ▼
Machine Skeleton
        │
        ▼
CPU Architecture
        │
        ▼
Machine Timing
        │
        ▼
Memory System
        │
        ▼
Custom Chipset
        │
        ▼
Platform Output
        │
        ▼
Historical Boot
        │
        ▼
Platform Input
        │
        ▼
Historical Validation
```

**v1.6 adds a second track**, the Performance Edition (Manifest Part VI). It
**depends on the Reference track once** — *State of the Art* must run and be
frozen on the Reference before Fast Foundation can pin to it — **and
thereafter neither track gates the other**:

```
Reference Edition ── State of the Art run and FROZEN there first (golden output)
        │
        ▼
Fast Foundation ─── the edition exists; the oracle instrumented; the baseline
        │
        ▼
SMP Bring-Up ────── cores released; join cost, wfe wake-up, coherency — a GO/NO-GO
        │
        ├──────────────────────────────┬──────────────┐
        ▼                              ▼              ▼
Decoupled Presentation            Blitter          Audio
  (entry gate: drop rate)         Worker           Worker
        │                    (entry gate: late fraction)
        ▼                              │              │
Denise Worker                          │              │
        │                              │              │
        ├── GPU Presentation           │              │
        │   (Research, §6 — may fail)  │              │
        └──────────────────────────────┴──────────────┘
        │
        ▼
Batched Machine Clock
        │
        ├────────────── Fast CPU          (Conditional — only if the baseline demands it)
        ▼
State of the Art ── Spaceballs fluid and correct on Aminds Fast
```

---

# 8. Milestone Overview

| Milestone | Primary Objective |
|---|---|
| Machine Foundation | Establish the engineering environment |
| Machine Skeleton | Create the virtual machine architecture |
| CPU Architecture | Build the complete MC68000 model |
| Machine Timing | Reconstruct historical timing behavior |
| Memory System | Implement the historical memory architecture |
| Custom Chipset | Reconstruct the OCS chipset |
| **Platform Output** | **Make the reconstructed machine seen and heard** |
| Historical Boot | Execute original Amiga system software |
| **Platform Input** | **Make the reconstructed machine driveable, and fed** |
| Historical Validation | Demonstrate historical correctness |

**Aminds Fast track (v1.6):**

| Milestone | Primary Objective |
|---|---|
| **Fast Foundation** | The edition exists, its oracle is instrumented against a frozen Reference, and its target is measured |
| **SMP Bring-Up** | Release the cores and measure what a bare substrate can of the seven the research named — a go/no-go before any worker |
| **Decoupled Presentation** | The line publication and the display off the machine core — the safest first gain |
| **Denise Worker** | Denise's pixel composition — the largest single cost — off the machine core |
| **Blitter Worker** | The blitter on its own core, run-ahead permitted, exact at every guest observation |
| **Audio Worker** | Paula on its own core |
| **Batched Machine Clock** | The per-colour-clock dispatch batched between observation points — a deterministic technique, applied where the Reference could not risk it; SIMD across the batch where the participants allow |
| **GPU Presentation** *(Research)* | The VideoCore for the pixel pipeline — may fail |
| **Fast CPU** *(Conditional)* | A faster 68000 — only if the baseline shows it is the bottleneck |
| **State of the Art** | Spaceballs' demo runs fluidly and correctly on Aminds Fast |

---

# 9. Milestone Descriptions

## Machine Foundation

Create the engineering infrastructure required for deterministic development.

The objective is not emulation. The objective is creating a stable engineering environment.

Given the team composition described in Section 3, this milestone also establishes the working rhythm between the human owner and the AI Engineering Partner — the point where the toolchain, the Release process, and the division of labor between the two are exercised for the first time on a low-risk, non-emulation scope.

---

## Machine Skeleton

Create the structural architecture of the virtual Amiga machine.

The objective is defining the relationships between machine components before implementing their behavior.

---

## CPU Architecture

Implement the complete architectural behavior of the Motorola MC68000.

Correctness always has priority over execution speed.

---

## Machine Timing

Reconstruct the historical timing model of the Amiga.

This milestone establishes deterministic execution based on historical timing rather than processor frequency.

---

## Memory System

Implement the historical memory architecture, including address mapping, Chip RAM, ownership rules and memory visibility.

---

## Custom Chipset

Reconstruct the complete OCS chipset. The objective is historical
machine behavior rather than hardware imitation.

### Component order

Manifest §19.5 and §19.6 require the Copper and the Blitter as
first-class models, and §19.2 makes Agnus responsible for coordinating
them. Both were absent from the order recorded at R0397, and are placed
here:

1. **CIA A**, then **CIA B**
2. **Agnus**
3. **Copper**
4. **Paula**
5. **Blitter**
6. **Denise**

The Copper sits after Agnus because it wakes on beam comparisons and
needs the beam counters Agnus owns. The Blitter sits late because it is
the first real competitor with the CPU for arbitrated slots — see the
trigger below.

### Already in hand before this milestone opens

- **The fixed DMA slot grid** (R0395) — AHRM Figure 6-9's allocation as
  checked data: 27 fixed slots per line, none of them CPU-eligible.
  It is **data, not arbitration**; Agnus builds the arbiter on top of
  it. Bitplane DMA is deliberately absent, being conditional on the
  display window, `DDFSTRT`/`DDFSTOP` and resolution — that is Agnus's
  first real piece of work.
- **The bus trace instrument** (R0396) — per-cycle records with
  instruction boundaries in the stream and a divergence comparison
  mode, off by default. It is how DMA contention gets **observed
  rather than argued**, and hypotheses H-2 and H-3 are the first
  things it should be pointed at.
- **Machine profiles** (R0394) — PAL and NTSC both composable, and a
  machine can be asked which it is. Agnus is the first component that
  needs the answer.

### The HAL interface obligation, at Paula

**ADR-0008 registers this and the Roadmap now carries it.** Its Future
Implications require the decision be revisited *"no later than the
first Release that gives a real emulation-core component (most likely
Paula's audio output in the Custom Chipset milestone, or a hardware
tick source in the Machine Timing milestone) an actual reason to call a
platform service"*, and require **that release's own Gate 2 to
reference ADR-0008 explicitly** and design the deferred abstract HAL
interface together with its host-side mock.

Paula is where that fires. The obligation is ADR-0008's; this entry
exists so the document that decides *order* carries it too.

### The prefetch trigger: before the Blitter

**This records a decision Francesco took on 2026-08-26. It does not
reopen it.** Prefetch **will** be implemented; the question was when,
and the answer is before the Blitter release.

The reasoning, cited to its sources rather than asserted here:

- The model performs **one read fewer** than the documented figure in a
  set of forms the class-P exception-list entries enumerate — verified:
  **X-P1** (`Bcc.B` taken, `BRA.B`), **X-P8** (`BRA.B`), **X-P9**
  (`BSR.B`), **X-P10** (`DBcc`, cc false, counter expired) and
  **X-P11** (four `JMP`/`JSR` forms). The whole class is a consequence
  of disclosed simplification **DS-1**.
- **ADR-0015 Decision 5** charges the compensating time as a boundary
  remainder of `n/2 − 2·cpu_word_cycles` CCK *"through the same
  catch-up loop (idle CCKs tick Timing and participants; **no arbiter
  test**)"* — quoted verbatim, verified.

So total elapsed time is correct, and what differs is which CCK slot
the CPU occupies. That is inconsequential while nothing competes with
the CPU for arbitrated slots, and stops being inconsequential the
moment the Blitter does.

**The implementation is a future release with its own ADR and its own
Gate 2, and Gate 2 owns the design question** — a full pipeline against
modelling only the bus access without holding a queue. Manifest §28.5
places design questions at architecture review; this Roadmap does not
decide it.

**What a prefetch model does NOT close**, so this document does not
over-promise: R0378's Gate 0 established that the **stacked program
counter** still diverges, because the manual calls it *"unpredictable."*
A pipeline closes the group-0 frame's IR word, not its PC words.

### Performance measurement cadence

Measured on the reference platform 2026-08-25 (R0375, R0377): **5.095 s
of wall clock for 38.000 s of Amiga time — 7.45× real Amiga speed**,
`-O2`, MMU and caches, generic timer at 54 MHz. The development host
(Apple M1 Pro, `-O3`) runs the same workload at 49.38×.

R0377 calls 7.45× comfortable headroom *"because the Custom Chipset
milestone will spend some of it."*

**Nobody has measured what the chipset costs.** This entry is therefore
a cadence, not a prediction. The reason a cadence is needed rather than
one measurement at the end: chipset work is paid **per CCK, not per
instruction** — 3,546,895 CCK per second in PAL — and a single
end-of-milestone figure would say that the budget was overspent without
saying where.

**Recommended: measure after each component in the order above.** The
method is frozen and needs no invention —
`releases/R0375_Guest_On_Hardware/target/validation_report.md`, the
same frozen binary, the same capture, diffed against the committed
golden.

**Execution is Francesco's alone**, per the standing exception in
`CLAUDE.md`: Bare-Metal Target Validation on physical Raspberry Pi 4
hardware is performed by him and by nobody else.

### The performance reserve, held and unspent

Two levers were registered in R0374 §8 and deliberately not taken:

- **`-O3` rather than `-O2`** — *"Raising it further is a separate,
  later"* decision with its own measurement;
- **`-mcpu=cortex-a72` rather than the generic AArch64 baseline.**

They are recorded here as a **held reserve**, not as tasks. Spending
them while the margin is comfortable would teach little; they are what
the project has in hand if the chipset consumes more than expected.

---

## Platform Output

**New in v1.4.** Make the reconstructed machine seen and heard.

### Why it needs a place of its own

The Manifest covers this thoroughly — §14.4 lists the HAL's
responsibilities, §21.3 fixes the display pipeline (*Video State →
Display Representation → Platform Output Layer → Physical Display*),
§21.4 the audio pipeline, §1.5 requires low-latency input and accurate
display timing, and §34.5 includes framebuffer and audio timing in
target validation.

But no line of code exists for any of the three: `src/hal/rpi4/`
contains boot, MMU, UART0 and the guest loader. And the Roadmap went
from Custom Chipset straight to Historical Boot without naming display,
audio or input.

**This is not an undiscovered gap.** ADR-0008 registers it with a
trigger. It was a correctly registered gap missing from the document
that decides order.

### Why a milestone, and not a release inside Custom Chipset

The concrete problem is Denise: she generates pixels, and without a
framebuffer she is **not observable, and therefore not validatable** —
which Manifest §34.7 makes mandatory.

ADR-0008's trigger fires at Paula, in time for the **interface**. It
does not fire in time for a **VideoCore mailbox framebuffer bring-up on
the Pi 4**, which is separate platform work of a different kind: it is
bare-metal hardware bring-up, not emulation modelling, and it is
Target-Side work whose validation only Francesco can perform.

Bundling that inside Custom Chipset would put a hardware bring-up on
the critical path of a modelling milestone. **A milestone of its own,
placed between Custom Chipset and Historical Boot, is the honest
shape** — with one qualification recorded: *if Denise's validation
cannot wait, an explicit framebuffer release inside Custom Chipset,
placed before Denise, is the alternative.* That is Francesco's call and
the Roadmap does not foreclose it.

### The fidelity question needs its own ADR

Mapping 320×256 PAL onto a modern HDMI output is a **preservation
decision**, not only a technical one — Manifest §1.5 speaks of
*"preservation of the original interaction experience."* Integer
scaling, aspect ratio, scanline treatment and frame pacing are all
choices about what is being preserved.

**Named here, not decided here.** It needs an ADR of its own, owned by
the first display release.

---

## Historical Boot

Execute original Amiga system software using the reconstructed machine.

The objective is the first successful historical software execution.

---

## Platform Input

**New in v1.5**, on Francesco's instruction of 2026-09-13. Make the
reconstructed machine **driveable, and fed**.

Its scope, in his words: *"la gestione della tastiera, del mouse, del
joystick e dei lettori floppy (questi ultimi virtuali via file adf)."*

### Why it needs a place of its own

Platform Output made the machine **seen and heard**. Manifest §1.5 asks
for more than that — it requires *low-latency input* alongside accurate
display timing — and §14.4 names both input and storage as HAL
responsibilities. A machine that cannot be typed at, pointed at or
given a disk is a machine that can be watched but not used.

It is also the precondition for the milestone after it. **Historical
Validation cannot begin without this one**: software that cannot be
driven and cannot be handed a diskette cannot be validated against
anything. Section 14's completion criterion — *"original system
software executes correctly"* — runs through here.

### What it is NOT starting from zero, stated precisely

The pattern is the same in all three cases, and it is worth naming
because it changes what the milestone is for: **the machine side is
largely built, and every seam it exposes is unoccupied.**

- **Keyboard.** R0419–R0424 shipped *both* halves — the Pi-side ingest
  and the RP2040 keyboard firmware (ADR-0034), with a packet contract
  between them. **It has never been exercised on hardware.** Every
  target capture in the repository reads `present=false`, `events=0`.
  Built, and never once seen to work.
- **Mouse and joystick.** R0418 shipped the machine side —
  `JOY0DAT`/`JOY1DAT`/`JOYTEST`, `POTGO`/`POTGOR`, the quadrature
  counters and the potentiometer pins — with `am_chipset_joy_pins` and
  `am_chipset_pot_pins` as its seams. **Their only callers are tests.**
  No HAL feeds them, and no physical device has ever reached them.
- **Floppy drives.** R0416 shipped the whole Paula-side controller (the
  seven registers, read and write DMA, the arming interlock, WORDSYNC,
  DSKBLK and DSKSYN) and R0452 the four CIA sense lines with the
  ratified configuration *DF0 present and empty*.
  `am_chipset_disk_input`/`am_chipset_disk_output` are the seam, and
  their only callers are tests and research instruments. **There is no
  drive, no medium, no MFM layer and no ADF.**

So this milestone is not mostly modelling. It is mostly **occupying
three named, unoccupied seams**, and validating a fourth path that was
built and never proven.

### The floppy is the largest part, and the least like the others

Keyboard, mouse and joystick are devices that *deliver events*. A
floppy drive is a mechanism with a **medium**, and it needs three
things none of the others do:

- an **MFM layer** — the encoding trackdisk actually reads, with
  sectors, headers and checksums. R0449's Gate 0 established this the
  expensive way: a hand-fed stream of syntactically valid words
  completed its DMA and Kickstart still parked in exec's idle STOP.
  Words are not enough; structurally correct sectors are.
- a **drive mechanism** — motor, step, direction, side and head
  position, none of which anything reads today, plus sense-line
  semantics that are currently constants.
- a **storage path**, because the ADF files live in a directory on the
  Raspberry Pi 4's SD card (Francesco, 2026-09-12) and the HAL has no
  storage of any kind.

**The guest's writes must persist across a power cycle** — Francesco,
2026-09-13: *"la persistenza è un requisito non negoziabile."* A design
whose changes vanish at power-off is not a smaller first step; it is an
intermediate configuration, which this project does not build.

### Releases already open under it

- **R0462** — the drive and the medium layer (ADR-0055 has called it
  "release 2" since 2026-09-10).
- **R0463** — the SD storage path (ADR-0059, proposed).

Both were opened under Platform Output before this milestone existed,
because the work was needed and had nowhere to live. They belong here.

### What it does not include

Persistence of anything other than the medium; a second physical drive;
external drives and their device I.D. sequence, which ADR-0055 D1 puts
out of scope; and any parallel or serial port device. Those are
recorded where they arise, with owners and triggers, and are not
scheduled here.

---

## Historical Validation

Validate the reconstructed machine against historical software.

Success is measured by architectural correctness rather than the number of supported applications.

*v1.6:* this milestone also owns the one piece of Reference work the Fast track depends on — running *State of the Art* to completion on the Reference Edition, on host and board, and freezing the release that does, so that Fast Foundation has golden output to pin to.

---

## The Aminds Fast Track (v1.6)

*Manifest v1.4 Part VI governs this track. Every milestone below is a
release sequence under the ordinary Gates, in the same repository and the
same identifier sequence as the Reference Edition (§41.1). The design basis
is the Deterministic Temporal Parallelism research track (R0485–R0494,
R0499), whose map of the machine's participants, observers and slack is what
made these milestones nameable before a line of Fast code exists. **Their
order rests on Capricorn One's profile, because State of the Art's does not
exist yet; it is provisional until Fast Foundation's baseline.***

## Fast Foundation

**The edition exists, its correctness oracle is built, and its target is
measured.** Three deliverables, none of them optimisation:

1. **The tree.** `src/fast/` created as a copy of the Reference machine
   model (§40.1) **and its headers**, with **Fast's own platform-integration
   layer** on the shared substrate — preceded by an **include audit** that
   fixes, from the code, which HAL files are substrate and which are the
   Reference's (today `am_fb_rpi4.h`, `am_pmu_rpi4.c` and `link.ld` are the
   Reference's) — its image
   announcing its edition on the UART. From this point it diverges freely.
2. **The oracle instrument** (§40.4). Correctness is *defined* by Manifest
   §39.3 — the machine's per-field image and audio sample stream identical to
   the Reference's in Amiga time, by exact hash — so this milestone does not
   define it; it **instruments** it: the Reference's output exporter, Fast's
   matching streams on host and board, the comparison, and the proof that the
   oracle fails what it should.
3. **The baseline — which requires the Reference Edition first.** *State of
   the Art* has **never run on the Reference Edition**; the only trace of it
   in the record is the copied ADF. Before Fast exists it must: run to
   completion on the Reference, on the host and on the board, be profiled
   there (line-level with `gprof -l` at `-O3`, phase-anchored, N ≥ 5 passes —
   the discipline R0499's review forced and R0500 applied before it was
   abandoned), and have its golden output recorded from a **frozen** Reference
   release. **The Fast track therefore depends on the Reference track once,
   here, and thereafter by pin**; §14's "either may finish first" holds only
   after this milestone.

Also here, because they need no released core: the **two host-side
quantities** of R0499 §12's seven — item 2's rate (the instrument R0494 §3.4
specified) and the presentation worker's net Core 0 saving against
ADR-0048's regression.

Acceptance: the number Fast must beat; the oracle **instrumented** as
Manifest §40.4 requires — the Reference's output exporter, the board-side
per-field hash stream, a corpus of deliberately broken builds the oracle
demonstrably fails, and N — with correctness itself already *defined* by
§39.3; and the Reference release Fast is pinned to, named.

## SMP Bring-Up

**Release the cores and measure, of the seven quantities the research
named, the three a bare substrate can — a go/no-go before any worker is
built.** The scope is what a Cortex-A72
cluster under Aminds' control requires, derived from the Arm Architecture
Reference Manual and the BCM2711 datasheet and from nothing inherited (on
Francesco's instruction, the Reference's earlier multi-core design document
is not an input): secondary-core release protocol; per-core stacks **and
per-core `VBAR_EL1` vector tables with per-core fault handling** — a data
abort on a worker core is a disclosed platform fault, not a silent hang;
coherency enablement against the Authorized sources; **interrupt-controller
bring-up and routing**; inter-core signalling; **enabling the FPU and SIMD unit on every core**
(off in today's image: `-mgeneral-regs-only`, no `CPACR_EL1` write), with
floating-point state saved across exceptions and a Fast compile-flag set;
and, as the first worker,
whichever has **zero fidelity exposure** — a diagnostic consumer is the
natural candidate, decided at the release's own Gate 0. All of it in the
shared substrate
(Manifest §40.2), **all of it on the boot path Core 0 runs**, so every step
passes the Reference's host verification and a board benchmark before it
ships. **It cannot open without a source ruling from Francesco** (ADR-0062
F-R7): the two named sources do not cover the firmware's core parking, which
`boot.S` itself calls undocumented, nor `CPUECTLR_EL1.SMPEN` (the Cortex-A72
TRM), nor the interrupt controller (Arm's GIC documentation).

Acceptance — **the go/no-go, and only what a bare substrate can measure**:
of R0499 §12's seven never-measured quantities, the three that need a
released core and no worker — **the cross-core join's real cost, the `wfe`
wake-up, and the cluster-coherency precondition** — measured on this
Cortex-A72. The two host-side ones belong to Fast Foundation; the remaining
two need the worker they describe and become **entry gates**: the **late
fraction** at the Blitter Worker's opening, the **drop rate** at Decoupled
Presentation's. **If the join cost alone shows that no worker can pay for
itself, the Fast track stops here with an honest number, and that is a valid
result.**

## Decoupled Presentation

**Denise's output consumed on a second core.** The presentation worker of
R0493 §2.4 and R0494 §2.2 — the line publication queued to another core and
the framebuffer write off it; Core 0 posts the flip, as R0494 has it. One
field of latency is **Fast's own choice** under §39.4, not the research's.
**Entry gate:** the drop rate, measured on the first worker build. R0494
proved this candidate never touches the machine's history,
which is why it is first: the machine core loses the presentation cost and
nothing about the guest's execution changes.

Acceptance: oracle passes on host and board; machine-core time per field
falls by a measured amount **in board units** (capacity, the R-PO stage's
instrument); the drop rate under load is measured and disclosed as fluidity,
never folded into correctness.

## Denise Worker

**Denise's pixel composition — the largest single cost — off the machine
core.** Denise is the largest single participant on every **host** profile
in the record — 27.3 % (R0485 via R0499 §1, from a window R0500 later found
straddles two phases), 26.37 % (Capricorn One's heavy phase) and 32.50 %
(the Workbench boot), the last two from R0500 before its abandonment
[M, host; not board figures; *State of the Art* has never been profiled] —
and Decoupled Presentation moves
only her *output*, not her *work*. This milestone moves the composition
itself — planar-to-pixel, palette, sprites, collisions — to a worker, and
reconciles with the machine at the one place the guest can see Denise's
result: **CLXDAT reads**, where the collision state must be exactly what the
Reference would have produced at that Amiga-time instant. The research
classed "Denise beyond the line" a representation question and declined it
**on economics** — *"at most 1.3 host points"* for the deferrable part, and
*"inherits every objection of 2.1"* (R0493 §2.3) — not on determinism. Fast
takes it on because, with the whole composition off the core rather than the
flush's share alone, the mass is **at most** Denise's 26–32 host points and
not 1.3 — *at most*, because the per-clock landing stays on Core 0 (R0486's
1.4 %) and the split between what moves and what stays is **unmeasured**
(R0500's second finding); R0493 §2.3 also warned the cross-core form has a
*"smaller mass per unit of slack"*, which Fast Foundation's baseline must
price. Its
reconciliation points, all of them: **CLXDAT reads** (clear-on-read),
**CLXCON writes**, and the time-stamped register-write log the composition
replays from. It follows Decoupled Presentation, whose queue it consumes.
**Expected means: integer NEON** — planar-to-pixel conversion and palette
lookup are the textbook SIMD workload, and integer NEON reproduces the
Reference's integer pixel arithmetic exactly, as §39.3 requires.

Acceptance: oracle passes — including on software that reads CLXDAT — and
Denise's share is measurably gone from the machine core in board units.

## Blitter Worker

**The blitter on its own core, run-ahead permitted, exact at every guest
observation.** The DTP track's best-supported candidate (R0493 §2.1), which
R0494 **proved exact** under three invariants — a complete snapshot, results
materialised at the observation points, the worker never writing machine
state — and refused only because its cross-core cost had never been measured.
**Fast owes exactly what R0494's invariants already required** — a complete
snapshot at BLTSIZE, results materialised at every Amiga-time flush clock,
the worker never writing machine state — and adds nothing looser: the D-word
landing stays on the machine core (R0493 `:91`), and DMACONR's BBUSY and
BZERO, and every D word the guest reads, are exactly what the Reference would
show at that Amiga-time instant. What Fast adds is only the place to build
it. **Entry gate:** the late fraction, measured on the first worker build. It
goes
after SMP Bring-Up's go/no-go, because R0493 §2.1 puts its worst case at a
**loss** if the join is expensive.

Acceptance: oracle passes on blitter-heavy software; the blitter's share is
measurably gone from the machine core **in board units**.

## Audio Worker

**Paula on its own core.** The mix, the filter and the delivery on a core
of their own, with a deep buffer. R0493 ranked this candidate last **because
its mass was the smallest bounded and the rest unmeasured** — not because of
determinism — and made it conditional on a sink-attached profile that has
still not been taken. That profile is part of Fast Foundation's baseline;
this worker's expected gain is whatever it measures, and no more.
**Expected means: integer NEON** for the four-channel mix and the five-pole
filter (Q30/Q12 in the Reference; R0498's board reading put that path at
≈ 268 ns per invocation, ≈ 400 A72 cycles for ~15 multiply-accumulates —
far above what the arithmetic costs, and a SIMD candidate). Floating-point
here only if the oracle proves the sample stream bit-identical (§40.3).

Acceptance: oracle passes on audio; no underrun on the board under the
heaviest phase the baseline measured.

## Batched Machine Clock

**The per-colour-clock dispatch batched between observation points.** On the
machine core, after the workers have left it: the Reference steps every
participant every colour clock, and the *per-clock* part of that dispatch
measured **15.66 points** of Capricorn One's heaviest phase (R0500, before its
abandonment; 16.45 with the per-step part). Fast advances the machine
event-to-event between the points where the guest can observe it. **This is
a deterministic technique** — it was the Reference's own optimisation target
O-3 — and it is here not because Fast may do what the Reference may not, but
because Fast, judged only at observation points and with fewer participants
left on the core, can apply it far more aggressively without the Reference's
regression risk.

Acceptance: oracle passes; machine-core time per field falls by a measured
amount in board units; the residual is profiled so that Fast CPU is decided
on evidence.

## GPU Presentation *(Research, Roadmap §6)*

**The VideoCore VI for the pixel pipeline** — planar-to-chunky conversion,
palette lookup and scaling on the GPU instead of an ARM core. Bare-metal V3D
programming on the Raspberry Pi 4 is uncharted for this project. This
milestone is **Research**: no Gates, no Freeze, it may fail and may be
discarded. If it produces a working path it is promoted to releases under
§7.6; if not, its findings are recorded and Decoupled Presentation stands.

**It cannot start without two rulings from Francesco**, because the
BCM2711 datasheet does not document the V3D block at all: which sources are
admitted as ground truth for the GPU (Manifest §4.3.1's second family has
none for it today), and whether any Mesa-derived code may be read or used —
the third-party code policy admits FatFs alone and states it is not a
precedent.

## Fast CPU *(Conditional)*

**A faster 68000 — only if the evidence demands it.** R0487 bounds the CPU's
share at ≤ 10.5 % on Capricorn One's heaviest phase; whether *State of the
Art*'s 3D
arithmetic puts it higher is a **hypothesis** — the demo has never run on any
edition — and Fast Foundation's baseline is what turns it into a number. This
milestone is **opened only if** the
Fast Foundation baseline and the post-Batched-Machine-Clock profile show
the 68000 as the residual bottleneck. Its first form is an interpreter with a
cheaper instruction path **that still charges every DMA-stolen cycle** — the
68000's bus accounting is Class A coupling (R0499 §1) and a CPU that stopped
paying for contention would fail the oracle on the first raster-synchronised
effect; dynamic recompilation is a last resort and needs its own ADR.

## State of the Art

**Spaceballs' *State of the Art* runs fluidly and correctly on Aminds Fast,
on the board.** *Fluidly*: paced, no `ratio` below 100 anywhere in the demo
— `ratio` being Fast's own governor's measure of Amiga time delivered against
real time, defined in Fast Foundation — **and a bound on presented fields
dropped or late**, since §39.3 moves those out of correctness and into here;
the bound is Fast Foundation's to set and this milestone's to meet.
*Correctly*: the oracle passes **exactly**, on the board's own per-field hash
stream, for the whole demo, over N runs. And the answer to Manifest §38.1: **the measured capacity above
real time, unpaced**, for this demo and for the Reference Edition's own
benchmarks.

This is the track's acceptance milestone and the only one Francesco's board
sitting has to confirm end to end.

---

# 10. Engineering Policies

## Incremental Progress

Every Release introduces exactly one new architectural concept.

## Observable Progress

Every Release must produce a visible engineering result.

## Human-Scale Increments

Every Release must be small enough that its Bare-Metal Target Validation can be performed, hands-on, by the project's non-expert human owner, following documentation produced by the AI Engineering Partner without requiring prior embedded systems knowledge.

## Freeze Before Progress

No Release becomes the foundation of the next Release until it has been successfully frozen.

## Rollback

If validation fails, development returns to the most recent frozen Release.

---

# 11. Definition of Done

The authoritative Definition of Done that every Release must satisfy is defined in the Manifest, Part V, Chapter 32. This Roadmap does not restate it.

---

# 12. Scope

This roadmap is intentionally limited to the historical reconstruction of the original Amiga 500 OCS architecture, on the reference platform defined in the Manifest (Raspberry Pi 4).

**v1.6 adds one thing to that scope and changes nothing else in it: the Aminds Fast track** (Manifest Part VI) — a Performance Edition of the same Amiga 500 OCS machine, on the same platform, judged for correctness against the Reference Edition rather than against the historical record. It is not a second machine family and not a second platform; it is the same machine, asked a different question. **This supersedes, for the Fast track only, Francesco's decision of 2026-09-24 that no new milestone be added**; the Reference track keeps that decision.

Future systems — including ECS, AGA, Amiga 1200, Amiga 4000, RTG, PPC or other extensions — are explicitly outside the scope of this roadmap. Those systems will be addressed by future roadmap revisions.

The Manifest (§13.6) establishes ARM64 platform portability beyond Raspberry Pi 4 as an architectural objective, and names Raspberry Pi 5 as the leading candidate for that future demonstration (§13.2, per ADR-0002). This Roadmap deliberately does not include a milestone for demonstrating it: maintaining the HAL boundary with discipline (§14.4) is already required of every Release from R0002 onward, at no extra cost, but actually implementing and validating a second-platform port is a separate engineering effort that this Roadmap's team does not commit to executing. Portability is treated as an opportunity the disciplined architecture leaves open to other developers, to be picked up — by this project or by others — after Historical Validation, per Section 14.

---

# 13. Relationship with Individual Releases

This document intentionally avoids describing individual Releases beyond the Milestone they belong to.

There is no separate Release Catalogue document. Detailed engineering planning — objective, scope, rationale, acceptance criteria — lives inside each Release's own Release Document (`RXXXX_ShortName.md`), the entry point of the Release folder structure defined in the Manifest, §30.2. A Release is first planned there, then progressively detailed by its own Technical Specifications, Test Assets and Validation Reports as it moves through the Engineering Gates.

The Roadmap defines the destination and the order of Milestones.

Each Release Document defines its own journey.

---

# 14. Completion Criteria

The Strategic Roadmap is considered complete when:

- the historical Amiga 500 OCS architecture has been reconstructed;
- original system software executes correctly;
- deterministic validation has been achieved;
- the resulting machine fully complies with the Aminds Development Manifest.

**The Aminds Fast track (v1.6) is complete when** *State of the Art* runs fluidly and correctly on Aminds Fast on the board, and the measured capacity above real time is recorded — the answer to Manifest §38.1. Its completion is independent of the Reference Edition track's **after Fast Foundation**, which requires *State of the Art* to have run and been frozen on the Reference first; thereafter either may finish first.

At that point, a new Strategic Roadmap may be created for future machine families or for ARM64 platform portability, while preserving the same engineering principles. Such a roadmap is not necessarily executed by this project's original team: the disciplined HAL boundary maintained throughout this Roadmap is what makes that future work possible for other developers, whether or not this project's owner carries it out directly.
