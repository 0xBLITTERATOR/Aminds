# Aminds Strategic Roadmap — v2.2
## Companion Document to the Aminds Development Manifest

> **v2.2 — proposed 2026-11-16 on Francesco's instruction ("Q1:a; Q2:a, Q3:a, Q4:a", as received) and APPROVED by him the same day ("Roadmap v2.2: «approvo» ; Q5, il font: a, disegnato da noi", as received); in force.** It adds one milestone, **Disk Menu**: an on-screen menu on the board to choose the diskette in DF0 from the card's catalogue. Nothing else changes. Why, the decisions it carries and the questions still open are in `docs/roadmap_v2_2_covering_note.md`.
>
> **v2.1 — proposed 2026-10-02 with Manifest v2.1 and APPROVED by Francesco the same evening; in force.** What changes against v2.0: the Scanline Skeleton keeps the Reference's bus loop whole as one **bus process** and the independent components are Denise, Paula's output, the HAL-side models' host-facing halves and presentation (Manifest v2.1 revision entry; `docs/manifest_v2_1_covering_note.md`).
>
> **v2.0 — proposed and APPROVED by Francesco on 2026-09-29.** The history below is v1.4's and v1.5's
> banners, kept as written. The Roadmap is **non-normative** — it provides direction, and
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

**Document Version:** 2.2 (approved by Francesco 2026-11-16; v2.1 approved 2026-10-02; v2.0 approved 2026-09-29)
**Status:** Living Document (non-normative)
**Companion To:** Aminds Development Manifest v2.2 (ratified 2026-11-09)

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
- **v2.0** — **Proposed 2026-09-29 on Francesco's instruction and approved by him the same day**, as the
  companion of Manifest v2.0. The cycle-exact reconstruction the v1.x
  milestones built — Machine Foundation through Historical Boot frozen,
  **Platform Input still open** — becomes **the Frozen Reference** (Manifest
  §2.3.1) once its remaining releases are dispositioned. Revisions 2 and 3
  (same day) applied two blind Gate 2 reviews' findings; see the covering
  note, and the
  Roadmap's destination changes: **the scanline machine** — every
  component an independent process, a barrier per line, determinism at
  the scanline and not the colour clock — measured against the Reference
  by a Perceptual Oracle and demonstrated on the acceptance set, ending at
  ***State of the Art*: fluid and correct on the board.** Historical
  Validation, never opened under v1.x, is absorbed: its objective is now
  met by the Oracle against the Reference. Sections 7, 8, 9, 12 and 14 are
  rewritten; Sections 1–6 and 10–11 stand. The withdrawn v1.6 draft and
  its three blind reviews are history; the facts those reviews established
  about the platform carry over unchanged and are cited where they bind.
- **v2.1** — Proposed and approved 2026-10-02 with Manifest v2.1, on Francesco's choice A2. The Scanline Skeleton's content and the Independent Components' list change: one bus process (68000, Copper, Blitter, Agnus arbitration, audio and disk DMA, the drive, the serial port, CIAs) kept from the Reference; Denise, Paula's output, the HAL-side models' host-facing halves and presentation as the independent processes; no cross-core wait; the SMP Substrate's go/no-go restated over the new dependency graph and the expected headroom stated in advance as an Amdahl estimate (about 1.4–1.5× on the acceptance set's profiles, from Denise's measured host share). Milestone names and order unchanged.
- **v2.2** — Proposed and approved 2026-11-16 on Francesco's instruction (his answers to the OSD research's questions: "Q1:a; Q2:a, Q3:a, Q4:a"). Adds the **Disk Menu** milestone, a branch beside SIMD Paths: an on-screen menu, opened by F12, that chooses the diskette in **DF0** from the card's catalogue while the machine keeps running. External drives DF1–DF3 are **not** in it (his Q2 a): they would change what the Frozen Reference is compared on, which needs its own decision (Manifest §2.3, §2.3.1). The research it rests on: `docs/research/osd_hal/` and `docs/research/osd_drives/` (branches `research-osd-hal`, `research-osd-drives`).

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

The Manifest changes to resolve verified architectural inconsistencies, or — as with v2.0 — on Francesco's deliberate instruction, recorded in its Revision History and ratified by him.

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

**Built under v1.x — the cycle-exact reconstruction that becomes the Frozen
Reference:** Machine Foundation → Machine Skeleton → CPU Architecture →
Machine Timing → Memory System → Custom Chipset → Platform Output →
Historical Boot, all frozen; **Platform Input, open** — at least R0472
plainly so, and the ledger's status cells stale in places — its remaining
releases dispositioned by the first v2.0 milestone from each release's own
document. (Historical Validation,
never opened, is absorbed by the Oracle below.) **v2.0 reverses the
2026-09-24 decisions that no new milestone be added and that follow-on work
sit inside Historical Validation**; the two 100 % benchmarks of 2026-09-21
survive as the Reference's board baselines.

**v2.0 — the scanline machine:**

```
Frozen Reference ── the v1.x machine tagged, kept buildable, State of the Art run on it
        │
        ▼
Perceptual Oracle ── rows exact except beside estimated events (none under v2.1), audio spectrally (exact under v2.1); proved against broken builds
        │
        ▼
Scanline Skeleton ── the barrier, the bus process kept from the Reference, Denise one line behind, one core; Workbench passes the Oracle exactly
        │
        ▼
Independent Components ── the HAL-side models' host-facing halves, presentation; Denise and Paula's output hardened as workers — one release each, one core
        │
        ▼
SMP Substrate ── cores released, FPU/SIMD on, coherency, signalling; barrier cost measured — a GO/NO-GO
        │
        ▼
Components on Cores ── the barrier across cores; the speedup measured on the board
        │
        ├────────────── SIMD Paths (Denise composition, Paula mix and filter)
        │
        ├────────────── Disk Menu (v2.2: F12 opens it; the diskette in DF0 chosen from the card)
        │
        ├────────────── GPU Presentation  (Research, §6 — may fail; needs source rulings)
        ▼
State of the Art ── fluid and correct on Aminds, on the board; capacity measured
```

---

# 8. Milestone Overview

*v1.x milestones — Machine Foundation through Historical Boot frozen, Platform Input open — see Section 9A.*

| Milestone (v2.0) | Primary Objective |
|---|---|
| **Frozen Reference** | Tag the cycle-exact machine, keep it buildable, run the acceptance set on it, export its golden output |
| **Perceptual Oracle** | The comparison instrument — local event-bound rows, spectral audio, progress per stage — proved against builds it must fail |
| **Scanline Skeleton** | The barrier, the bus process kept whole from the Reference, Denise one line behind, on one core; Workbench 1.3 boots and passes the Oracle exactly |
| **Independent Components** | The HAL-side models' host-facing halves and presentation detached (their machine-facing steps stay at the barrier); Denise and Paula's output (detached by the Skeleton) hardened as worker candidates; each passing the Oracle |
| **SMP Substrate** | Cores released, FPU/SIMD enabled, coherency and signalling; the barrier's cost measured — a go/no-go |
| **Components on Cores** | The barrier across cores; the speedup measured in board units |
| **SIMD Paths** | Integer NEON in Denise's composition and Paula's mix and filter |
| **Disk Menu** *(v2.2)* | An on-screen menu on the board, opened by F12, to choose the diskette in DF0 from the card's catalogue; the machine keeps running; the Oracle untouched |
| **GPU Presentation** *(Research)* | The VideoCore for the pixel pipeline — may fail; cannot open without two source rulings |
| **State of the Art** | Spaceballs' demo fluid and correct on the board; the capacity above real time measured |

---

# 9. Milestone Descriptions

## 9B. The v2.0 Milestones

*Manifest v2.1 governs. Every milestone is a release sequence under the ordinary Gates. Facts established by the withdrawn v1.6 draft's blind reviews are cited where they bind; they were verified in the code and remain true.*

### Frozen Reference

**Close what is open, make the acceptance set run, then name the Reference by commit and take from it everything the new machine will be measured against — in that order.** **(1)** At Gate 0, **sweep every release's own document** — the ledger's status cells are stale in places, and a list written from them named four frozen releases as open — and disposition each release without a freeze block (today at least R0472) as frozen, abandoned or carried; close the ADR-refusal scope Francesco paused on 2026-09-29; and dispose of the in-force ADRs that specify per-slot behaviour (ADR-0015, ADR-0016, ADR-0036 among them) as Reference-only or superseded. **(2)** Run the acceptance set on the cycle-exact machine, **on the host and on the board**, and correct it through ordinary releases until it meets a **stated criterion** — for *State of the Art*, which has never run on any build, the criterion is Francesco's judgement by eye and ear plus a stable board `ratio` trace, under the secondary evidence class he admitted (gross outcome only). This is likely the milestone's dominant cost. **(3)** Only then: name the commit, **copy the machine tree and headers whole** into the Reference's own tree (Manifest §2.3.2) with its own build target, and export the golden output. The Reference changes thereafter only through a release correcting a behaviour proved wrong against ground truth. Then, on the named Reference: profile the acceptance set phase-anchored; **measure the highest blit-start rate per line in its heavy phases with `WaitBlit` between blits**, the number that decides Manifest §17.3's provisional choice on when a blit starts; and **export the golden output** for the whole acceptance set: every frame at VBLANK, the audio stream, and the frame count at each stage of each title.

Acceptance: no open v1.x release; the Reference named by commit and building from its own tree; the exporter; golden output for the three titles; **an input record-and-replay format and scripted disk changes**, without which "the same input sequence" cannot be reproduced for Workbench or Capricorn One; and the board `ratio` of each title — the baseline the scanline machine must beat.

### Perceptual Oracle

**The comparison instrument Manifest §17.8 defines, built and proved.** Audio: the DMA stream exactly where exact; the output spectrally over 20 ms windows within a decibel tolerance this milestone **derives** from a stated basis — the Reference's *board* run-to-run resampling variation, which exists and is measured (its host runs are deterministic and give none), or a stated psychoacoustic floor — not from a number that makes a test pass. Frames: rows exact, except within one line of an estimated-position event where a displacement inside its error bound explains the difference, with a per-frame cap — the local, event-bound translation of "±1 scanline" (Manifest §17.8), ratified by Francesco 2026-09-29. Progress: per stage, drift bounded by stage length for frame-locked titles; reachability plus quiescent-frame identity for Workbench. Input: recorded and replayed at scanline grain, at the barrier, in both machines.  **Proved against deliberately broken builds** — a shifted palette, a dropped line, a detuned channel — each of which it must fail; the Reference against itself proves nothing.

Acceptance: the Oracle fails every broken build; its tolerances are documented with their derivation from §17.3's error model; its verdict on the Reference against itself is the trivial pass that proves only that it runs.

### Scanline Skeleton

**The new execution model on one core.** The line clock around the Reference's bus loop: the **bus process** (Manifest §17.3 — the 68000, the Copper, the Blitter, Agnus's slot arbitration, the audio and disk DMA engines, the drive, the serial port and the CIAs, colour clock by colour clock, kept from the Reference's code) runs the line and publishes its fetched words, positioned register writes, raises and line-end state; the **barrier** and its merge; **Denise** detached, composing line N during N+1 from the publications (ADR-0037's per-line publication, which the Reference already has, becomes the process boundary); **Paula's output** detached: the output stage (mix, filter, sink) fed by the channels' output samples and volumes the bus process publishes at every 64th colour clock; the channel state machines stay in the bus process. **Single core, deliberately**: this milestone proves the decomposition and the barrier, not the parallelism. Its Gate 0 (R0516) sized the rewrite under v2.0 and is restated under v2.1: far less of the spine is rewritten, because the bus loop stays.

Acceptance: *Workbench 1.3* boots and passes the Oracle **exactly** (ε = 0); a run repeated is identical at every barrier (§4.4).

### Independent Components

**One release per component, each made independent of the bus process between barriers, on one core.** The Scanline Skeleton detaches Denise and Paula's output (that is what its acceptance proves); this milestone detaches what remains and hardens all four as worker candidates: the **HAL-side models** (the keyboard model, the pointing model, the serial line's far end, disk-image I/O — their host-facing halves detached; their machine-facing steps stay at the barrier, against the bus process's state, exactly where the Reference's exporter executes them); **presentation**; then, for Denise and Paula's output, the audit that each reads nothing but its record (Manifest §17.3 (a)–(d)) and the copy discipline that lets the record cross a core. The 68000, the Copper, the Blitter, the DMA engines, the drive, the serial port and the CIAs are **not** in this list: they are the bus process (Manifest v2.1). The order is by risk to the Oracle, lowest first, decided at the milestone's own Gate 0.

Acceptance, per release: the acceptance set passes the Oracle; the component observes nothing outside Manifest §17.3's rule (a)–(d) — a structural check, not a test.

### SMP Substrate

**Release the cores and measure the one number that decides.** Secondary-core release; per-core stacks and `VBAR_EL1` vector tables with disclosed fault handling; coherency; the interrupt controller; inter-core signalling; **the FPU and SIMD unit enabled on every core** — it is off in today's image (`-mgeneral-regs-only`, no `CPACR_EL1` write anywhere). All of it is the boot path Core 0 runs, so **every step passes the Reference build's host verification and a board benchmark before it ships**. Only the neutral substrate is shared: an **include audit** first, because the current platform layer's `main.c`, `am_fb_rpi4.h`, `am_pmu_rpi4.c` and `link.ld` are bound to the Reference machine's headers and layout.

**It cannot open without a source ruling from Francesco:** the two admitted host sources do not cover the firmware's core parking (which `boot.S` itself calls undocumented), `CPUECTLR_EL1.SMPEN` (the Cortex-A72 TRM) or the GIC (its own Arm manual). On his instruction, the project's earlier multi-core design document is **not** an input.

Acceptance — **the go/no-go**: the **per-line critical path over the line's dependency graph** (Manifest v2.1 §17.3: bus process → Denise pipelined; Paula's output, the HAL-side models' host-facing halves and presentation beside them), measured on this Cortex-A72 against the single-core line time. A barrier alone is expected to cost well under a microsecond on this cluster [I, unmeasured] and would decide nothing by itself; what decides is whether the longest chain — on the Reference's profiles the **bus process** (the 68000, the Copper, the Blitter — 14.3–15.85 % on the demo per R0485 and R0500's `demo_reprofile.md`, 0.55 % on Workbench — the DMA engines and the per-clock dispatch: the larger part of the line) against Denise at 27.3 % — plus synchronisation beats the serial line. **Stated in advance (v2.1), as an estimate and not a measurement:** because the bus process stays serial, the headroom is bounded by Amdahl's law over the share that leaves it — Denise's host share measured at 26.37 % (`releases/R0500_Optimisation_Reprofile/docs/demo_reprofile.md`), 27.3 % (R0485) and 32.50 % (`releases/R0500_Optimisation_Reprofile/docs/workbench_profile.md`) — host figures, not board — audio output and presentation small — giving about 1/(1 − 0.27) ≈ 1.4× to 1/(1 − 0.33) ≈ 1.5× on the profiled titles (Capricorn One and the Workbench boot; State of the Art has no Denise profile yet). The Deterministic Temporal Parallelism research, which first mapped this, recommended against pursuing multicore execution (Gate B); the go/no-go measures whether the cores pay at all. If it does not pay, the track stops here with an honest number.

### Components on Cores

**The independent components placed on cores, the barrier across them.** Allocation is an implementation decision per release (Manifest §13.5), decided from the Reference's profiles and the barrier cost. Acceptance: the Oracle passes on host and board; the speedup is measured **in board units** against the Frozen Reference baseline — never as a host share converted.

### SIMD Paths

**Integer NEON where it pays**: Denise's planar-to-pixel and palette, Paula's four-channel mix and five-pole filter (the Reference's board reading put that path at ≈ 268 ns per invocation, ≈ 400 A72 cycles for ~15 multiply-accumulates — far above the arithmetic). Integer SIMD reproduces the integer result and passes the Oracle by construction; a floating-point path ships only on an exactness argument the Oracle confirms.

### Disk Menu *(v2.2)*

**Choosing the diskette from a menu, not by cycling.** Today the only way to change DF0's diskette on the board is the gesture Ctrl + Left-Amiga + Left-Alt, which moves to the next image in the card's directory order (R0479; the swap in Amiga time, ADR-0071). This milestone puts a menu on the screen instead: **F12** opens it, the arrow keys choose an image from the catalogue, Return inserts it through ADR-0071's own eject, interval, insert, Escape or F12 closes it.

Its decisions, Francesco's (2026-11-16), each a premise of the milestone's Gate 0:
- **DF0 only** (his Q2 a). External drives DF1–DF3 are outside this milestone. On the host model, Kickstart 1.3 mounts a standard external drive and the new machine then fails the Oracle against today's Reference on all three titles (`docs/research/osd_drives/findings.md`); adding drives is an extension, not a correction, and needs its own decision under Manifest §2.3 and §2.3.1.
- **F12 opens the menu, and the guest never sees it** (his Q3 a). The RP2040 drops every key with no Amiga position today (`firmware/rp2040/src/am_hid_report.c:62-64`); it gains one packet type for F12, inside ADR-0034's frame (Amendment A1 is the precedent). The firmware and the Pi image ship together.
- **The machine keeps running while the menu is open** (his Q4 a). The guest receives no keyboard event while the menu holds it; the picture, the audio, the field deadlines and rule L are the machine's own.

What the research established, stated so it binds (`docs/research/osd_hal/findings.md`):
- The menu is drawn on **core 0**, into the picture's own framebuffer, as an **opaque** panel, with Denise's draw skipped under it by one span test per line (ADR-0058 A2 forbids a test per pixel). Core 2 never writes a pixel (ADR-0084 D4.3). A translucent panel does not fit core 0's margin.
- The board Oracle and the board hash are unaffected: the frame hash is taken before the framebuffer (`am_fb_rpi4.c:904-910`). Board-hash images refuse a swap (ADR-0070 D1); whether they carry the menu at all is the milestone's to decide.
- The font is drawn by the project (his Q5 a, "a, disegnato da noi"; `src/hal/rpi4/flip_cal.c:39-50` already holds part of one), with its drawing recorded as provenance. No ROM bytes, no Topaz.
- Keeping the menu's keys from the guest reverses R0479's "the guest gets the event first and always" and ADR-0068 D3 step 2 (annotation 2026-11-16: the approved text said "D2 step 2", a citation error found by R0564's Gate 0; the clause meant is D3 step 2, `docs/adr/0068-hal-models-at-the-barrier.md:205-210`; no decision changes): an ADR amendment, Francesco's under Manifest §6.3, with a stated rule for keys already held when the menu opens.

It touches **no machine code**: the menu, the catalogue and the input filter are HAL-side, and the swap is the machine's existing insert and eject. The Manifest's experience texts bind its design: "Aminds does not attempt to improve the Amiga" and "closer to turning on a computer than launching an emulator application" (Manifest v2.2 §1.8, `:323`; §2.7, `:504`). The menu stands in for the hand that takes a diskette off the shelf; it is hidden unless F12 is pressed and shows nothing of the emulator but the catalogue.

Acceptance: on the board, *Eon (The Black Lotus)* runs from disk A to its title on disk B with the swap made from the menu; with the menu never opened, the shipped image's Oracle verdict and *Spooky Town*'s rule L reading are unchanged; with the menu open, core 0's cost is measured on the board and the guest receives no key it did not see pressed.

### GPU Presentation *(Research, §6)*

**The VideoCore VI for the pixel pipeline.** May fail, may be discarded. **Cannot open without two rulings from Francesco**: the admitted ground truth for the V3D block, which the BCM2711 datasheet does not document; and whether Mesa-derived code may be read or used, since the third-party code policy admits FatFs alone and states it is not a precedent.

### State of the Art

**The acceptance milestone.** *State of the Art* runs on the board **fluidly** — paced, `ratio` never below 100, with a stated bound on fields dropped or late — and **correctly** — the Oracle passes on the board's own hash stream. And the answer to the question v2.0 exists for: **the machine's capacity above real time, unpaced**, for the acceptance set.

---

## 9A. Milestones of the cycle-exact reconstruction (v1.x) — the machine that becomes the Reference

*Retained as history. Machine Foundation through Historical Boot are frozen; Platform Input is open and is closed by the Frozen Reference milestone. Together they are the machine v2.0 measures against.*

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

*(v1.5 text, kept as history: both were frozen on 2026-09-16 and ADR-0059
was ratified; the open-release count is the Frozen Reference milestone's
Gate 0 sweep in §9B.)*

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

This roadmap is intentionally limited to the original Amiga 500 OCS architecture, on the reference platform defined in the Manifest (Raspberry Pi 4). **v2.0 changes the granularity at which that machine is reconstructed — the scanline — and keeps the cycle-exact reconstruction as the Frozen Reference; v2.1 keeps the Reference's bus loop whole inside the scanline machine as its bus process; neither adds a machine family or a platform; v2.2's Disk Menu is a platform-side menu for the one drive the machine already has, and adds no device to it.** The software on which correctness is demonstrated is the acceptance set: *State of the Art*, *Capricorn One*, *Workbench 1.3*.

Future systems — including ECS, AGA, Amiga 1200, Amiga 4000, RTG, PPC or other extensions — are explicitly outside the scope of this roadmap. Those systems will be addressed by future roadmap revisions.

The Manifest (§13.6) establishes ARM64 platform portability beyond Raspberry Pi 4 as an architectural objective, and names Raspberry Pi 5 as the leading candidate for that future demonstration (§13.2, per ADR-0002). This Roadmap deliberately does not include a milestone for demonstrating it: maintaining the HAL boundary with discipline (§14.4) is already required of every Release from R0002 onward, at no extra cost, but actually implementing and validating a second-platform port is a separate engineering effort that this Roadmap's team does not commit to executing. Portability is treated as an opportunity the disciplined architecture leaves open to other developers, to be picked up — by this project or by others — after the v2.0 track completes (Section 14).

---

# 13. Relationship with Individual Releases

This document intentionally avoids describing individual Releases beyond the Milestone they belong to.

There is no separate Release Catalogue document. Detailed engineering planning — objective, scope, rationale, acceptance criteria — lives inside each Release's own Release Document (`RXXXX_ShortName.md`), the entry point of the Release folder structure defined in the Manifest, §30.2. A Release is first planned there, then progressively detailed by its own Technical Specifications, Test Assets and Validation Reports as it moves through the Engineering Gates.

The Roadmap defines the destination and the order of Milestones.

Each Release Document defines its own journey.

---

# 14. Completion Criteria

The Strategic Roadmap is considered complete when:

- the scanline machine passes the Perceptual Oracle against the Frozen Reference for the whole acceptance set;
- *State of the Art* runs fluidly and correctly on the board, and the capacity above real time is measured and recorded;
- the machine is deterministic at the scanline (Manifest §4.4);
- the resulting machine fully complies with the Aminds Development Manifest v2.0.

At that point, a new Strategic Roadmap may be created for future machine families or for ARM64 platform portability, while preserving the same engineering principles. Such a roadmap is not necessarily executed by this project's original team: the disciplined HAL boundary maintained throughout this Roadmap is what makes that future work possible for other developers, whether or not this project's owner carries it out directly.
