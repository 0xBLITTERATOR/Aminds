# Aminds Strategic Roadmap — v2.4
## Companion Document to the Aminds Development Manifest

> **v2.4 — proposed 2026-11-24 on Francesco's request ("nel frattempo pensa pure a creare nel panello F12: 1. la gestione di almento 4 floppy (pensavo ad un sistema tipo tab, selezionalbili con F1, F2, F3, F4). 2. accoanto al titolo del tab un piccolla icona a forma di  floppy che indica in qualche modo (es. lampeggio intemittente?)  se Aminds sta leggendo/scrivendo sul floppy.", as received) and his four answers of the same day ("a: profilo di macchina (Recommended)"; "a: solo DF0, gli altri a scelta (Recommended)"; "a: motore, più segno di scrittura (Recommended)"; "a: solo nel menu, per ora (Recommended)"), and APPROVED by him the same day ("a: approvo (Recommended)", as received); in force. v2.3 is history from 2026-11-24.** It adds one milestone, **External Drives**: the external drives DF1–DF3 as machine profiles of the Amiga 500, DF0 alone by default, connected by a configuration on the card, and the F12 menu with a tab and a drive light for each drive. Nothing else changes. Why, the decisions it carries and the questions still open are in `docs/roadmap_v2_4_covering_note.md`.
>
> **v2.3 — proposed 2026-11-22 on Francesco's decisions ("tutte raccomandate" to the native-USB research's Q1-Q10, 2026-11-21, `docs/research/usb_native/decisione.md`) and his trigger of 2026-11-22 ("appena la soluzione è consolidata avvia in parallelo la release per portare tutto sull'USB dell'RPi4"; "a: a fine Gate 3 (Recommended)"), and APPROVED by him the same day ("a: approvo (Recommended)"; to the points N1-N7, "a: tutte raccomandate (Recommended)", as received); in force. v2.2 is history from 2026-11-22.** It adds one milestone, **Native USB Input**: the keyboard, the mouse and the joystick read by the Pi 4's own USB controller instead of the RP2040. Nothing else changes. Why, the decisions it carries and the questions still open are in `docs/roadmap_v2_3_covering_note.md`.
>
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

**Document Version:** 2.4 (approved by Francesco 2026-11-24; v2.3 approved 2026-11-22; v2.2 approved 2026-11-16; v2.1 approved 2026-10-02; v2.0 approved 2026-09-29)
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
- **v2.3** — Proposed and approved 2026-11-22 on Francesco's decisions (his "tutte raccomandate" to the native-USB research's Q1-Q10, 2026-11-21) and his trigger of 2026-11-22, met when R0565's Gate 3 was done (`releases/R0565_Games_Corrections/docs/gate3_record.md`, branch `r0565-gate3`); his approval, as received: "a: approvo (Recommended)", and to the points N1-N7 the draft left open, "a: tutte raccomandate (Recommended)" (`docs/roadmap_v2_3_covering_note.md`). Adds the **Native USB Input** milestone, a branch beside SIMD Paths: the keyboard, the mouse and the joystick read by the Pi 4's own USB controller (the VIA VL805 behind the BCM2711's PCIe), with the HID decode on core 3, feeding the same event stream the RP2040 sends today. The RP2040 stays the build-time default until the milestone's acceptance and then the rollback for one milestone. No device is added to the machine and the guest sees nothing new. Changed: the banner and version lines, this entry, §7's diagram (one branch), §8's table (one row), §9B (one milestone description) and §12 (one clause). **One correction, declared here** (his N7 b): §9B's opening line said "Manifest v2.1 governs", false since Manifest v2.2 was ratified on 2026-11-09; it now says "Manifest v2.2 governs". It changes no milestone. The research it rests on: `docs/research/usb_native/` (branch `research-usb-native`, merged to `main`).
- **v2.4** — Proposed 2026-11-24 on Francesco's request for at least four floppy drives in the F12 menu, chosen by tabs on F1–F4, each with a small floppy icon showing the drive's activity, his four answers of the same day and his answers to the draft's questions R1–R6 (`docs/roadmap_v2_4_covering_note.md`); his approval, as received: "a: approvo (Recommended)"; to R0570's question G1 (the Manifest), "a: nessuna modifica (Recommended)". Adds the **External Drives** milestone, a branch beside SIMD Paths and Native USB Input: the external drives DF1–DF3 of the Amiga 500 (AHRM node0003, node00FB, node0112) as **machine profiles** (Manifest §2.4, §15.2), the default profile DF0 alone and unchanged, a profile with external drives chosen by a configuration on the SD card; the Oracle stays on the DF0 profile and the Frozen Reference is not touched (Manifest §2.3.1); for DF1–DF3 the board is checked against the host, not against the Reference (his "a: profilo di macchina"). The F12 menu gains four tabs on F1–F4 and, beside each tab's name, a drive light: lit while that drive's motor runs, as the A500's activity light (AHRM node018F), blinking while the Amiga writes to it, the blink an Aminds addition declared as such; shown only with the menu open. It **adds devices to the machine** — the first v2.x milestone that does — so §12 gains one clause. It reverses, for this milestone only, v2.2's "DF0 only" (§9B *Disk Menu*, whose text is kept as written) and the v1.5 Platform Input exclusion of external drives (§9A, kept as written). Changed: the banner and version lines, this entry, §7's diagram (one branch), §8's table (one row), §9B (one milestone description, placed after *Native USB Input*) and §12 (one clause).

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
        ├────────────── Native USB Input (v2.3: keyboard, mouse, joystick on the Pi 4's own USB, decoded on core 3; the RP2040 the rollback)
        │
        ├────────────── External Drives (v2.4: DF1–DF3 as machine profiles, DF0 alone by default; the F12 menu's four tabs and drive lights)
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
| **Native USB Input** *(v2.3)* | The keyboard, the mouse and the joystick read by the Pi 4's own USB controller (VL805 over PCIe), the HID decode on core 3, the same event stream as the RP2040's; the RP2040 the rollback; the guest sees nothing new |
| **External Drives** *(v2.4)* | The Amiga 500's external drives DF1–DF3 as machine profiles, DF0 alone by default and unchanged, connected by a configuration on the card; the F12 menu with a tab per drive (F1–F4) and a drive light per tab; the Oracle on the DF0 profile, DF1–DF3 checked board against host |
| **GPU Presentation** *(Research)* | The VideoCore for the pixel pipeline — may fail; cannot open without two source rulings |
| **State of the Art** | Spaceballs' demo fluid and correct on the board; the capacity above real time measured |

---

# 9. Milestone Descriptions

## 9B. The v2.0 Milestones

*Manifest v2.2 governs. (v2.3 correction, his N7 b: this said "Manifest v2.1 governs", true only until Manifest v2.2's ratification on 2026-11-09.) Every milestone is a release sequence under the ordinary Gates. Facts established by the withdrawn v1.6 draft's blind reviews are cited where they bind; they were verified in the code and remain true.*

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

### Native USB Input *(v2.3)*

**The keyboard, the mouse and the joystick read by the Pi 4's own USB controller, not by the RP2040.** Today a Raspberry Pi Pico (RP2040) decodes every USB HID device and sends the Pi a fixed-format event stream over UART0's receive line, 5 bytes a packet at 115,200 baud (ADR-0034 D1, variant B; the packet contract). This milestone moves that decode onto the Pi: **core 3**, idle today, runs a polled USB host stack for the **VIA VL805** xHCI controller behind the BCM2711's **PCIe** root complex; the RP2040's portable units, moved to a common HAL folder, turn each HID report into the **same frames**, written into an in-memory ring that core 0 drains where it drains the UART today. Everything from the bridge onwards is unchanged.

*Citations in this section: F, A and U are items of `docs/research/usb_native/findings.md`; Q1-Q10 are the questions of `docs/research/usb_native/domande.md`, as decided in `docs/research/usb_native/decisione.md`; S-names are entries of `docs/research/usb_native/sources.md`; E-numbers are extracts in `docs/research/usb_native/ev_spec_extracts.md`; X-numbers are sweeps in `docs/research/usb_native/ev_repo_sweep.md`. Facts marked [INF] are the research's inferences, not sourced facts; facts marked [HYP] rest on hypothesis-grade sources and are confirmed on the board before anything is built on them.*

Its decisions, Francesco's, each a premise of the milestone's Gate 0:
- **Circle is consult-only** (his "decisione b", 2026-11-21, F0): Aminds writes its own stack; no line of Circle, Linux or U-Boot is copied, translated or paraphrased line by line.
- **"tutte raccomandate"** to Q1-Q10 (2026-11-21, `decisione.md`): a milestone of its own beside SIMD Paths with its own state file (Q1 a); ADR-0034 Amendment A2, variant D (Q2 a); the source grades below (Q3); no Manifest amendment (Q4 a); the RP2040 chosen at build time (Q5 a); the same devices as today (Q6 a); core 3 to the USB stack (Q7 a); the Caps Lock LED lit by SET_REPORT (Q8 a); the shared modules in a common HAL folder, the move a small release of its own (Q9 a); six releases, Opus at Gates 2-3 of P1-P3 (Q10 a).
- **When** (2026-11-22, as received): "appena la soluzione è consolidata avvia in parallelo la release per portare tutto sull'USB dell'RPi4", and, asked what "consolidata" meant, "a: a fine Gate 3 (Recommended)". The condition is met: R0565's Gate 3 is done (`releases/R0565_Games_Corrections/docs/gate3_record.md`, branch `r0565-gate3`, 2026-11-22). The milestone runs **beside SIMD Paths and R0565**, this Roadmap revision approved first (`SIMD_PATHS_MILESTONE_STATE.md`, row R-USB-NATIVE).
- **Board runs** (his standing rule, as received): "dobbiamo ridurre al minimo e all'essenziale i run sulla board". The sitting plan below is built on it.
- **This revision approved** (2026-11-22, as received): "a: approvo (Recommended)"; and to the seven points the draft left open, "a: tutte raccomandate (Recommended)": **N1 a** (the name *Native USB Input*, the state file `NATIVE_USB_INPUT_MILESTONE_STATE.md`); **N2 a** (P1's only code is the move; the virtual wire is born in P4 with the keyboard); **N3 a** (the RP2040 rollback lasts until the closure of the first milestone opened after P6's freeze); **N4 a** (the acceptance requires the joystick too; a corrective release before the switch if it fails); **N5 a** (the board Oracle on *Workbench 1.3* alone); **N6 a** (Intel's xHCI adopter terms read at P1's Gate 0, back to him only if they bind); **N7 b** (§9B's opening line corrected). The record: `docs/roadmap_v2_3_covering_note.md`.

**Objective.** The board reads the keyboard, the mouse and the joystick through its own USB-A sockets, with no RP2040, and the guest receives the same events, in the same order and through the same boundary, as it does from the RP2040 today (A2, A6).

**Scope.**
- The PCIe root complex brought up from core 0 at initialisation: reset, link-up, the outbound and inbound windows, the VL805 at bus 1 device 0 (F1.2, F1.3); the VL805's firmware loaded by the mailbox tag `0x00030058` before the mailbox closes (F1.4, F3.7).
- The memory map: the PCIe register block mapped Device (it is Normal cacheable today), the outbound window at `0x6_0000_0000` mapped Device (unmapped today), and the xHCI's rings and contexts in memory that is non-cacheable or explicitly maintained (F3.6; U8).
- An xHCI host stack for HID only, run by polling with interrupts disabled (E1: "Interrupts are optional. The xHC may be managed by polling Event Rings."; F1.6), on core 3 (A1).
- The **hub driver and split transactions**: every low- and full-speed device reaches the controller through a USB 2.0 hub inside the VL805, so the hub's enumeration and its transaction translator are mandatory, not an extension (F1.5; E2, E7).
- The HID devices of today (Q6 a): boot keyboards and mice (SET_PROTOCOL(boot), SET_IDLE, interrupt IN), joysticks and pads read through their report descriptor, and the Speedlink Competition Pro with its stored descriptor (F1.7; F3.3); hot-plug (STATUS detached, release-all; P4).
- The Caps Lock LED, lit by SET_REPORT(Output) when the lock changes (Q8 a; E5, E6; A4). New, host-facing only; the guest sees nothing new.
- The portable units moved, unchanged in behaviour, from `firmware/rp2040/src/` to a common HAL folder (for example `src/hal/usbhid/`), built into both the Pi kernel and, while it exists, the RP2040 firmware (Q9 a; F3.3, A3; X3).
- The in-memory link (the "virtual wire"): a single-producer, single-consumer byte ring, core 3 writing, core 0 draining it into `am_input_bridge_byte` exactly as it drains UART0 (A2).
- The build option selecting the input source, one source per image (A5), and the default switch at acceptance (Q5 a).

**Out of scope.**
- Any change to the machine, the Frozen Reference or the Oracle; any added device (§12). The guest sees the same CIA-A events (A6).
- Pads that are not HID class devices (Xbox 360/One) and model-specific rules for PlayStation, Switch Pro or 8BitDo pads (Q6 b and c, not chosen; F1.7).
- Any other USB class (storage, audio, network); USB 3 SuperSpeed; isochronous transfers, bulk streams, link power management, MSI/MSI-X, more than one interrupter (F1.6, "Not needed").
- Interrupts and the GIC: the controller is polled, the PCIe INTx line stays unrouted, G-GIC stays trigger-only (A1).
- Re-initialising the VL805 at runtime after a controller error: it would need the mailbox after core 2 owns it (U3, F3.7); recorded, not scheduled.
- The BCM2711's own xHCI on the USB-C socket: no better documented and the socket is the board's power input; recorded as the fallback if the PCIe path fails (A9, U4).
- Linking Circle (decision b), keeping the RP2040 on SPI (A9), a new event format or core 3 calling the input port's pushes (A2, rejected).
- Removing the RP2040 path: a release after the rollback period, outside this milestone (Q5 a).

What the research established, stated so it binds:
- **No primary source describes the PCIe root complex.** The BCM2711 datasheet has the address map and the interrupt rows only (F1.1, E4); the VL805 has no public datasheet (S-VL805); the PCI-SIG documents were not obtained (F2.1). The three implementation sources agree on one bring-up sequence and are **one lineage, one witness** (Circle's bridge is ported from Linux; F1.2, F2.4). Every register fact is therefore confirmed by a reading on the board before it is built on (U4).
- **The VL805 on his board needs its firmware loaded at every PCIe reset.** A Pi 4B of revision 1.3 or earlier has a dedicated VL805 EEPROM; a revision 1.5 does not, so the VideoCore loads the firmware on the `0x00030058` notify, which the official mailbox wiki does not list and whose request length the sources disagree on (F1.4, F2.4; E7) [INF from two vendor statements; confirmed only by the probe].
- **PCIe DMA is treated as not coherent** with the A72's caches: no primary source says either way, three implementations maintain or bypass the caches, and U-Boot's 2020 first-command hang on this board was a missing cache flush (F1.3, U1) [HYP]. The board's 1 GB lies inside both inbound mappings the sources give, so no bounce buffer is needed (F1.3) [INF].
- **The mailbox belongs to core 2 at runtime**: the notify is sent by core 0 during initialisation, before core 0 closes its mailbox (F3.7, U3).
- **Core 0 has no margin to spare** (up to 103.8 % of a line on *Spooky Town* before R0559), core 1 is Denise's, core 2 the flip's and the mailbox's, **core 3 is idle** (F3.5). Core 0's added cost is the drain reading a ring index instead of the PL011 flag register, at the same call sites; it is measured, not assumed (A1, U9).
- **Scanline determinism is untouched**: the input sequence is recorded at the port's boundary (`[BI]`, ADR-0070), which does not see the transport; the USB worker publishes nothing at the barrier and reads no machine state (A7). What changes is when a host event arrives (sooner: no 434 us per packet), so a moving mouse's counts may group differently per field; that is not a fidelity defect (A6) [INF].
- **No Manifest change** (Q4 a): §13.5 already lists physical input acquisition among the possible pipelines, §17.3's host-facing halves cover the worker, and the Manifest never names the RP2040 (A8; X2). One fact is recorded, not changed: §13.2 chose the Pi 4 partly for peripherals "documented in an official, freely available datasheet", and the VL805 behind PCIe is the first peripheral that premise does not cover (A8). ADR-0002's argument against the Pi 5 (PCIe before anything works) does not apply as stated: here PCIe gates input only, never the boot or the UART (F3.1) [INF].
- **ADR-0008 needs no amendment**: the PCIe, xHCI and hub drivers live under `src/hal/rpi4/`, the portable units in `src/hal/`; nothing enters `src/machine/` (A8).

**The releases (Q10 a).** Six, numbered in the one release sequence the project keeps across its milestones; P1 takes the next free number when it opens. Each builds on the previous one frozen (§10, *Freeze Before Progress*). Estimate 6 releases, honest range 5-8: P5 may merge into P4, and a bad probe adds one or two corrective releases (findings section 5, COUNT).

| | release | what it does | where it is proved | risk |
|---|---|---|---|---|
| **P1** | Sources, design and the move | The source ruling, an ADR in ADR-0073's shape (Q3, Q4 a); ADR-0034 Amendment A2 drafted at Gate 1 and ratified at Gate 2 (Q2 a); the move of the portable units to the common HAL folder, the RP2040 build pointed at them (Q9 a) | host only: the units' host tests and the compiled objects (A3); 0 sittings | low |
| **P2** | The board probe | Under a research option, off by default: the MMU additions; on core 0 at initialisation, the root complex's status read before it is touched (U10), PERST# and link-up, the VL805's IDs (1106:3483) and its firmware version (config word `0x50`), the notify (both request lengths, F2.4) and its delay, the xHCI's capability registers and Supported Protocol capabilities, then one command round trip (No-Op, then Enable Slot) through rings in the new memory, its event read by polling; every result printed to the UART | the board; retires U1-U4, U8, U10 | high: where U-Boot's bring-up stalled |
| **P3** | Enumeration on core 3 | The worker on core 3; port power, reset and status change; Address Device; descriptors; the internal hub enumerated first, alone, then the devices behind it through the TT; configuration; plug and unplug; the device tree printed | host: the enumeration state machine against a scripted controller model; the board: U5, U6, U7 | high: hub and TT, VL805 quirks |
| **P4** | The keyboard, end to end | SET_PROTOCOL(boot), SET_IDLE, interrupt IN, the portable units on core 3, the virtual wire, F12 to the menu, the Caps Lock LED, hot-plug | host: the wire's output against the UART path's on recorded frame streams (A2; findings section 5); the board | medium |
| **P5** | Mouse and joystick | The boot mouse, the joystick by report descriptor, the Competition Pro on the VL805 (U7), DEV_STATUS; **may merge into P4** if P3 went cleanly (Q10 a; findings section 5) | host and board | medium: U7 |
| **P6** | The switch and the acceptance | USB becomes the default input; the RP2040 path stays buildable (Q5 a, A5); the acceptance below | the board | medium: core 0's margin |

**The RP2040 (Q5 a).** Exactly one input source per image, chosen at build time: UART0 (the RP2040) or the virtual wire (USB). Two sources into one bridge would interleave two SEQ streams and two keyboard presences (A5) [INF from the packet contract]. Until P6 the RP2040 is the default and **the default images stay byte-identical** to the images before the milestone: every USB addition, the MMU changes included, sits behind the option (U8, F3.6 (4); the precedent is ADR-0086 D8). At P6's freeze USB becomes the default and the RP2040 path stays buildable as the **rollback for one milestone**, that is until the closure of the first milestone opened after P6's freeze (N3 a); then a release that removes it is proposed to him. With it, a USB fault on the board never leaves him without a keyboard (Q5). The UART's transmit line, the console and the capture, is unaffected; its receive line becomes unused in a USB image (A5). Because the firmware build is not reproducible against its last recorded hash (R-DM-FWHASH), P1 shows the RP2040 firmware unchanged by the move through the host tests and the compiled objects, not by hash (A3); no release of this milestone needs the RP2040 reflashed [INF: the move changes no behaviour].

**Core 3 (Q7 a).** Core 3 leaves the idle loop for the USB worker, one branch in the secondary entry under its own build option, as core 2's flip worker did (A1; ADR-0084 D1.1 the precedent). It polls the event ring with the controller's interrupts off, **paced** at one poll per line period (64 us) or slower, by the system counter or by WFE with the generic timer's event stream (the choice is P3's Gate 0; A1): a tight poll would be about ten million DRAM reads a second against core 0's traffic [INF], and the added latency is at most one poll period against 434 us per packet on the UART [INF, arithmetic]. A fault on core 3 halts core 3 only: the machine keeps running and only input is lost (A1). The worker needs a third worker rule set: PCIe and xHCI MMIO yes, the mailbox no (A8). **R-PRES-CORE3**, the presentation worker on core 3, stays held and, if its trigger ever fires, looks for another place (Q7 a; `SIMD_PATHS_MILESTONE_STATE.md`, row R-PRES-CORE3).

**The sources and their grades (Q3, Q4 a).** They enter by ADR-0073 S0's route, Manifest §4.3.1's "additional information sources ... when their reliability is evaluated", with no Manifest text change (F2.3). Pins, licences and local copies are in `sources.md`.
- **Primary** for the host-platform USB questions (Q3 3a): xHCI 1.2c (Intel 868295, October 2025; S-XHCI), read with the VL805 a 1.0 controller, so any 1.1/1.2 feature only behind its capability bit (F1.6); USB 2.0 (usb.org package of 2025-06-03; S-USB2), chapters 9 and 11; HID 1.11 (S-HID); HID Usage Tables 1.7 (S-HUT). The BCM2711 ARM Peripherals, release 4, is primary already (S-BCM).
- **Hypothesis-grade** (Q3 3b): Linux v6.12 (`adc21867`), raspberrypi/linux rpi-6.12.y (`dcc3a57b`), U-Boot v2026.10 (`55084065`), Circle Step51.1.1 (`7a81e1b4`); **only** for the BCM2711 PCIe registers and bring-up order, the tag `0x00030058` and its payload, and the VL805 quirks; read and cited at the pin, never copied, every fact confirmed on the board; on PCIe the four count as **one witness** (F2.4). The implementation is written from the primary specifications; the hypothesis-grade sources are cited for facts, never for a code shape (F2.2).
- **Vendor secondary** (Q3 3c): the Raspberry Pi documentation (`97485d97`, S-RPDOC), rpi-eeprom (`439fc2e9`, S-RPEEP) and the mailbox property wiki (S-MBOX), for board facts only: ADR-0060 S4 extended beyond EMMC2 (F2.3).
- **A hypothesis confirmed on the board** (Q3 3d): the PCI configuration-header layout, known only through the implementations while no public PCI-SIG text is found (F2.1).
- **Not admitted**: TinyUSB as a source for the Pi stack, forums and mailing lists beyond a pointer to a commit, the unofficial VL805 datasheet copy (F2.3; S-TUSB, S-VL805).
- **Owed before P1's Gate 2** (F7 A-ii; F1.7): USB 2.0 chapters 9 and 11 read; the HID Usage Tables' keyboard page re-checked; a public source for the PCI configuration header sought; the scope of Intel's xHCI adopter terms read (F2.2, [UNKNOWN]; by N6 a read by the session at P1's Gate 0, and returned to him only if they bind).

**ADR-0034 Amendment A2 (Q2 a).** Drafted at P1's Gate 1, put to a blind Gate 2 and ratified by him before any code. Its content, from the research's sweep (A8; X2): D1 gains a fourth variant, **D: the Pi decodes HID on core 3 and emits the same event stream over an in-memory link**, with the alternatives re-weighed (D1's rationale, "B is the only candidate that natively solves USB", was true of the three it weighed; F3.1); D2's path text; D3's placement rule becomes "in the virtual keyboard MCU" (everything an A500 keyboard MCU owns: the keymap, Caps Lock, the reset combo, F12's host map, the mouse's CPI conversion; A3); D4's two codebases become two HAL units on two cores, **the frozen packet contract still binding them**; D5 and A1 (the keymap's and the CPI conversion's side). D2-D4's invariants stay true: events, not wires; the packet after the keymap; the CIA model the one point of entry (Q2). The companion texts (A8), each drafted at the release that first needs it, each with a blind Gate 2 and his ratification before code (§6.3): the packet contract's sections 1 and 3 and ADR-0068 D4 and A1.D3, with the virtual wire; ADR-0079 D1.3 and ADR-0084's row 1 ("core 3 stays idle") and the third worker rule set, with the worker (P3); ADR-0084 D3.5 (the notify, an initialisation-time mailbox caller on core 0) and the memory-map change (R0374's `mmu.c` has no ADR: a new ADR or an amendment of the first USB ADR), with the probe (P2); ADR-0086 D1.1 and D2.5's wording, with the move or the wire; ADR-0060 S4 and ADR-0073 S5, extended by P1's source ruling; an annotation of Annex A.4 ("moves entirely off the Pi"), not a rewrite. The checks that pin the drain's shape (`tests/check_component_observation.sh`, `check_input_integration.sh`, `check_uart_overrun.sh`; X4) change with the wire.

**The model policy (Q10 a).** New architecture (PCIe, a new memory attribute, a core-3 worker, a new HAL driver class) runs **Opus at Gates 2 and 3 of P1, P2 and P3**; P4, P5 and P6 run Sonnet, with Opus only if their own Gate 0 finds new architecture or state (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 10-14; findings section 5). The decision is recorded once, at each release's Gate 0; a model that cannot be arranged is a recorded deviation, never a stop (CLAUDE.md, "Model changes are never a reason to stop"). *(Q10 a puts P1's Gate 3, the move, on Opus, where the research's P1 text had proposed Sonnet; the decision wins.)*

**The board plan: as few sittings as the PC cannot avoid.** Every board step is Francesco's alone. A row goes to the board only if the host cannot decide it (findings section 5, "What only the board can prove": PCIe link-up, the notify, the DMA mapping and cache maintenance, the VL805's quirks, the hub, every device's enumeration, the LED, core 0's margin with USB on); everything else is proved on the host (the units, the wire's equivalence to the UART path, the enumeration and HID state machines against scripted descriptors and a controller model, the structural checks). Each release reads its board rows in **one** sitting, its boots prepared and its log names and expected outcomes tabled beforehand, as R0565's run sheet does (`releases/R0565_Games_Corrections/docs/gate3/run_sheet.md`, branch `r0565-gate3`); a repeat happens only when a row fails, and is counted as contingency, not planned. The research's range was 7-14 sittings (findings section 5: P2 1-3, P3 2-4, P4 2-3, P5 1-2, P6 1-2); this plan revises it to **three planned sittings, four to six with contingency**:

| sitting | release | image(s) | what only the board can read | devices |
|---|---|---|---|---|
| **S1** | P2 | the probe image, one boot (the guest's input still the RP2040) | the root complex before and after reset, link-up, the VL805's IDs and firmware version, the notify (the second request length tried in the same boot if the first leaves the controller silent, U2), the capability registers, IHI and the port count, the No-Op and Enable Slot round trip (U1) | none on the Pi's sockets: the devices behind the internal hub are invisible before the hub is enumerated (F1.5) [INF] |
| **S2** | P3 | the enumeration image, one boot | the hub, the TT, every device's descriptors and address, plug and unplug, the Competition Pro's behaviour on the VL805 (U5-U7) | keyboard, mouse and joystick on the Pi's sockets |
| **S3** | P4 with P5 merged, and P6's acceptance rows | the candidate image (USB on), the board-hash image, the core-0 probe image: three boots, as R0565's run sheet separates rule L from the board Oracle | the acceptance below | the same |

- **Two levers make three possible.** (1) P5 merged into P4, which Q10 a allows when P3 went cleanly; if it does not merge, P5 needs a sitting of its own (four). (2) P6 changes only the default; if its shipped image is byte-identical to the candidate image read at S3, P6 can be frozen without a new boot on S3's reading, as R0559 was (his "a: congela senza avvio (Recommended)", CLAUDE.md item 1) and R0563 was (its freeze commit rebuilt the sat image byte for byte; `releases/R0563_Eon_Interrupt_Sampling/docs/gate5_freeze.md`); if it is not, P6 needs a sitting (one more). That choice stays his at P6's freeze.
- **Contingency.** A probe or an enumeration that fails adds a corrective release and its sitting (one or two, findings section 5): six at most on the research's own range.
- **Not taken to the board.** The board Oracle on *State of the Art* and *Capricorn One*: no machine code changes and the guest receives the same events (A6), so the host decides them; the board Oracle is read once, on *Workbench 1.3*'s board-hash form with typed input, where the transport actually matters, as R0564 read it on that one title for the Disk Menu's acceptance (`DISK_MENU_MILESTONE_STATE.md`, "the board Oracle on the shipped image's *Workbench 1.3* hash form (boot 3)"). A sitting for the move (P1): none. A reflash of the RP2040: none.
- **Batched with other work.** When a USB image is ready while another release's sitting is scheduled, its boot joins that sitting instead of making one of its own, as R0562's probe image joined R0559's stacked visit (`SIMD_PATHS_MILESTONE_STATE.md`, row R0562).

**Acceptance.** Read at S3 on the image P6 ships, with USB the input and the RP2040 not used:
- in *Workbench 1.3*, the keyboard types, Caps Lock locks and its LED follows, the reset combo resets, F12 opens the disk menu and a swap is made from it; the mouse moves the pointer and clicks; a joystick moves and fires in a title that reads it (R-DM-JOY's trigger, *Pang* among R0565's games); unplugging a device releases its keys;
- the **board Oracle PASSES** on *Workbench 1.3*'s board-hash form with typed input, the `[BI]` record replayed on the host (A7; ADR-0070);
- **rule L holds** on *Spooky Town* with USB on and a keyboard and a mouse attached (A1, U9);
- **core 0's drain cost** is measured by the core-0 probe (ADR-0085 A4; A1);
- the RP2040 image still builds from the moved units, the rollback (Q5 a);
- until P6, the default images are byte-identical to the images before the milestone (U8).

### External Drives *(v2.4)*

**Up to three external drives beside DF0, as the Amiga 500 had them, and a menu that shows all four.** The A500 has an external disk port; the interface takes "A maximum of 3 external devices" (AHRM node0112), selected by CIA-B PB4–PB6, SEL1*–SEL3* (node0117, node018F). Today the machine has DF0 alone, by ADR-0055 D1's ratified configuration ("DF0 present and empty, no external drives"), and the F12 menu (§9B *Disk Menu*) chooses DF0's diskette only. This milestone adds DF1–DF3 to the machine as machine profiles and gives the menu a tab for each drive.

*Citations in this section: section numbers and G-, M-, T-items are of `releases/R0570_External_Drives_Profile/docs/gate0_research.md` (R0570's Gate 0, 2026-11-24); the 2026-11-16 research is `docs/research/osd_drives/findings.md`, its evidence `experiment_results.txt` and `sources_ground_truth.txt` beside it. Facts marked [INF] are inferences, not sourced facts.*

Its decisions, Francesco's (2026-11-24, as received), each a premise of the milestone's Gate 0:
- **"a: profilo di macchina (Recommended)"**: DF1–DF3 enter as machine profiles (Manifest §2.4, §15.2); the Oracle stays on the DF0-only profile; the drive code is the same for all four drives; for DF1–DF3 only the board's equality with the host run is checked, not correctness against the Reference.
- **"a: solo DF0, gli altri a scelta (Recommended)"**: the shipped image composes DF0 alone, as today (the same free memory, the same Oracle verdict); DF1–DF3 are connected by a configuration on the SD card; in the menu, tabs F2–F4 read "not connected" until then.
- **"a: motore, più segno di scrittura (Recommended)"**: the drive light is lit while that drive's motor runs, as the A500's ("DSKMOTOR* also controls the activity light on the front of the disk drive", node018F); it blinks while the Amiga writes to that drive; the motor part is faithful to the hardware, the blink is an Aminds addition, declared as such.
- **"a: solo nel menu, per ora (Recommended)"**: the light is drawn only while the menu is open; with the menu closed the picture and the board checks stay as they are. An always-visible indicator is a later, separate step.
- **Board runs** (his standing rule, as received): "dobbiamo ridurre al minimo e all'essenziale i run sulla board".
- **The milestone's shape** (2026-11-24, his answers to the draft's questions, as received; `docs/roadmap_v2_4_covering_note.md`): to R1, R2 and R5 together, **"a: sì, come proposto (Recommended)"** (a milestone of its own with its own state file; the name *External Drives*; the four-boot acceptance in one sitting); to R3, **"a: in parallelo ora (Recommended)"** (beside Native USB Input's P3–P6, P1 at once); to R4, **"b: tre (Recommended)"** (three releases, one sitting); to R6, **"a: fino a tre, DF1-DF3 (Recommended)"**.
- **This revision approved** (2026-11-24, as received): "a: approvo (Recommended)"; and to R0570's questions the same day: G1 "a: nessuna modifica (Recommended)" (no Manifest change), M1 "b: dietro un'opzione spenta (Recommended)", M3 "a: solo PAL, quattro (Recommended)", M4 "a: una convenzione dichiarata (Recommended)". The record: `docs/roadmap_v2_4_covering_note.md` and `releases/R0570_External_Drives_Profile/docs/roadmap/risposte_roadmap.md`.

**Objective.** On the board, with a configuration on the card connecting DF1 (and up to DF3), Kickstart 1.3 and Workbench 1.3 see each connected drive as the A500 does and use its diskette; the F12 menu chooses the diskette of any connected drive from its tab, and each tab's light shows that drive's motor and its writes; with no configuration, the machine, its output and its checks are those of today.

**Scope.**
- **The machine** (`src/machine/`): three more drives of the same code as DF0, each latching the motor on its own select (node018F, node01AA); the selects PB4–PB6 read; the shared sense lines driven by the selected drives only (node01AA, node01A9) [the value with two selected at once: INF]; the Amiga-standard drive's identification answer, RDY* low with the motor off (node0111; no shift register needed for $FFFF FFFF); PBON's path to SEL3* (node0135; ADR-0061 A1's row P7); the per-colour-clock schedule kept at one load and one compare (one merged earliest-boundary word); the machine's diskette entries, taps and hashes taking a drive number, DF0's unchanged.
- **The profile** (ADR-0020): it gains one controlled element, the number of external drives (0–3); a fixed set of const profile objects, each a real configuration ("an Amiga 500 with n external Amiga-standard 3.5-inch drives"), the DF0-only object today's `am_machine_profile_a500_pal` with the new element 0.
- **The board**: the configuration file on the card, read once at boot before the machine is composed (today the card is first read after the composition, R0570 Gate 0 section 6.2); a diskette mirror and its write-back per connected drive; the swap in Amiga time per drive (ADR-0071), with a new rule: an image is never in two drives at once; the board-hash record naming the profile (ADR-0070).
- **The F12 menu** (ADR-0086): four tabs on F1–F4, which today reach the menu and never the guest while it is open (ADR-0086 D2.5, D3.2; raw codes 0x50–0x53, `src/hal/usbhid/am_keymap.c:50-51`); per tab the drive row, the catalogue, the status; "not connected" for a drive outside the profile; the drive light beside each tab's name, one cell drawn by the project under ADR-0086 D5.3's provenance procedure, read once a field from the drive's own motor latch and its last written word, only while the menu is open.
- **The host tools**: the exporter's profile argument for the new machine's build, the script's `disk insert` with a drive number (DF0 when absent, so every existing script and golden reads as today).

**Out of scope.**
- An **always-visible drive light** with the menu closed (his "solo nel menu, per ora"): a later, separate step; it would put pixels outside the panel into the picture and needs its own decision about the board checks.
- **The Frozen Reference** and the **Oracle's acceptance set**: untouched; the Reference gains no drive (Manifest §2.3.1: a correction only, "never to follow the new machine").
- **Non-standard external drives**: 5.25-inch ($5555 5555) and others needing the identification shift register (node0111); drives that are not Amiga-standard.
- **Connecting or disconnecting a drive while the machine runs**: the configuration takes a reboot.
- **Write protection per diskette** (R-DM-WPROT, SIMD Paths' register): unchanged, a separate row.
- **The gesture** Ctrl + Left-Amiga + Left-Alt: stays DF0's.
- **Any input change**: no new packet type, no firmware change, no change to the input filter; F1–F4 are the menu's only while it is open.

What the research established, stated so it binds:
- **With a standard external drive attached, the new machine fails the Oracle against today's Reference** on all three titles (2026-11-16, host, main 47e73207: *Workbench 1.3* 3,056 frame fields differ, the free-memory digits; the demos one row of field 105), and with none attached it is byte-inert on the three goldens. Adding drives is an extension, not a correction (`findings.md`). Those figures predate R0563 and R0565 and are re-measured at P1's Gate 3.
- **Kickstart 1.3 identifies each external line once at boot** and mounts a drive that answers the standard identification; each mounted drive costs about 19.1 KB of chip RAM and 4 KB of other RAM (2026-11-16, host; Workbench's free memory 887,200 → 864,056 bytes with DF1). A drive that does not answer is never selected again.
- **The per-colour-clock cost** must stay one load and one compare: a per-drive compare loop cost +2.8 % host time with nothing attached; one merged earliest-boundary word cost +0.3 %, and −0.1 % with DF1–DF3 attached and idle. Host figures; **the board was not measured**.
- **The drive light follows the motor** (node018F; node0114's J10 pin 4, "MTR0D*(led)"); that each drive's light follows its own latched motor is a reading [INF]; the A500 case's LED wiring and the light's colour are unsourced. **The write blink has no hardware basis** and is declared an addition. A write is observed per drive from the drive's own stored words (the controller's DSKLEN WRITE bit is set while idle, node0192; DSKBYTR's DMAON and DISKWRITE name no drive, node0193; "Data is written only to selected drives", node01AA).
- **No Manifest change is needed to build and ship the profiles** if DF1–DF3 are checked by host tests against the AHRM, Kickstart on the model, determinism (§4.4) and the board against the host, and that weaker claim is written where it binds; Manifest §4.3 defines correctness only through the Oracle on the acceptance set, so for DF1–DF3 it gives no criterion of its own (R0570's question G1, his answer "a: nessuna modifica (Recommended)", 2026-11-24: no Manifest change).

**The releases.** Three (his R4 b, "tre"), numbered in the one release sequence the project keeps across its milestones; P1 is **R0570**. Each builds on the previous one frozen (§10, *Freeze Before Progress*). One sitting in all, at P3.

| | release | what it does | where it is proved | risk |
|---|---|---|---|---|
| **P1** (R0570) | The drives in the machine, behind the profile and behind a build option off by default (his M1 b, "b: dietro un'opzione spenta (Recommended)") | ADR-0091 (external drives as machine profiles) and the amendments of ADR-0020, ADR-0055, ADR-0061, ADR-0069, ADR-0063 D2(e); DF1–DF3 in `src/machine/`, the four PAL profile objects (DF0 alone, +DF1, +DF1–DF2, +DF1–DF3; his M3 a, "a: solo PAL, quattro (Recommended)"), two drives selected at once by a declared convention (his M4 a, "a: una convenzione dichiarata (Recommended)"), the API with a drive number, the hashes, the exporter's profile argument | host only: the host Oracle at ε = 0 on the three titles with the DF0 profile, the per-cycle bus trace equal, the board-hash host runs unchanged, each AHRM fact a test, Kickstart on the model with each profile, determinism; 0 sittings | medium: the bus process's hot loop (rule L, read at P3) |
| **P2** | The drives on the board and the configuration | the configuration file read before the machine is composed, the boot-order change reviewed alone (ADR-0059 amended); the diskette mirror and its write-back per connected drive; the swap in Amiga time per drive (ADR-0071 amended; one image never in two drives); the board-hash record naming the profile (ADR-0070 amended) | on the PC: the configuration parser, the per-drive I/O and swap units, the boot order's structure checks, the board-hash record replayed on the host; 0 sittings | medium: the boot order |
| **P3** | The F1–F4 tabs, the drive lights and the sitting | the menu's four tabs and the light per tab (ADR-0086 Amendment A3), the light's glyph drawn by the project and approved by him; the shipped image switched; the milestone's one sitting and its acceptance | host: the menu's composer and its rules; the board: the sitting below | medium: core 0's margin, the second of ADR-0086's amendments to land (see below) |

**The board plan.** One sitting, at P3, its boots and log names tabled beforehand: (1) the candidate shipped image with no configuration, *Spooky Town*: rule L in every window, the menu closed and opened once; (2) the board-hash image, DF0 profile, *Workbench 1.3*: the board Oracle PASS; (3) the image of boot 1 with the configuration connecting DF1, *Workbench 1.3*: his eyes on the tabs, a diskette inserted in DF1 from tab F2, its volume on the Workbench, the light lit while DF1 spins, blinking while it is written, F3–F4 "not connected"; (4) a board-hash image with the DF1 profile: equal to its host run. A repeat only if a row fails. When this milestone's sitting and another milestone's fall together, the boots join one visit, as R0562's probe joined R0559's (`SIMD_PATHS_MILESTONE_STATE.md`).

**Acceptance** (his R5 a). Read at P3's sitting on the image P3 ships:
- with no configuration on the card: **rule L holds** on *Spooky Town* in every window, the menu closed and opened; the **board Oracle PASSES** on *Workbench 1.3*'s board-hash form; and on the host, the Oracle passes at ε = 0 on the three titles with the DF0 profile;
- with DF1 connected: on *Workbench 1.3*, a diskette chosen from tab F2 appears as a volume; tab F2's light is lit while DF1's motor runs and blinks while DF1 is written; tabs F3 and F4 read "not connected"; the written diskette is on the card after the write-back;
- the board-hash image with the DF1 profile **equals its host run**;
- on the host: every AHRM fact the drives rest on is a test; two runs of a DF1–DF3 profile are identical at every barrier;
- until P3 switches it on, the default images are byte-identical to the images before the milestone (M1 b).

**The model policy.** P1 adds machine state and changes the bus process's schedule: Opus at Gates 2 and 3 (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 13), decided at its Gate 0 by the coordinating session under rule 13 (not put to him). P2 and P3 run Sonnet unless their own Gate 0 finds new architecture (P2's boot order is the candidate).

**Beside Native USB Input and SIMD Paths** (his R1 a and R3 a, "in parallelo ora"). The milestone has its own state file, `EXTERNAL_DRIVES_MILESTONE_STATE.md`, and runs beside the two open ones **now, in parallel with Native USB Input's P3–P6**; release numbers continue in one sequence; integration into `main` is serialized (`CONCURRENT_RELEASE_PROTOCOL.md`, rule 4). P1 starts at once: it touches only `src/machine/`, the machine's headers and the host exporter, which Native USB Input never touches (its §12 clause: no machine code). P2 and P3 touch `src/hal/rpi4/main.c`, and P3 amends ADR-0086, which Native USB's P4 also amends (D1.1, D2.5 wording, the F12 path): they are merged in order, and **the second to land re-reads rule L on an image carrying both**. Core 0's two new costs (the merged compare, the USB drain) are then read together; telling them apart would need a probe image.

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

This roadmap is intentionally limited to the original Amiga 500 OCS architecture, on the reference platform defined in the Manifest (Raspberry Pi 4). **v2.0 changes the granularity at which that machine is reconstructed — the scanline — and keeps the cycle-exact reconstruction as the Frozen Reference; v2.1 keeps the Reference's bus loop whole inside the scanline machine as its bus process; neither adds a machine family or a platform; v2.2's Disk Menu is a platform-side menu for the one drive the machine already has, and adds no device to it; v2.3's Native USB Input changes how the board reads the keyboard, the mouse and the joystick, and adds no device to the machine either; v2.4's External Drives adds to the Amiga 500 the external drives DF1–DF3 it had (AHRM node0003, node0112), as machine profiles, with DF0 alone the default profile and the Reference unchanged.** The software on which correctness is demonstrated is the acceptance set: *State of the Art*, *Capricorn One*, *Workbench 1.3*.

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
