# Aminds Development Manifest
## Guiding Principles for Human Developers and AI Coding Agents

Version: 2.2
Status: Living Document (**v2.2 RATIFIED by Francesco 2026-11-09 — in force**: *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*; v2.1, RATIFIED 2026-10-02, is history. The shipped machine keeps v2.1's two waits until R0555's implementation of ADR-0085 ships, as the cycle-exact machine shipped under v2.0 until the scanline machine replaced it)

### Revision History

- **v1.0** — Initial Manifest.
- **v1.1** — Closed the chapter-numbering gap in the original draft; consolidated the release-engineering content previously duplicated between Part III and Part V into a single authoritative treatment; generalized the target platform from an exclusive Raspberry Pi 5 focus to the ARM64 bare-metal platform family, with Raspberry Pi 5 as the reference implementation, ported through a Hardware Abstraction Layer; added a Glossary; clarified Manifest revision governance and the status of project licensing.
- **v1.2** — Changed the reference ARM64 bare-metal platform from Raspberry Pi 5 to Raspberry Pi 4 Model B (Cortex-A72), per ADR-0002: Raspberry Pi 5's I/O sits behind a PCIe-attached southbridge (RP1) rather than being directly memory-mapped, making a first bare-metal bring-up disproportionately difficult for this project's team, and no Raspberry Pi 5 hardware was yet owned. Raspberry Pi 4 has a complete official peripherals datasheet and a mature bare-metal tutorial ecosystem. Raspberry Pi 5 remains in scope as the leading future candidate for the ARM64 platform portability objective (Sec. 13.6), once the HAL boundary has been proven on the new reference platform.
- **v1.3** — Renamed the project from "AMinds" to "Aminds" throughout the document. Editorial change only; no principle, architecture, or process defined by the Manifest is affected.
- **v2.0** — **Proposed 2026-09-29 on Francesco's instruction and RATIFIED by him the same day — a change to fundamental principles, on his deliberate ratification of the eight explicit items in `docs/manifest_v2_0_covering_note.md`.** The machine's execution model changes from **cycle-exact** to **scanline-exact**: every component becomes an independent process, resynchronised at a barrier once per scanline (§17.2–17.3); the interleaving of CPU and DMA within a line is no longer modelled (§18.3, §20.3–20.4); determinism is kept at the granularity of the scanline and dropped at the colour clock (§4.4). The cycle-exact machine as it stands at ratification is **frozen as the Reference** (§2.3.1): a measurement instrument that no longer evolves, whose output is the measure of the new machine's correctness through a **Perceptual Oracle** (§17.8) — the same frame at VBLANK within one scanline, the same audio within a stated spectral tolerance. Correctness is demonstrated on an **acceptance set** — *State of the Art* (Spaceballs, 1992), *Capricorn One*, *Workbench 1.3*. Performance rises in the priority orders (§4.5, §7.3), which Francesco ratified explicitly, as he did the choice to keep scanline-level determinism (§4.4) — a step this text takes beyond his words *"trascurando il determinismo a ciclo di cck"*, because it costs nothing and keeps the machine testable. Motivation: the Deterministic Temporal Parallelism research (R0485–R0499) established that cycle-exact interleaving is serial by nature and admits **no economically justified** multicore form — two candidates were proved exact and refused on cost never measured; Francesco's response is to change the granularity at which the machine is exact, not to build a second machine beside it. **Revision 2 (same day)** applied a blind Gate 2's four blocking findings: the barrier contract now lets a component observe, within the line, any deterministic function of published state, its own writes and closed-form durations — without which the CPU could not see its own `BLTSIZE` or its own interrupt acknowledge and all three acceptance titles would break; the Frozen Reference is named by commit after every open release is dispositioned, since Platform Input is open today and "all frozen" was false; scanline determinism is costed honestly (per-line chip-RAM write buffering and merge), not called free; the 64 µs line slack is cited to its source, ADR-0037 C3, an Aminds publication boundary and not a hardware property. **Revision 3 (same day)** applied a second blind Gate 2's four blocking findings, all in the barrier contract and the Oracle: interrupt raises are positioned events merged with acknowledges, so a cleared interrupt is never re-raised at the barrier; a blit written by the CPU starts at the next barrier from published state — a choice Francesco ratified as *provisional* (revision 4), to be decided on the acceptance set's measured blit-start rate, against a mid-line start with a per-blit in-line wait; the Copper's writes are honoured at their exact position by display fetch and Denise, whatever register they touch; and the Oracle's frame rule becomes local and event-bound rather than a whole-frame offset, which is the translation of his "±1 scanline" he ratified. Revision 2 had also overstated the open releases of Platform Input as five; a sweep of each release's own document finds one plainly open (R0472) and stale ledger cells, and the text now says so. Sections revised: Preface (Commitment), §2.3, §2.8, §4.3, §4.4, §4.5, §7.3, §12.3, §13.5, §16.4, §17.2, §17.3, §17.5, §17.6, new §17.8, §18.3, §19.2, §19.5, §19.6, §20.3, §20.4, §23.2, §24.2, §25.3, §27.3, §28.5, §31.4, §34.2, §34.4, §34.6; Appendix A gains four terms. **Revision 4 (same day)** applied a third blind Gate 2's conditions (PASS WITH CONDITIONS, nothing blocking). **Ratified by Francesco 2026-09-29**, all eight items; in the same answer he ruled that the Reference's ADR record (0001–0061, with ADR-0052 A2 refused and ADR-0059 A3 ratified) stands as it is. Everything else stands as written. **Erratum E1 (2026-10-02, ratified by Francesco — "(i)")**: §17.3's two sentences on Denise's lagged publications and `CLXDAT`'s read-to-clear were self-inconsistent, found by the blind Gate 2 of ADR-0063 (B7); amended in place so that barrier N+1 takes Denise(N)'s publications first and a state-changing read clears only the bits it returned.
- **v2.1** — **Proposed 2026-10-02 on Francesco's choice A2 and his confirmation of a ten-line restatement; RATIFIED by him the same evening ("ok ratifico pacchetto v2.1"), after ten blind Gate 2 reviews of the package — the tenth PASS WITH CONDITIONS, applied.** The scanline machine's decomposition changes, its contract does not. Six blind Gate 2 reviews of the Scanline Skeleton's first three ADRs (R0516, `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_{1..6}.md`) failed; from the second review on, every blocking finding about the machine's mechanism (as against the completeness of an erratum or the Copper's view of a blit) was on one point: no rule computed from line-start state gives the 68000–Blitter nasty-off share a sound error bound, and once the 68000 observes anything one line late its program-time displacement accumulates without a resynchronisation anyone can state exactly — the Oracle's tolerance was either not an upper bound or empty on *Capricorn One*, whose CPU polls the beam 664 times a field. The measured facts are in `releases/R0516_Skeleton_Gate0/docs/register_access_counts/`. Francesco first chose to run the 68000 and the Blitter as one process (choice A, 2026-10-02; the sixth review found that pair sound), then, the remaining blind spots being the Copper's, the audio DMA's and the disk's, chose **A2**: **one bus process** — the 68000, the Copper, the Blitter, Agnus's slot arbitration, the audio and disk DMA engines, the drive, the serial port and the CIAs — executing the line colour clock by colour clock exactly as the Frozen Reference's bus loop does, with **Denise** (one line behind), **Paula's sample output**, the **HAL-side models** (keyboard, pointing device, the serial line's far end, disk-image I/O) and **presentation** as the line-granular independent processes. *(The restatement he confirmed listed "the drive mechanics" among the independent processes; the seventh blind review showed the drive is a per-colour-clock participant of the Reference's bus loop — its word boundaries, pin events and sense bits — so it stays in the bus process; the HAL-side models are what is outside. The eighth review then showed that those models' machine-facing steps — the keyboard model's tick, the pointing model's field hook, the script's events — read and write live CIA and register state at the boundary where the Reference's exporter runs them, so they execute at the barrier against the bus process's state and only their host-facing halves are line-granular processes.)* Consequences: no estimated position, no per-line budget, no debt, no cross-core wait inside a line; the Oracle's stated error bound is **zero** on the acceptance set, whose only remaining blind spot — `CLXDAT` late by up to one line and a step through Denise's lag (§17.6) — no title of the set reads; the multicore headroom is bounded by the slack the Deterministic Temporal Parallelism research mapped (Denise a line, audio 64 colour clocks, presentation; the Blitter's, also mapped, stays in the bus process) and is stated as such. Two readings Francesco confirmed: the bus process's cycle-identity with the Reference is a **measured property** (§17.8), not a constitutional constraint, so its internal work may be reordered by a release the Oracle passes; Denise **stays independent** one line behind, the `CLXDAT` latency disclosed. The provisional blit-start choice of 2026-09-29 is settled (the measurement, peak two starts per scanline, stays on record). Sections revised: §1.7 (the Timing Fidelity Doctrine), §4.4, §4.5.1, §13.5, §15.6, §16.4, §17.2, §17.3, §17.5, §17.6, §17.7, §17.8, §18.3, §19.1, §19.2, §19.5, §19.6, §20.3, §20.4, §34.6, Appendix A; Erratum E1 stands; the proposed Erratum E2 of 2026-10-02 was superseded by this revision, never ratified. Decision record: `docs/manifest_v2_1_covering_note.md`.
- **v2.2** — **RATIFIED by Francesco 2026-11-09 (*"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*). PROPOSED 2026-11-08 by R0555 (*Spooky Town in real time, always*) on Francesco's decisions "R0555: a" (path (a)) and "R0555, B1: (b)" (the collision read's bound); revision 5, after blind Gate 2 reviews that failed revisions 1-4 (the last three on citations and on the presentation log's capacity, the design holding) (`releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt1.md` to `…attempt4.md`). Not yet ratified.** Under v2.1 Denise ran one line behind, and the cores schedule (ADR-0080) held her there by two waits that are implementation, not contract: the collision merge's wait at every step boundary and the field end's wait. On *Spooky Town* those waits, not Denise's own work, kept the machine below real time (R0555 F7, F11). v2.2 lets **Denise run behind the bus process by at least one line and by at most the record queue's depth** — the queue of closed line records that await her, whose depth the implementing ADR fixes — with three consequences, each stated where it binds:
  1. **Collision bits enter `CLXDAT` at a read** (§17.3): a `CLXDAT` read first takes, from Denise, the collision bits of every line at least two lines before the line it is made in, waiting for her to have finished those lines. That is **the one cross-core wait inside a line** v2.2 has, together with the short collision lock it takes (§17.3). §17.6's disclosure changes by one clause: a collision produced in line N is readable by every read made at or after line N+1's last colour clock, where v2.1 made it readable from the first step boundary at or after that clock; a read inside a step that has crossed that clock therefore returns the bits one step earlier than under v2.1. The value is deterministic and equal on every schedule (§4.4). No title of the acceptance set, nor *Spooky Town*, reads `CLXDAT` (R0516's counts; R0555 F1), so the Oracle (§17.8) cannot see the change, and the acceptance set's frames and audio stay exact. A title that reads `CLXDAT` pays, at each read, a wait for Denise to reach line L−2 — up to her lag behind the bus process — and its cost on the board is unmeasured.
  2. **The machine's output reaches its sinks later, in the same order** (§17.3): the display and audio sinks receive exactly the sequence of rows, field ends and samples a machine with Denise one line behind delivers, later by at most the record queue's depth plus the reads of the field ends held ahead of it, as the implementing ADR derives.
  3. **The barrier publishes the merge where it happens**, so a v2.2 machine's per-line hash differs from a v2.1 machine's while being equal across schedules and runs; and because no title of the acceptance set reads `CLXDAT`, the barrier stream no longer compares Denise's collision computation between schedules on that set (the implementing ADR declares the loss and the test that replaces it).
  Measured on the host (R0555 F8): frames and audio exact against the Frozen Reference on the three titles and *Spooky Town*. On the board (F11): the bus process never waits for Denise; Denise is the bottleneck at 95.3 % of the bound; *Spooky Town* at 100 % throughout. Sections revised: §13.5 (the processes paragraph), §15.6 (the ownership paragraph: the merge and the wait), §17.3 (the opening sentence, at line start, within the line with the record queue defined, what a component may observe with (e), positions, at the barrier, no cross-core wait inside a line, and a new bullet on the sinks), §17.5 (ordering), §17.6 (the `CLXDAT` disclosure and E1's justification), Appendix A (*Scanline Barrier*). Revisions 3 to 5 after the second to fourth blind Gate 2 (`gate2_review_attempt2.md` to `gate2_review_attempt4.md`: the design held; their citations, bounds and conditions applied). Decision record: `docs/manifest_v2_2_covering_note.md`.

---

# Preface

## Purpose of This Manifest

The Aminds Development Manifest defines the principles, rules and engineering philosophy that guide the development of the Aminds project. This document represents the foundation for all technical and organizational decisions.

Its purpose is to ensure that every future evolution of Aminds remains consistent with the original project vision.

The Manifest applies to:

- human developers;
- AI coding agents;
- external contributors;
- future maintainers.

Every implementation decision must be evaluated against the principles defined in this document.

---

## The Spirit of Aminds

Aminds exists with a simple but ambitious objective:

To make the Amiga computer live again.

The goal is not only to execute historical software. The goal is to recreate the complete experience of using an authentic Amiga system.

The Amiga was a combination of:

- hardware architecture;
- custom chips;
- operating system;
- storage devices;
- peripherals;
- software ecosystem;
- user interaction.

Aminds considers the computer as a complete system. The machine is the experience.

---

## The Aminds Commitment

Aminds commits to preserving the original character of the Amiga through modern engineering practices.

The project prioritizes:

- historical accuracy — at the granularity the architecture defines, which from v2.0 is the scanline (§17.6);
- architectural quality;
- reproducibility — at that same granularity (§4.4);
- maintainability;
- documented decisions.

The project does not aim to create a modern replacement for the Amiga. The project aims to preserve the original computer experience through a carefully engineered virtual platform.

---

## Human and AI Collaboration

Aminds is designed to be developed through collaboration between human engineers and AI coding agents.

AI agents are considered engineering collaborators, not automatic code generators. Any AI-generated contribution must respect the same principles required from human developers:

- understand before implementing;
- follow architectural rules;
- avoid unnecessary complexity;
- document decisions;
- validate changes.

The quality of the architecture has priority over the speed of code production.

Final authority over architectural decisions, over the content of this Manifest, and over release approval rests with the project's human maintainer(s). AI coding agents may propose, analyze, implement and validate, but never hold final approval authority — this is elaborated in Part III, *Source of Truth and Authority Model*, and in Part V, *AI Engineering Workflow*.

---

## Living Document Philosophy

The Aminds Development Manifest is a living document. The document may evolve as the project grows and as new technical knowledge becomes available.

However, changes to fundamental principles must be deliberate and documented.

Every revision of the Manifest must be recorded in the Revision History at the top of this document, including the version number, a summary of the change and its motivation. Changes to fundamental principles require deliberate human review, as stated above; editorial and structural corrections — clarity, consistency, de-duplication — may be applied more freely, but must still be recorded.

The Manifest represents the long-term identity of the project.

---

# Part I — Vision

# 1. Project Vision

## 1.1 Why Aminds Exists

Aminds exists to recreate the experience of using a real Commodore Amiga computer through a modern dedicated platform.

The project is based on the belief that computer preservation requires more than making historical software executable.

A computer system is defined by the relationship between:

- processor;
- memory;
- custom hardware;
- operating system;
- storage;
- peripherals;
- user interaction.

Preserving software without preserving the machine environment provides only partial preservation.

Aminds therefore focuses on recreating the machine itself.

---

## 1.2 The Preservation Challenge

Original Amiga hardware represents an important milestone in computer history.

However, maintaining original machines becomes increasingly difficult due to:

- aging electronic components;
- unavailable replacement parts;
- deteriorating magnetic media;
- disappearing technical knowledge;
- difficulty maintaining original environments.

Aminds addresses this challenge by creating a sustainable digital representation of the original machine.

The objective is not to replace original hardware. The objective is to ensure that the original experience remains accessible.

---

## 1.3 The Machine First Vision

The fundamental Aminds principle is:

"The machine exists before the software."

Software compatibility must emerge from an accurate representation of the computer environment.

Aminds does not start from applications. Aminds starts from the machine.

The development priority is therefore:

1. reproduce the hardware model;
2. reproduce the execution environment;
3. validate machine behavior;
4. execute historical software.

Applications are the consequence of the recreated machine.

---

## 1.4 The Aminds Experience

The ultimate user experience goal is:

Power On
↓
Hardware Initialization
↓
CPU Reset
↓
Kickstart Execution
↓
Operating System Boot
↓
Application Execution
↓
Authentic Amiga Experience

When a user starts Aminds, the objective is that the experience feels like powering on an original Amiga.

The user should not perceive an emulator. The user should perceive an Amiga computer.

---

## 1.5 ARM64 Bare-Metal Target Platform

Aminds targets the ARM64 bare-metal platform family, rather than a single board.

The project is designed with the objective of creating a dedicated Amiga experience on ARM64 hardware capable of bare-metal execution. **Raspberry Pi 4 is the primary reference platform** for initial development, validation and release, because it provides:

- compact dimensions;
- low power consumption;
- availability;
- reliability;
- ability to interface with external hardware;
- a complete, official, freely available low-level peripherals datasheet, and a mature open-source bare-metal development ecosystem — decisive given this project's team composition (Roadmap Sec. 3).

Raspberry Pi 4 is not considered only as a development board, nor as the sole possible destination for Aminds. It is the physical platform where Aminds first becomes a dedicated Amiga computer, and the platform against which the initial machine profiles and Engineering Gates are validated.

Portability to other ARM64 bare-metal platforms is an explicit architectural objective, achieved through the Hardware Abstraction Layer described in Part IV, Sec. 14.4 (*Bare-Metal HAL Boundaries*) and Sec. 13.6 (*ARM64 Platform Portability*). The objective is to create a system where the underlying ARM64 hardware becomes transparent to the user and the perceived experience is that of using an authentic Amiga computer, regardless of which ARM64 board is running it.

### Low-Latency and Display Fidelity

The platform integration layer must prioritize:

- low-latency input handling;
- accurate display timing;
- native refresh synchronization where required;
- preservation of original visual smoothness and responsiveness.

These requirements apply to every supported ARM64 platform, not only to the reference implementation. The target is not only functional compatibility. The target is preservation of the original interaction experience.

---

## 1.6 Separation Between Machine, Platform and Host Environment

Aminds must maintain a clear separation between:

- the Amiga machine being recreated;
- the Aminds emulation core;
- the ARM64 platform integration layer, of which Raspberry Pi 4 is the reference implementation.

The architecture must avoid mixing historical machine behavior with platform-specific implementation details. This separation is what makes portability across ARM64 boards possible: platform-specific code is confined to the integration layer and its Hardware Abstraction Layer, never to the emulation core or the machine model.

The purpose of this separation is not to create a generic emulator. The purpose is to preserve architectural clarity while allowing the same virtual Amiga machine to run, unmodified, on any supported ARM64 bare-metal platform.

Aminds is:

A virtual Amiga platform designed for ARM64 bare-metal hardware, with Raspberry Pi 4 as its reference implementation.

---

## 1.6.1 Bare-Metal Target Architecture

Aminds is designed with a bare-metal target architecture for ARM64 platforms, with Raspberry Pi 4 as the reference implementation.

The final platform objective is to run directly on the target ARM64 hardware without requiring an intervening general-purpose host operating system.

The platform integration layer is responsible for direct interaction with physical hardware, including:

- CPU execution environment;
- memory management;
- display output;
- input devices;
- storage interfaces;
- timing-sensitive peripherals.

This architecture minimizes dependency on external operating system services and avoids assumptions about:

- POSIX APIs;
- Linux kernel facilities;
- host scheduler behavior;
- desktop operating system services.

The objectives are:

- eliminate unnecessary scheduler jitter;
- minimize input latency;
- maintain precise display timing;
- preserve deterministic machine behavior.

During development, host-based environments may be used as engineering tools where appropriate. However, the final Aminds platform architecture must not depend on the presence of a Linux kernel or POSIX runtime environment, on any specific ARM64 board, or on Raspberry Pi 4 in particular.

Host operating systems are development tools, not architectural dependencies. Raspberry Pi 4 is the reference deployment target, not an architectural dependency.

---

## 1.7 Historical Hardware Philosophy

Aminds follows an original hardware preservation philosophy.

The initial objective is to reproduce historically accurate Amiga systems using the hardware and software environment of the original era.

The project prioritizes:

- original CPU behavior;
- original chipset behavior;
- original memory configurations;
- original operating environments;
- original software compatibility.

Modern enhancements are not part of the initial preservation objective. The reference point is the original Amiga experience.

### Timing Fidelity Doctrine

Hardware timing behavior must be progressively refined according to system requirements.

Critical timing relationships must be modeled with high accuracy where they affect software compatibility, including:

- custom chip DMA interaction;
- Copper execution;
- CPU and chipset synchronization;
- audio and video timing.

Timing accuracy is a progressive architectural objective. The project must prioritize correct machine behavior over execution speed shortcuts.

The architecture must allow increasing timing precision as the implementation evolves through successive releases.

*From v2.1 this doctrine is read at the scanline across processes and at the colour clock inside the bus process: "CPU and chipset synchronization" and "custom chip DMA interaction" are the Frozen Reference's own per-slot arbitration, kept whole inside the bus process (§17.3, §18.3); Copper execution and audio/video timing keep their exactness; what the scanline barrier changes is who consumes the bus process's results — Denise, Paula's output, the HAL-side models' host-facing halves — and when: at the line (§17.3).*

---

## 1.8 Project Vision Statement

The vision of Aminds is:

"To recreate the Amiga computer as a living virtual machine running on ARM64 bare-metal platforms, with Raspberry Pi 4 as the reference implementation, preserving its architecture, behavior and experience through disciplined modern engineering."

Aminds does not attempt to improve the Amiga. Aminds exists to preserve it.

---

## 1.9 System Software and Legal Boundary

Aminds is designed to execute authentic Amiga system software provided by the user.

The architecture remains independent from proprietary system components.

The project clearly separates:

- hardware emulation;
- system software execution;
- user-provided software assets.

Aminds does not distribute copyrighted system software. The preservation objective is achieved through accurate hardware modeling and a clean separation between the platform and the software assets provided by the user.

### 1.9.1 Project Licensing

The license under which Aminds' own source code and documentation are distributed is a governance decision reserved for the project maintainer(s), and will be recorded here once defined. This is independent from the legal boundary described above: regardless of the license eventually chosen for Aminds, the project will not distribute copyrighted Amiga system software. **Defined 2026-12-15:** Aminds' own source code and documentation are distributed under the **GNU General Public License, version 3 only** (SPDX `GPL-3.0-only`), Copyright (C) 2026 0xBLITTERATOR. The text is in `LICENSE`, the notice in `NOTICE`. Third-party code inside the repository keeps its own licence (FatFs, `third_party/fatfs/`; the MCL68 suite, `tests/mcl68/`). The legal boundary above is unchanged: a built image containing a Kickstart ROM is never handed out. *(Recorded in place in v2.2, as this paragraph foresaw, by the maintainer's decision: "Aminds è rilasciato in GPL ultima versione disponibile", "virsion 3 only", and to the questions put, "a: nella v2.2 (Recommended)", "a: no, solo LICENSE (Recommended)", "c: 0xBLITTERATOR"; `docs/decisions/2026-12-15_licenza/`, ADR-0096. No rule of this Manifest changes.)*

---

## 1.10 Aminds Success Criteria

The success of Aminds is not measured only by technical completion.

A successful Aminds implementation must satisfy three fundamental criteria:

### Technical Fidelity

The virtual machine must reproduce the relevant behavior of the original Amiga hardware with increasing accuracy.

### Historical Authenticity

The system must allow users to experience original Amiga software within a historically coherent environment.

### User Experience Fidelity

The final system must provide the feeling of powering on and using a real Amiga computer.

The ultimate measure of success is:

A user should be able to forget that Aminds is an emulator and experience it as an Amiga computer.

---

## 1.11 What Aminds Is Not

Aminds is not intended to become:

- a general-purpose computer emulator;
- a modern Amiga-compatible operating system;
- a hardware enhancement platform;
- a collection of compatibility hacks;
- a replacement for original Amiga hardware.

Aminds does not attempt to redesign the Amiga. Aminds preserves and reproduces the Amiga experience.

---

# 2. Aminds Identity

## 2.1 Definition

Aminds is a Virtual Amiga Platform.

It consists of:

- a modular emulation core;
- a virtual Amiga machine model;
- machine configurations;
- software environments;
- ARM64 platform integration, with Raspberry Pi 4 as the reference implementation.

The objective is to create a complete computer experience, not simply an application execution environment.

---

## 2.2 Emulator Core and Virtual Machine

Aminds separates the concept of emulator core from virtual machine.

The emulator core provides the mechanisms required to reproduce hardware behavior.

The virtual machine defines the specific Amiga computer being recreated.

The relationship is:

Emulation Core
↓
Virtual Amiga Machine
↓
Software Environment
↓
User Experience

---

## 2.3 Reference Machine

The first reference machine for Aminds is the Commodore Amiga 500 with OCS chipset architecture.

The Amiga 500 represents the foundation of the initial implementation strategy because:

- it represents the most iconic Amiga experience;
- it provides a well-defined hardware target;
- it establishes the architectural foundation for future Amiga models.

Future machines must be introduced as explicit machine profiles and not as modifications of the original reference implementation.

### 2.3.1 The Frozen Reference

From v2.0 the project holds **two builds of one machine**. **The Frozen Reference** is the cycle-exact Amiga 500 as this project reconstructed and board-validated it — **named by commit** at the moment the Roadmap's first v2.0 milestone closes, and not before: today the Platform Input milestone is open, at least one release is plainly open (R0472), the ledger's own status cells are stale in places — so the count is established by a sweep of each release's own document, not read from the ledger — and one refusal's scope awaits Francesco's word; "the last frozen release" is therefore not yet a thing that exists. Naming it requires that every open release be dispositioned (frozen, abandoned or carried), and that **the acceptance set run correctly on it** — corrected through ordinary releases where it does not — because a Reference that cannot run *State of the Art* cannot measure it. Once named it is tagged and kept **buildable but no longer evolving**, preserved as its own tree beside the machine that supersedes it (§2.3.2). It is a **measurement instrument**: for a given ROM, disk image and input sequence it produces the frames and the audio against which the new machine is judged (§17.8). It is touched only through an ordinary release, and only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1) — never to follow the new machine. **Aminds**, unqualified, is from v2.0 the scanline-exact machine that Parts I–V now describe.

### 2.3.2 Where the Two Live

The scanline machine is developed in the machine tree as Aminds — it *is* Aminds. The Frozen Reference is preserved as a **separate, complete copy of the machine tree and its headers at the named commit**, built by its own target, never edited except through a Reference-correcting release under v1.3's own cycle-level rules (§28.5, §31.4). The two trees share the platform substrate only where an include audit finds it neutral of either machine's headers — today it is not, and the audit is the first act of the Roadmap's SMP Substrate milestone. This placement is a structural decision under §6.3, ratified by Francesco 2026-09-29.

---

## 2.4 Machine Profiles

Every supported Amiga configuration must be represented through explicit machine profiles.

A machine profile defines a coherent historical system.

Examples:

- Amiga 500 OCS configuration;
- memory configuration;
- ROM version;
- connected devices.

Machine profiles must represent real historical configurations. They must not become arbitrary collections of features.

---

## 2.5 Software Environment Profiles

Software execution depends on the environment expected by the original software.

Aminds therefore supports software environment profiles.

A software profile may define:

- required machine configuration;
- expected ROM;
- operating system environment;
- compatibility requirements.

The objective is not to introduce application-specific hacks. The objective is to recreate the environment where the software originally existed.

---

## 2.6 Hidden Compatibility Logic Principle

Aminds must not solve compatibility problems through undocumented application-specific exceptions.

Every compatibility behavior must originate from:

- accurate hardware modeling;
- machine configuration;
- documented software environment requirements.

Hidden fixes are considered architectural defects.

---

## 2.7 Dedicated Amiga Platform Identity

Aminds is designed to become a dedicated Amiga platform.

The final experience should include:

- dedicated hardware;
- authentic boot process;
- real interaction devices;
- historical software environment.

The user experience should be closer to turning on a computer than launching an emulator application.

---

## 2.8 Identity Statement

The identity of Aminds is:

"Aminds is a virtual Amiga platform designed for the ARM64 bare-metal platform family, with Raspberry Pi 4 as the reference target platform, created to preserve the original computer experience through accurate hardware modeling, disciplined engineering and historical software compatibility."

From v2.0, *accurate* means deterministic at the scanline; exact in the beam, the fixed display and audio DMA and the Copper; and within §17.6's disclosed approximations elsewhere (§17.8 measures it); the cycle-exact reconstruction is kept as the Frozen Reference (§2.3.1) and remains the measure.

---

# 3. Long Term Vision

## 3.1 Digital Preservation Platform

The long-term objective of Aminds is to become a digital preservation platform for the Amiga computer family.

The project aims to preserve:

- hardware behavior;
- software compatibility;
- historical configurations;
- technical knowledge.

---

## 3.2 Evolution Through Releases

Aminds evolves through controlled incremental releases.

Each release represents a complete engineering iteration with a clearly defined objective and implementation boundary.

A release includes:

- release definition document;
- technical specifications;
- acceptance tests;
- implementation;
- validation;
- final release freeze.

No implementation work starts before:

- release objectives are defined;
- technical specifications are approved;
- acceptance criteria are established.

The project grows through verified and measurable steps. Code is the result of a release process, never the starting point.

---

## 3.3 Incremental Achievement Philosophy

Aminds will not attempt to recreate the complete Amiga system in a single development effort.

The project will evolve through progressively more capable releases.

Each release must provide:

- measurable progress;
- demonstrable functionality;
- architectural consistency.

Small validated steps are preferred over large uncertain implementations.

---

## 3.4 Dedicated Hardware Experience

The long-term vision is to create a system where the user can:

- power on the device;
- see the Amiga initialization process;
- interact with authentic peripherals;
- use original software.

An ARM64 board — Raspberry Pi 4 as the reference platform, with other ARM64 boards supported through the HAL over time — becomes the foundation of a modern Amiga preservation platform.

---

## 3.5 Physical Peripheral Integration

Aminds aims to support real physical interaction devices.

Potential integrations include:

- keyboard;
- mouse;
- joystick;
- storage devices;
- floppy interfaces.

Physical devices must be integrated through proper architectural boundaries. The objective is authenticity.

---

## 3.6 Knowledge Preservation

Aminds preserves not only the machine.

It preserves the knowledge required to understand the machine.

Documentation, specifications and architectural decisions are considered part of the project itself.

---

## 3.7 Final Vision Statement

The final vision of Aminds is:

"To create a living Amiga computer experience where modern hardware allows the original machine, software and spirit to continue existing for future generations."

---

# Part II — Values

# 4. Engineering Values

## 4.1 Architecture Before Implementation

The fundamental engineering principle of Aminds is:

"Architecture must exist before implementation."

Aminds does not evolve by writing code first and discovering the architecture later.

Every implementation decision must originate from:

- understanding the historical machine;
- defining the expected behavior;
- designing the appropriate architecture;
- validating the proposed approach.

The preferred development sequence is:

Understanding
↓
Specification
↓
Architecture
↓
Implementation
↓
Validation
↓
Release

Code is the result of engineering decisions. Code is not the starting point of engineering decisions.

---

## 4.2 Historical Accuracy Over Convenience

Aminds prioritizes historical accuracy over development convenience.

When a conflict exists between:

- a simpler implementation;
- a more historically accurate implementation;

the historically accurate solution must be preferred.

The objective is not to make software run through shortcuts. The objective is to recreate the machine environment that allowed the software to run originally.

Compatibility problems must be investigated as machine behavior problems before being treated as software problems.

---

## 4.3 The Machine Is the Specification

For Aminds, the original hardware behavior represents the primary reference model.

The project does not begin from applications. The project begins from the machine.

Software compatibility must emerge from:

- accurate hardware modeling;
- correct timing behavior;
- coherent machine configuration;
- historically valid software environments.

The correct question is not:

"How do we make this application work?"

The correct question is:

"What behavior of the original machine allowed this application to work?"

From v2.0 the original hardware remains the specification of **behaviour**, and the Frozen Reference (§2.3.1) is the specification of **output**: an implementation is correct when the Perceptual Oracle (§17.8) finds its frames and audio equivalent to the Reference's for the acceptance set. Where the Reference is itself shown wrong against ground truth, the Reference is corrected first.

---

### 4.3.1 Authorized Technical Ground Truth

Specifications and hardware behavior definitions must derive from authoritative historical sources and validated observations.

The primary technical references for the RECONSTRUCTED MACHINE are:

- Commodore Amiga Hardware Reference Manual;
- Commodore Amiga ROM Kernel Reference Manuals;
- Motorola MC68000 Family Programmer's Reference Manual.

The primary technical references for the HOST PLATFORM on which it is reconstructed are:

- Arm Architecture Reference Manual for A-profile architecture (ARM DDI 0487);
- BCM2711 ARM Peripherals (Raspberry Pi 4 reference platform datasheet).

These two groups are not interchangeable, and the boundary is normative. An Arm or Broadcom source is authoritative for host-platform questions only - exception levels, translation tables, memory attributes, caches, the generic timer, peripheral register behavior. It carries NO authority over Amiga or MC68000 behavior, where the three sources above remain sole authority. An Amiga or Motorola source likewise settles nothing about AArch64.

The host-platform group was added on 2026-08-25, on Francesco's approval, when R0374 became the first Release whose correctness depended on a statement about AArch64 rather than about the Amiga. For 373 Releases the gap was invisible because src/machine is platform-independent by construction and every question was an Amiga question.

Additional information sources may be considered only when their reliability is evaluated.

Behavioral assumptions not supported by primary documentation or physical hardware trace validation must be explicitly marked as hypotheses.

Unvalidated assumptions cannot become architectural dependencies until confirmed.

---

## 4.4 Determinism and Reproducibility

Aminds must be deterministic **at the granularity its architecture defines**. From v2.0 that granularity is the **scanline**.

Given the same:

- machine profile;
- system software;
- configuration;
- input sequence;

every scanline's **published state** (§17.3) is identical between runs — whatever cores executed the line's processes, in whatever order. Determinism at the **colour-clock** level is **not required by this contract**: what it fixes is the published state at every barrier. *(v2.1: the bus process happens to execute the Frozen Reference's colour-clock loop inside the line, so its output is identical to the Reference's as a **measured property** — what the Oracle (§17.8) measures is identical output on the acceptance set, not cycle identity — and not as a constraint of this section; a release that reorders the bus process's internal work must pass the Oracle exactly and should also compare the per-cycle bus trace (ADR-0064 D5).)*

Determinism at the scanline is essential, for the same reasons cycle-level determinism was:

- debugging;
- regression testing;
- architectural validation;
- AI-assisted development.

A scanline whose published state differs between two runs is a defect and must be investigated. **Scanline determinism is a constraint, not a priority that performance may trade against** — which is why it sits below Performance in §4.5 and §7.3 and is still never given up: those orders rank *trade-offs*, and this is not one.

*(v2.0 history, kept: Francesco's instruction was to disregard determinism at the colour clock; keeping it at the scanline is this text's proposal, and it is not free: it costs per-line buffering of chip-RAM writes and a deterministic merge at every barrier, plus read-your-own-writes inside each component, which unbuffered direct writes would avoid. It is proposed because without it the machine cannot be tested by comparison, and the price is paid once, in the Scanline Skeleton. Francesco ratified it explicitly, knowing the cost, on 2026-09-29.)*

---

## 4.5 Correctness Before Optimization

Performance optimization must never compromise machine correctness.

Above any order of trade-offs stands one constraint that is not traded: **scanline determinism** (§4.4). The priority order among the things that *are* traded, revised in v2.0 and ratified explicitly by Francesco on 2026-09-29, is:

1. correct behavior — perceptual equivalence to the Frozen Reference (§17.8);
2. architectural clarity;
3. **performance**;
4. maintainability;
5. reproducibility at the scanline (§4.4) — **a constraint, never traded** (§4.4); it is listed last only because it is not a trade-off dimension.

*(In v1.x performance was fifth and reproducibility third. v2.0 exists to make the machine fast; the order says so.)*

Premature micro-optimization is considered a risk when it introduces complexity before correctness has been demonstrated.

---

### 4.5.1 Real-Time Execution Boundary

Achieving hard real-time execution requirements is not considered optional performance optimization.

Requirements such as:

- 50Hz/60Hz frame pacing;
- DMA timing — from v2.1, the Reference's per-slot arbitration inside the bus process (§18.3);
- Copper execution timing;
- input latency constraints;

are classified as requirements of Historical Fidelity.

Real-time execution behavior is part of reproducing the original machine.

---

## 4.6 Historical Hardware Constraints Over Modern Patterns

Modern software engineering patterns must not be introduced automatically.

Architectural choices must be evaluated against the specific requirements of Aminds:

- deterministic execution;
- hardware fidelity;
- low latency;
- resource awareness;
- timing accuracy.

Patterns effective in modern application software may be inappropriate for hardware emulation.

The correct architecture is the one that best preserves the behavior of the original machine. Modernity is not automatically an improvement.

---

# 5. Specification Driven Development

## 5.1 No Code Without Specification

Aminds follows a specification-driven development model.

No significant implementation work begins without a defined specification.

Every development activity must start from:

- a clear objective;
- defined boundaries;
- expected behavior;
- validation criteria.

The development process is:

Release Goal
↓
Technical Specifications
↓
Architecture Review
↓
Acceptance Tests Definition
↓
Implementation
↓
Validation
↓
Release Freeze

---

## 5.2 Release as an Engineering Unit

An Aminds release is a complete engineering iteration.

Each release represents:

- a defined improvement;
- a controlled scope;
- measurable progress;
- validated implementation.

A release must contain:

- release definition document;
- technical specifications;
- acceptance tests;
- implementation changes;
- validation evidence.

---

## 5.3 Release Scope Discipline

Each release must define:

- what will be implemented;
- what will not be implemented;
- architectural constraints;
- expected results.

Features outside the release scope must not be introduced accidentally. Controlled limitation is preferred over uncontrolled expansion.

---

## 5.4 Specifications Are Implementation Contracts

Release specifications define:

- required behavior;
- technical constraints;
- expected interfaces;
- validation methods.

A specification describes the engineering objective of the current release, not the entire platform. Specifications evolve together with the project.

---

## 5.5 Acceptance Tests and Dual-Layer Validation

Acceptance tests are part of the initial design process.

A feature is considered defined only when its expected behavior can be validated.

---

### 5.5.1 Dual-Layer Validation Strategy

Acceptance tests must be implemented across two distinct execution layers:

#### Host-Side Automated Testing

Unit and logic tests executed on development environments.

Examples:

- CPU opcode validation;
- register state verification;
- memory mapping tests;
- deterministic component tests.

The objective is fast regression detection.

---

#### Bare-Metal Target Validation

Validation executed directly on physical ARM64 target hardware — Raspberry Pi 4 for the reference implementation.

Examples:

- real-time execution validation;
- display synchronization;
- input latency;
- physical peripheral behavior.

The objective is confirming real machine behavior.

---

# 6. Developer and AI Collaboration Principles

## 6.1 Unified Engineering Standards

Aminds is developed through collaboration between human engineers and AI coding agents.

AI coding agents are considered engineering collaborators, not autonomous code generators.

Both humans and AI agents must follow the same standards:

- understand before implementing;
- respect architectural principles;
- follow release specifications;
- document decisions;
- validate changes.

---

## 6.2 Context and Scope Discipline

Developers and AI agents must operate strictly within the active release boundary.

The complete context priority hierarchy — which artifacts take precedence, and in which order they must be loaded before work begins — is defined once, authoritatively, in Part III, *Source of Truth and Authority Model*, and elaborated for AI agents specifically in Part V, *AI Engineering Workflow*, Sec. 35.2.

Future roadmap items must not influence current implementation unless explicitly requested.

---

## 6.3 Architectural Authority

AI agents must not independently modify:

- core architecture;
- repository structure;
- development philosophy;
- hardware abstraction boundaries.

Architectural modifications require explicit human approval.

Before introducing significant structural modifications, proposed changes, architectural impacts, and alternatives must be explicitly explained.

---

## 6.4 No Fabricated Knowledge

Neither developers nor AI agents may invent:

- hardware behavior;
- undocumented compatibility rules;
- historical assumptions;
- technical specifications.

When information is uncertain, it must trigger investigation against Authorized Technical Ground Truth, not speculation.

---

## 6.5 Smallest Correct Change Principle

Changes should be limited to the smallest scope required to achieve the intended result.

Unnecessary refactoring during feature implementation increases risk and must be avoided.

Existing implementations must not be replaced without understanding their purpose and dependencies.

---

# 7. Quality and Governance Principles

## 7.1 Quality Over Speed

Development speed is never a primary success metric.

A slower, correct implementation is preferred over a fast, brittle implementation.

Long-term correctness has absolute priority over short-term progress.

---

## 7.2 No Magic Principle

Every behavior implemented by Aminds must have an explainable and documented reason originating from:

- hardware modeling;
- machine configuration;
- documented software requirements.

Undocumented exceptions, hidden compatibility hacks, and unexplained constants are considered technical defects.

---

## 7.3 Priority Order in Decision Making

One constraint stands above this order and is never traded against it: scanline determinism (§4.4). Among the things that are traded, when multiple engineering solutions exist, decisions must follow this strict priority order:

1. Historical Fidelity — from v2.0, perceptual fidelity to the Frozen Reference at the scanline (§17.8)
2. Architectural Correctness
3. **Performance**
4. Maintainability
5. Reproducibility — at the scanline (§4.4), **a constraint that this order does not trade**
6. Development Convenience

*(v2.0 moves Performance from fifth to third; Francesco ratified this order explicitly on 2026-09-29.)*

Development convenience is never the deciding factor.

---

## 7.4 Knowledge Preservation and Documentation

Aminds is a digital preservation project.

The final product consists of:

- source code;
- specifications;
- architectural decision records;
- validation knowledge.

Every significant decision must be documented so future engineers can understand why it was made without relying on implicit assumptions.

---

## 7.5 Architectural Decision Records

Significant architectural decisions must be documented through Architectural Decision Records (ADR).

An ADR must describe:

- the problem being solved;
- considered alternatives;
- chosen solution;
- technical consequences;
- future implications.

Architectural decisions must remain understandable independently from the original author.

---

## 7.6 Experimental Code Isolation

Experimental implementations must remain isolated from production architecture.

Prototype code must not silently become part of the validated platform.

Experimental features require explicit promotion through the release process.

---

## 7.7 Historical Behavior Preservation

Previously validated historical behaviors must not regress without explicit architectural justification.

Every release must preserve or intentionally evolve previously validated machine behavior.

---

# 8. Long Term Engineering Philosophy

## 8.1 Build Like a Preservation Project

Aminds must be developed as a digital preservation project.

The objective is not only creating software. The objective is preserving knowledge, behavior and experience.

---

## 8.2 Documentation Is Part of the Product

The Aminds product consists of:

- source code;
- specifications;
- documentation;
- architectural decisions;
- validation knowledge.

Code without documented reasoning represents incomplete preservation.

---

## 8.3 Future Generations Principle

Every important decision should consider:

"Will another engineer be able to understand why this decision was made many years from now?"

Aminds must remain understandable beyond the people who originally created it.

---

## 8.4 Engineering Legacy

The ultimate objective is not only to build a working platform.

The objective is to create a technically rigorous representation of the Amiga computer that can be studied, maintained and evolved by future generations.

Aminds preserves both:

- the machine;
- the knowledge required to understand the machine.

---

# Part III — Development Model

# 9. Development Execution Model

## 9.1 Applying Specification Driven Development

Aminds development operationalizes the engineering principles defined in Part II through a strictly controlled execution model.

Part II defines the principles, constraints and engineering values that guide the project.

Part III defines the conceptual engineering flow and the authority model that ensure consistency across:

- human developers;
- AI coding agents;
- future maintainers.

Part V, *Release Engineering Framework*, operationalizes this flow through formal Engineering Gates and the full documentation, validation, AI-workflow and preservation framework. Part III intentionally stays at the conceptual level; the operational detail lives in Part V, referenced throughout this chapter.

Every implementation activity must originate from:

- an approved release objective;
- defined technical specifications;
- explicit validation criteria;
- documented architectural decisions when required.

The relationship between development phases and Part V's Engineering Gates is:

Release Definition → Gate 0 — Release Planning
Technical Specifications → Gate 1 — Specification Approval
Architecture Review → Gate 2 — Architecture Review
Acceptance Test Definition → Gate 3 Preparation — Implementation Readiness
Implementation → Gate 3 Execution
Validation → Gate 4 — Dual-Layer Validation
Release Freeze → Gate 5 — Release Freeze

The development process exists to ensure that implementation is always the consequence of engineering decisions.

---

## 9.2 Release-Oriented Development

The fundamental execution unit of Aminds development is the Release.

Development activities are organized around controlled engineering iterations, not isolated features, temporary experiments, or uncontrolled code modifications.

Each release represents:

- a defined engineering objective;
- a bounded implementation scope;
- approved technical specifications;
- validated machine configuration;
- measurable acceptance criteria;
- documented implementation;
- a frozen historical state.

A release is a complete engineering artifact, not a simple collection of code changes. The full release lifecycle, documentation requirements and freeze process are defined in Part V.

---

## 9.3 Code Is the Final Implementation Artifact

Code is produced only after the engineering intent has been completely defined.

Before implementation begins, the following elements must exist:

- release objective;
- technical specifications;
- architectural boundaries;
- machine configuration baseline;
- acceptance criteria;
- validation strategy.

The development sequence is:

Release Definition
↓
Technical Specifications
↓
Architecture Review
↓
Acceptance Test Definition
↓
Implementation
↓
Validation
↓
Release Freeze

Code is the final artifact produced by the engineering process. Code is never the starting point of architectural decisions.

---

## 9.4 Controlled Evolution

Aminds evolves through incremental and validated improvements.

The project explicitly avoids:

- uncontrolled growth;
- undocumented changes;
- architectural drift;
- speculative implementation;
- premature complexity.

Architectural complexity is introduced only when justified by:

- historical machine behavior;
- validated compatibility requirements;
- clearly defined engineering objectives.

Aminds must evolve by understanding the machine, not by accumulating features.

---

# 10. Release Identification and Configuration Baseline

## 10.1 Release Identifier Immutability

Every release identifier is permanent and immutable once assigned.

The official naming convention is:

RXXXX_ShortName

Where:

- XXXX represents a four-digit sequential identifier;
- numbering starts from R0001;
- identifiers are zero-padded;
- ShortName provides a concise release identity.

Examples:

R0001_A500_Baseline
R0002_MC68000_Core
R0003_ARM64_BareMetal

Release identifiers:

- are sequential;
- are unique;
- are never reused.

A frozen release identifier cannot represent another engineering objective.

---

## 10.2 Machine Configuration Baseline

Every release must explicitly define the machine configuration against which implementation and validation are performed.

A machine configuration baseline may include:

- CPU model;
- chipset configuration;
- memory configuration;
- ROM version;
- storage configuration;
- peripheral configuration.

Example:

Amiga 500
OCS chipset
Motorola MC68000
512KB Chip RAM
Kickstart 1.3

Validated machine configurations become part of the historical record of Aminds. The Release Definition Document format that carries this baseline is defined in Part V, Sec. 30.3.

---

# 11. Source of Truth and Authority Model

## 11.1 Authority During Active Development

During active development, the authority order is:

1. Aminds Development Manifest;
2. Active Release Document;
3. Approved Technical Specifications;
4. Acceptance Tests;
5. Existing Implementation.

Higher-level artifacts always take precedence over lower-level artifacts. Existing code never overrides approved specifications.

This is the hierarchy that governs day-to-day engineering decisions and conflict resolution while a release is open. The equivalent context-loading hierarchy used by AI coding agents when starting a task is defined in Part V, Sec. 35.2, and follows the same ordering with two additions specific to AI operation: frozen architecture principles and Architectural Decision Records.

---

## 11.2 Authority After Release Freeze

Aminds maintains a clear hierarchy of authoritative artifacts once a release is frozen.

The source of truth order is:

1. Frozen Manifest;
2. Frozen Release Documentation;
3. Approved Specifications;
4. Validation Evidence;
5. Implementation State.

Implementation must always be interpreted through documented engineering intent, never assumed from code alone.

---

## 11.3 Repository Evolution Model

The repository must preserve both:

- frozen historical states;
- active development progress.

Frozen releases represent validated history. Active development represents future evolution. Historical states must remain reproducible.

---

## 11.4 Incremental Complexity

Aminds must increase complexity only when required by new capabilities.

The project avoids speculative implementation and unnecessary redesign.

---

## 11.5 Knowledge Accumulation

Every release must increase the technical knowledge of the project.

The objective is not only software evolution. The objective is accumulated understanding of the recreated machine.

---

## 11.6 Preservation Through Evolution

Aminds evolves without losing its historical identity.

Each release contributes to preserving:

- Amiga machine behavior;
- software environment;
- engineering knowledge required to understand the machine.

Aminds preserves not only the computer. Aminds preserves the knowledge required to rebuild and understand it.

---

# Part IV — Architecture Principles

# 12. Architectural Foundation

## 12.1 Architecture as a Preservation Model

Aminds architecture exists to preserve the behavior, structure and experience of the original Amiga computer through modern engineering.

Aminds is not designed as a software compatibility layer. Aminds is designed as a virtual machine preservation platform.

The architecture must preserve the relationship between:

- processor;
- memory;
- custom hardware;
- timing behavior;
- operating environment;
- storage devices;
- peripherals;
- user interaction.

The objective is not only executing historical software. The objective is recreating the machine environment that made that software possible.

---

## 12.2 The Virtual Machine First Principle

The central architectural entity of Aminds is the Virtual Amiga Machine.

The architecture hierarchy is:

Physical Platform
↓
Aminds Platform Integration Layer
↓
Virtual Amiga Machine
↓
Machine Configuration
↓
Software Environment
↓
User Experience

The Virtual Amiga Machine is independent from the physical platform that executes it. The physical platform — Raspberry Pi 4 as the reference implementation — provides the physical foundation. It does not define the behavior of the recreated machine. Portability to other ARM64 platforms is achieved through the Hardware Abstraction Layer defined in Sec. 14.4, without any change to the Virtual Amiga Machine itself.

---

## 12.3 Hardware Reality as Architectural Reference

The original hardware architecture represents the primary reference model.

Architectural decisions must originate from:

- historical hardware behavior;
- technical documentation;
- validated observations;
- reproducible experiments.

The architecture must model the machine that existed. It must not redesign the machine according to modern software assumptions.

From v2.0 the Frozen Reference (§2.3.1) stands beside the original hardware as an architectural reference: the hardware for what the machine **does**, the Reference for what it **produces** at scanline granularity. v2.0 redesigns the *implementation's* granularity of time; what software observes is the Amiga — deterministic at the scanline, exact in the beam, the fixed DMA and the Copper, and within §17.6's approximations elsewhere.

---

## 12.4 Architecture Before Implementation

No implementation decision may define architecture accidentally.

Architecture must exist before code is produced.

The architectural sequence is:

Historical Understanding
↓
Behavior Definition
↓
Architecture Design
↓
Specification
↓
Implementation
↓
Validation

The implementation exists to realize the architecture. The architecture must never emerge accidentally from implementation details.

---

# 13. Bare-Metal Target Architecture

## 13.1 Direct Hardware Execution Model

Aminds is designed to run directly on ARM64 bare-metal hardware without an intervening host operating system.

The platform integration layer interacts directly with physical hardware to:

- eliminate operating system scheduler dependency;
- minimize input latency;
- maintain precise display timing;
- provide deterministic execution behavior.

Aminds does not assume the presence of:

- Linux kernel services;
- POSIX APIs;
- host operating system facilities;
- background system services.

The target platform is a dedicated Amiga preservation machine, on whichever supported ARM64 board it runs.

---

## 13.2 Raspberry Pi 4 as the Reference Preservation Platform

Raspberry Pi 4 is the reference physical platform for Aminds — the first ARM64 board targeted, and the one against which the initial machine profiles, Engineering Gates and Bare-Metal Target Validation are defined.

It was selected as the reference because it provides:

- compact dimensions;
- low power consumption;
- hardware availability;
- long-term accessibility;
- sufficient computational capability;
- direct, memory-mapped hardware access to every peripheral Aminds needs (UART, GPIO, timers, interrupt controller, DMA), documented in an official, freely available datasheet;
- a mature, trusted, open-source bare-metal development ecosystem, which matters directly given this project's team composition (Roadmap Sec. 3).

Raspberry Pi 4 is not considered a generic computer running an application, and it is not considered the only platform Aminds will ever support. It is the physical foundation of the first dedicated virtual Amiga platform, and the reference implementation against which every other ARM64 platform's Hardware Abstraction Layer is validated.

Raspberry Pi 5 was the original reference platform in earlier versions of this Manifest. It was superseded per ADR-0002: its I/O is not directly memory-mapped but sits behind a PCIe-attached southbridge (RP1), making a first bare-metal bring-up disproportionately difficult for this project's team. Raspberry Pi 5 remains the leading candidate for the first demonstration of the ARM64 Platform Portability objective (Sec. 13.6), once the HAL boundary has been proven on Raspberry Pi 4.

---

## 13.3 Host Independence Principle

Development environments may include:

- Linux;
- macOS;
- cross-compilation environments;
- automated testing environments.

However, the final execution environment must not depend on them.

The final platform must remain independent from any host operating system.

---

## 13.4 Host Abstraction Boundary

The host platform must remain invisible to the user.

From power-on to shutdown, Aminds must present:

- Amiga hardware behavior;
- Amiga boot process;
- Amiga interaction model.

The underlying ARM64 hardware — whichever board it is — must disappear behind the Aminds architecture.

---

## 13.5 Multi-Core Execution Strategy

From v2.0 the multi-core strategy **is** the execution model: the machine's processes synchronise once per scanline (§17.3), and between two barriers any process may run on any core. From v2.1 the processes are: the **bus process** — the 68000, the Copper, the Blitter, Agnus's slot arbitration, the audio and disk DMA engines, the drive, the serial port and the CIAs, one process, colour clock by colour clock as in the Frozen Reference — **Denise**, which consumes the line one line behind — from v2.2 at least one line and at most the record queue's depth behind (§17.3) — **Paula's sample output**, the **HAL-side models' host-facing halves** (the keyboard model, the pointing model, the serial line's far end, disk-image I/O — their machine-facing steps execute at the barrier, §17.3) and **presentation**. Inside a line the schedule has exactly one dependency: the bus process before Denise, pipelined; **no cross-core wait exists inside a line** — *from v2.2 the schedule has a second dependency, the reverse one, and it is the one cross-core wait inside a line: a `CLXDAT` read waits for Denise to have finished the lines whose collision bits it returns (§17.3).*

Multi-core utilization must never compromise:

- scanline-level determinism (§4.4) — the published state of a line is a pure function of the previous barrier's state;
- the published-state contract at the barrier (§17.3);
- perceptual fidelity as the Oracle measures it (§17.8).

Parallel execution is therefore allowed by construction wherever the barrier contract holds, and forbidden wherever a component would read another's *unpublished, non-derivable* state between barriers (§17.3). The colour-clock interleaving that made the cycle-exact machine serial (R0485–R0499) stays inside the bus process, which remains serial by nature; what the barrier frees is everything outside it — Denise, audio output, presentation — where that research found slack (R0499 `architecture_decision.md` Q7: Denise a line, audio 64 colour clocks; presentation, R0493 §2.4). The Blitter, which it also found movable, stays in the bus process under A2. v2.1 says so plainly: the multicore headroom is bounded by the bus process's share of the line.

The responsibility groups below are v1.x's and are kept as history and as one possible allocation; from v2.1 the bus process is one process and Denise, Paula's output, the HAL-side models' host-facing halves and presentation are the others; the allocation of processes to cores is decided per release from the per-line critical path (Roadmap: SMP Substrate).

Potential execution responsibilities may include:

Primary Emulation Engine:

- MC68000 execution;
- custom chipset execution;
- DMA arbitration;
- Copper execution;
- Blitter execution.

Presentation Pipeline:

- framebuffer processing;
- display synchronization;
- video output management.

Peripheral Pipeline:

- audio processing;
- physical input acquisition;
- external device communication.

Diagnostic Pipeline:

- tracing;
- logging;
- debugging interfaces.

The exact core allocation is an implementation decision and must be validated through release specifications, on a per-platform basis where core counts or topology differ.

---

## 13.6 ARM64 Platform Portability

Portability to ARM64 bare-metal platforms beyond the reference Raspberry Pi 4 implementation is an explicit architectural objective of Aminds, not an afterthought.

This objective is achieved exclusively through the Hardware Abstraction Layer defined in Sec. 14.4: every piece of platform-specific code — display output, audio output, input acquisition, hardware timers, storage interfaces, peripheral communication — must be confined to a HAL implementation for that platform.

Adding support for a new ARM64 platform must never require changes to:

- the emulation core;
- the Virtual Amiga Machine model;
- machine profiles or software environment profiles;
- timing or event architecture.

A new platform is supported by writing a new HAL implementation against the existing HAL interface, and validating it through the same Dual-Layer Validation Strategy used for the reference platform. If a new platform's requirements cannot be met without changing code outside the HAL, this is treated as an architectural defect in the HAL boundary, to be corrected through an Architectural Decision Record rather than through platform-specific exceptions elsewhere in the codebase.

---

# 14. Aminds Layered Architecture

## 14.1 Architectural Layers

Aminds architecture is divided into clearly defined layers:

Physical Hardware Layer
↓
Platform Integration Layer
↓
Hardware Abstraction Layer
↓
Emulation Core
↓
Virtual Machine Model
↓
Device Models
↓
Software Environment
↓
User Interaction

Each layer has a specific responsibility.

---

## 14.2 Layer Responsibility Principle

Every architectural layer must define:

- responsibilities;
- interfaces;
- dependencies;
- validation requirements.

A layer must not bypass another layer to access hidden implementation details.

Architectural boundaries exist to preserve clarity and maintainability.

---

## 14.3 No Leakage Principle

Hardware platform details must not leak into the virtual machine model.

Example:

Incorrect:

The Amiga video system changes because the target ARM64 board uses a specific display interface.

Correct:

The platform integration layer reproduces the video behavior generated by the Amiga machine model, for whichever ARM64 board it is running on.

The recreated machine defines behavior. The platform adapts to that behavior.

---

## 14.4 Bare-Metal HAL Boundaries

The Platform Integration Layer must expose explicit hardware abstraction boundaries.

The Hardware Abstraction Layer provides controlled access between Aminds and the physical resources of the ARM64 board it runs on. This is the single mechanism through which Aminds achieves portability across the ARM64 platform family described in Sec. 13.6: every supported board has its own HAL implementation behind the same interface, while the emulation core and virtual machine model remain identical across all of them.

HAL responsibilities include:

- display output;
- audio output;
- input acquisition;
- hardware timers;
- storage interfaces;
- peripheral communication.

Example HAL responsibilities:

- frame submission;
- audio buffer submission;
- input event retrieval;
- hardware tick retrieval.

The HAL implementation differs between execution environments and between target platforms.

Host-side validation environments may provide:

- software mocks;
- deterministic simulators;
- test harnesses.

ARM64 bare-metal target environments — Raspberry Pi 4 as the reference implementation — provide:

- direct hardware access;
- physical peripheral interfaces;
- real-time execution services.

The HAL must never contain Amiga hardware behavior. It only provides access to the physical platform.

---

# 15. Virtual Machine Architecture

## 15.1 Machine Model as the Core Entity

The Virtual Amiga Machine represents the complete historical computer configuration recreated by Aminds.

The Virtual Machine is the central architectural entity. It defines the behavior of:

- processor;
- memory system;
- custom chipset;
- interrupt system;
- DMA mechanisms;
- timers;
- connected devices;
- machine configuration.

The Virtual Machine must remain independent from:

- the specific ARM64 board it runs on;
- host operating systems;
- development environments.

The Virtual Machine represents the Amiga. Everything else exists to execute, validate and preserve it.

---

## 15.2 Machine Profiles

Every supported Amiga configuration must be represented through explicit machine profiles.

A machine profile defines a historically coherent system.

A machine profile includes:

- CPU model;
- chipset generation;
- memory configuration;
- ROM configuration;
- storage devices;
- peripheral configuration;
- timing characteristics.

Examples:

- Amiga 500 OCS;
- Amiga 500+ ECS;
- Amiga 2000 ECS.

A machine profile must represent a real historical computer configuration. It must not become an arbitrary collection of independent features.

---

## 15.3 Machine Profile Integrity Principle

A machine profile must describe a complete and internally consistent machine.

The following approach is prohibited:

"Enable every available feature and create a maximum compatibility configuration."

The objective is not creating a fictional Amiga. The objective is recreating historical machines.

A machine profile must answer:

"What real computer configuration did this represent?"

---

## 15.4 Software Environment Profiles

Software execution depends on the environment expected by the original software.

Aminds separates:

Machine Profile

from

Software Environment Profile

A software environment profile may define:

- ROM version;
- operating system version;
- filesystem configuration;
- storage media;
- compatibility requirements.

Software compatibility must emerge from accurate environment recreation. Application-specific exceptions are prohibited unless historically justified.

---

## 15.5 Machine State Model

The Virtual Machine state must represent all relevant hardware conditions required for deterministic execution.

Machine state includes:

- CPU state;
- memory state;
- chipset registers;
- DMA state;
- interrupt state;
- device state;
- timing state.

The complete machine state must be:

- observable;
- reproducible;
- serializable when required for debugging and validation.

---

## 15.6 State Ownership Principle

Every machine state element must have one authoritative owner.

Examples:

CPU subsystem owns:

- CPU registers;
- program counter;
- status register;
- execution state.

Memory subsystem owns:

- memory contents;
- address mapping;
- access rules.

Chipset subsystem owns:

- custom registers;
- DMA state;
- video state;
- hardware event state.

Device subsystems own:

- peripheral-specific state.

Shared state must not exist without explicit architectural definition.

From v2.1 chip RAM, slow RAM, the custom register file, the CIAs, the drive and its medium and the interrupt state have **one owner, the bus process** (§17.3), and are written only in its context: by its members within the line, and at the barrier by the merge *(from v2.2, the collision merge at a `CLXDAT` read inside the line, §17.3)* and by the HAL-side models' machine-facing steps, which execute against its live state at the barrier's step boundary before it resumes. The other processes — Denise, Paula's output, the HAL-side models' host-facing halves, presentation — read only what the bus process publishes at the barrier and publish only their inputs to it: Denise her per-line collision deltas *(from v2.2 taken by the bus process at a `CLXDAT` read)*, the host-facing halves the events they gathered. No write buffering, no chip-RAM merge and no wait inside a line exist *(from v2.2, one wait: the `CLXDAT` read's, §17.3)*. *(v2.0's several buffered writers and its one wait are withdrawn.)*

---

## 15.7 State Visibility Principle

Hardware state must remain observable without violating ownership boundaries.

Debugging, tracing and validation systems may inspect machine state.

However:

- observation must not modify execution behavior;
- debugging must not introduce hidden dependencies;
- validation mechanisms must not become part of the machine model.

The machine must remain deterministic with or without diagnostic tools enabled.

---

# 16. Emulation Core Architecture

## 16.1 Component Based Architecture

The Emulation Core is composed of independent architectural components.

Each component represents a specific machine responsibility.

Core components include:

- CPU subsystem;
- memory subsystem;
- chipset subsystem;
- DMA engine;
- interrupt controller;
- timer subsystem;
- peripheral controllers.

The component model must reflect historical hardware responsibilities.

---

## 16.2 Component Isolation Principle

Every component must be:

- independently understandable;
- independently testable;
- observable;
- replaceable when required.

A component must have:

- clear ownership;
- defined interfaces;
- explicit dependencies.

---

## 16.3 No Hidden Coupling

Hidden dependencies between components are prohibited.

Hardware relationships must be represented explicitly.

The architecture must avoid:

- global mutable state;
- implicit communication paths;
- undocumented side effects.

Every interaction between hardware components must be traceable.

---

## 16.4 Component Communication Model

Communication between emulated hardware components must preserve scanline-level determinism (§4.4): every cross-component effect is applied either at a horizontal position the source defines exactly — the Copper's register writes (§19.5) — or at the scanline barrier, or, among the members of the bus process, at its exact colour clock inside that one process (§17.3) — never at a position that depends on which core ran what, or when.

Component interactions must define:

- event generation;
- event consumption;
- ordering rules;
- synchronization requirements.

The architecture must avoid relying on accidental execution ordering.

---

# 17. Timing and Event Architecture

## 17.1 Timing as a First-Class Concept

Time is part of the Amiga hardware model.

Timing behavior is not an implementation detail.

The architecture must explicitly represent:

- CPU execution timing;
- DMA scheduling;
- video timing;
- audio timing;
- input timing;
- peripheral timing.

---

## 17.2 Master Clock and CCK Execution Engine

From v2.0 Aminds uses the Amiga **scanline** as the unit of machine **execution** and the Color Clock (CCK) as the unit of horizontal **position**.

System time is derived from the historical Amiga timing model: 227 colour clocks per PAL line, the long/short-line and line-count rules of the video standard preserved (ADR-0040), fields and frames as before.

The emulation engine advances **one scanline at a time**. Within a line the **bus process** executes the line colour clock by colour clock, as the Frozen Reference's bus loop does, and the other processes execute their line's work from published state; at the line's end all processes publish and the next line begins from the published state (§17.3). Colour clocks remain the unit in which horizontal positions are expressed and the unit in which the bus process interleaves its own members; across processes nothing is interleaved below the line.

The target ARM64 processor clock — the Cortex-A72 clock on the reference Raspberry Pi 4 implementation — is used only to execute machine state transitions within available real-time deadlines.

The host processor clock does not define Amiga time. The Amiga timing model defines execution.

---

## 17.3 Scanline Execution Principle

The scanline is the machine's execution quantum, and the **barrier** at its end is the machine's only synchronisation point — *from v2.2, with one more, inside the line: a `CLXDAT` read (below).* The contract:

- **At line start** each process receives what it consumes from the previous barrier: the bus process its own state with the merge applied *(from v2.2 the collision merge is applied at a `CLXDAT` read instead, below)*; Denise and Paula's output the bus process's line record; the HAL-side models' host-facing halves the state they display or persist.
- **Within the line** each process performs its line's work **independently**, from that state and its own: the **bus process** — the 68000, the Copper, the Blitter, Agnus's slot arbitration, the audio and disk DMA engines, the drive, the serial port and the CIAs — executes the line colour clock by colour clock, exactly as the Frozen Reference's bus loop does (§18.3), and publishes the words it fetched for bitplanes and sprites, the Denise-visible register writes with their positions, the audio output stage's inputs at every 64th colour clock, its interrupt raises and its line-end state; **Denise** composes the **previous** line, one line behind (below) — *from v2.2 a line the bus process has closed, at least one line and at most the record queue's depth behind, in the lines' order (the **record queue** is the queue of closed line records the bus process has handed to Denise and she has not yet replayed; its depth is fixed by the implementing ADR);* **Paula's output** computes the clamp, the sides, the mix, the ADR-0045 A1 filter and the sink's samples from the output-stage inputs the bus process published (each channel's output sample and volume, and reset); the channel state machines are members of the bus process; the HAL-side models' host-facing halves (input acquisition, disk-image file I/O, the serial line's far end) gather events for the next barrier; their machine-facing steps run at the barrier (below).
- **What a component may observe within the line — the rule that makes the machine both independent and testable:** any **deterministic function of (a) the state published at the previous barrier, (b) its own writes in this line, (c) closed-form durations** — a sample's position from its period, a line's length from the video standard — **and (d) the positioned writes and raises of processes scheduled before it in the line** — *and, from v2.2, (e) at a `CLXDAT` read in line L, Denise's collision results for the lines up to L−2, obtained at the read (below)*. The line has a **schedule**, and it is the only ordering inside a line: the **bus process** runs first and alone — its members (the 68000, the Copper, the Blitter, the DMA engines, the drive, the serial port, the CIAs) see one another at their exact colour clocks, as on the hardware, so no estimate exists among them; **Denise** consumes the line's published fetch words and positioned writes **one line behind**, as a pipelined post-barrier consumer *(from v2.2 at least one line and at most the record queue's depth behind; she consumes only closed lines, in their order, so what she composes is unchanged)*; **Paula's output, presentation and the HAL-side models' host-facing halves** run beside them from published state (Paula's one-line output lag is disclosed in §17.6 and changes no sample). These dependencies are the line's only ones *(from v2.2, with (e)'s reverse dependency at a `CLXDAT` read)*. Concretely: the 68000 sees `BBUSY` at the colour clock the hardware sets it, the Copper's writes at their clocks, the Blitter's words as they are written, its own `INTREQ` and `INTENA` writes immediately; it reads `VHPOSR` and `VPOSR` as the **true** position; it reads its CIA timers exactly. A process that needs a result none of (a)–(d) *(from v2.2, (a)–(e))* can give has found a design error.
- **When a blit starts.** At the colour clock of the `BLTSIZE` write — the 68000's or the Copper's — inside the bus process, under the Frozen Reference's arbitration (§18.3, §19.6), so that `WaitBlit` loops, line-draw loops and self-modifying blits behave as on the hardware. *(The provisional choice ratified on 2026-09-29 — a start at the barrier, to be decided on the measured blit-start rate — is settled by v2.1; the measurement, a peak of two starts per scanline, stays on record in `docs/research/blit_start_rate/`.)*
- **Positions of effects crossing components within the line:** the Copper's register writes carry their **exact** colour-clock position, and **display fetch and Denise honour every one of them at that position, whatever register it touches** — pointers, modulos, `BPLCON0`, DDF — because the Copper's line output is a function of published state alone, and the split screens and per-screen Copper lists of the acceptance set rest on this. The 68000's and the Blitter's writes carry their **exact** colour-clock position too: all three are members of the bus process, and the bus process's publications carry the order the hardware gave them. Nothing that crosses processes inside a line is estimated; what crosses is published at the barrier *(from v2.2, except Denise's collision results, taken at a `CLXDAT` read)*. The approximations §17.6 accepts are those of the consumers' lag, not of position.
- **Interrupts within the line.** Every interrupt source — `VERTB`, the Copper's, the Blitter's, the audio channels', the disk's, the serial port's, the CIAs' — is a member of the bus process and raises at its exact colour clock; the 68000 acknowledges at its own clock, as on the hardware. *(v2.0's positioned-event merge of raises and acknowledges is withdrawn: there is nothing left to merge.)*
- **At the barrier** every process publishes: the bus process its line record — the fetched display words at their slots, the Denise-visible register writes with their positions, the audio output stage's inputs at every 64th colour clock, its raises, its line-end state — Denise her per-line collision deltas for the line before *(from v2.2, for the lines she has replayed, taken by the bus process at a `CLXDAT` read, not at the barrier)*, the HAL-side models' host-facing halves the events they gathered (the machine-facing steps publish nothing; they run in the bus process's context, below). The bus process's own effects are already applied, in its internal order: the Frozen Reference's within-clock engine order, then the 68000 (its members' register writes and raises can coincide in one clock — a CIA raise, an audio raise and a Copper write — and are ordered as the Reference orders them). At the barrier the merge applies, in this order: **Denise's collision bits for the line before**, after the bus process has run the current line (Denise runs one line behind), under the rule that **a read that changes state, such as `CLXDAT`'s read-to-clear, clears only the bits present in the value it returned** *(Erratum E1, 2026-10-02)*, so a read cannot clear collisions it never saw; *(from v2.2 Denise's collision bits are **not** merged at the barrier. **A `CLXDAT` read made in line L first merges, from Denise, the collision bits of every line up to L−2 not yet merged**, under the same reset filter — a bit older than the last reset the bus process executed is dropped — and then returns the register and clears what it returned, under E1. The read waits for Denise to have finished line L−2; she cannot be past line L−1, the last closed line, so the bits it takes are the same on every schedule (§4.4). Nothing else merges them: a reset discards what it would have discarded, because the filter drops every bit older than it)* **then the HAL-side models' machine-facing steps**, executed at the barrier's step boundary (an instruction, an interrupt entry, or one colour clock while `STOP`ped) against the bus process's state there, as the Reference's exporter executes them: on the boundary that closes a field, the keyboard model's tick and then the pointing model's field hook; **then the input script's events** due under the exporter's own predicate — or, on the board, the live input events the host-facing halves gathered, in the same place, through the same model entry points. Display and sprite fetch are performed by the bus process at their slots against live chip RAM; Denise composes line N from the fetched words and positioned writes the bus process recorded (ADR-0063 D2). Paula's output publishes nothing back.
- **No cross-core wait inside a line.** Every in-line dependency is inside the bus process, on one core, or is the schedule's one pipelined dependency, bus process → Denise. *(v2.0 named one cross-core wait, on a blit's output; v2.1 has none.)*
  *From v2.2, one:* **a `CLXDAT` read waits for Denise** to have finished line L−2 (above), and takes the collision accumulators' lock — a short critical section with no wait inside it — to merge them. No title of the acceptance set, nor *Spooky Town*, reads `CLXDAT` (R0516's counts; R0555 F1); a title that does pays, at each read, a wait of up to Denise's lag, whose board cost is unmeasured. The awaited line is closed, and in the shipped schedule Denise needs nothing from the bus process to finish it, so the wait cannot deadlock; the implementing release proves this as ADR-0080 D9 and D11 proved the waits it replaces. *(v2.1's cores schedule waited, at every step boundary, for the merge and, at every field's end, for every closed line. v2.2 does not require either.)*
- **The sinks see the machine's output later, in its order.** *(v2.2.)* Each sink — display and audio — receives exactly the sequence a machine with Denise one line behind delivers to it, but only once Denise has produced every row that precedes them: an item reaches its sink at the first driver read after Denise has replayed the line that closed the item's step and the field ends held ahead of it have been read, so at most the record queue's depth plus the reads of the field ends held ahead of it (at most two on the acceptance set; the implementing ADR derives it). A sink that paces the machine (the board's audio controller, presentation) sees a delay, never a different sequence. *(The order between the two sinks, and a driver's grouping of field ends, are the v2.1 machine's except in one construct the implementing ADR bounds and declares, unreachable on the acceptance set.)*
- **No per-line CPU budget.** The 68000's cycles are the MC68000's own and its chip accesses are granted slot by slot inside the bus process (§18.3, §20.3); nothing is estimated and no debt exists; a line boundary is invisible to the 68000, as on the hardware. *(v2.0's two-dimensional per-line budget — line time and chip-bus opportunities — and its deterministic debt are withdrawn in v2.1.)*

Higher-level hardware events — a frame, a VBLANK interrupt, a Copper strobe — are derived from this model as before.

---

## 17.4 Hardware Event Model

Aminds models the Amiga as an event-driven hardware system.

Hardware events include interactions between:

- CPU execution;
- bus access;
- DMA activity;
- custom chipset operations;
- interrupts;
- peripheral events.

The sequence and ordering of hardware events define machine behavior.

---

## 17.5 Event Ordering Principle

When multiple hardware events occur, their ordering must be explicitly modeled.

The architecture must not rely on:

- thread scheduling;
- compiler behavior;
- execution timing accidents;
- host operating system behavior.

Event priority and synchronization rules must be documented.

From v2.1: inside the bus process, ordering is the colour clock and, within one clock, the Frozen Reference's engine order followed by the 68000's grant (`am_chipset_tick`, then the grant); across processes, ordering is the barrier and its merge (§17.3) *(from v2.2, and the `CLXDAT` read's merge for collisions)*. The prohibitions above bind harder than before — with processes on separate cores, an ordering that depended on thread scheduling would be the first thing to break.

---

## 17.6 Accuracy Classification Model

Aminds must classify timing requirements according to historical importance.

Possible accuracy levels:

- cycle accuracy;
- event accuracy;
- functional accuracy.

The selected accuracy level must be justified by:

- historical behavior;
- compatibility requirements;
- engineering constraints.

**v2.1 selects scanline accuracy for execution across processes and cycle accuracy inside the bus process** (the 68000, the Copper, the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the serial port, the CIAs — exactly the Frozen Reference's loop). Justification: the acceptance set's behaviour is beam-synchronised through the Copper and the 68000's own beam reads, which stay exact; the Frozen Reference exists as the measure; and the cycle-exact interleaving of CPU and DMA is serial by nature (R0485–R0499) and stays in one process, while everything outside it — Denise, audio output, presentation — is freed by the barrier. **What is given up, and disclosed here in full:** Denise's collision state reaches the 68000 **late by up to one line and a step**: a collision produced at colour clock c of line N enters `CLXDAT` at barrier N+1, the first step boundary at or after line N+1's last clock; a CPU read in the window from c to that barrier does not return those bits (the Reference's does) and clears what it returned; the bits survive to the first read after the barrier, which returns them (the Reference's would not, unless they recur); every read with no window between it and the previous read returns the Reference's value, and Erratum E1's partial clear is exact here because no bit enters `CLXDAT` between a read and the barrier *(from v2.2: **late by the window from its colour clock to the end of the next line** — a collision produced at colour clock c of line N is merged by the first `CLXDAT` read made at or after line N+1's last clock, so a read in the window from c to that clock does not return those bits and the first read after it does; under v2.1 the window ended at the first step boundary after that clock, so a read inside a step that crossed it returns the bits earlier under v2.2. Erratum E1's partial clear is exact under v2.2 because bits enter `CLXDAT` only in the read itself, before the value is returned)* — no title of the acceptance set reads `CLXDAT` (`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`); Paula's samples are synthesised one line behind the bus process, which changes no sample and nothing the 68000 can observe; *from v2.2 the machine's rows and samples reach the sinks later than the bus process produced their inputs, by a bounded amount, in the same order (§17.3), which changes no row, no sample and nothing the 68000 can observe;* input is applied at the first step boundary at or after the line's start — the point the Reference's exporter uses — in both machines (§17.8). Nothing else: the 68000's cycle position, the Copper, the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the serial port, the CIAs and the beam are the Reference's. *(v2.0's list — estimated CPU positions, a per-line budget with debt, line-start nasty sharing, a blit starting at the barrier, an estimated completion, Paula's and the Copper's one-line blindness to the CPU's writes — is withdrawn with the mechanisms that produced it; see the v2.1 revision entry.)* Each disclosed item is bounded by the Oracle (§17.8), which under v2.1 compares exactly; **the beam, the fixed display and audio DMA, the Copper, the Blitter and the 68000 stay exact.**

---

## 17.7 Real-Time Execution Boundary

Real-time execution requirements are part of historical fidelity.

Requirements include:

- 50Hz/60Hz display timing;
- DMA scheduling — from v2.1, the Reference's per-slot arbitration inside the bus process (§18.3);
- Copper execution timing;
- input responsiveness.

Real-time behavior is not treated as optional optimization. It is part of recreating the machine.

---

## 17.8 The Perceptual Oracle

Correctness under v2.x is measured, not argued. The **Perceptual Oracle** compares the machine's output with the Frozen Reference's (§2.3.1) for the same ROM, disk image and input sequence:

- **Frames**, at VBLANK, paired **at the index offset by the drift measured at that point in the stage** — the drift itself bounded by Progress, below — so that a bounded drift does not misalign every frame after it: every row must match the Reference's row **exactly**, **except** rows within one line of an event the machine's own trace positions by *estimate* — a CPU write, a blit's completion — where a difference is admitted **only if displacing that event within its stated error bound explains the difference**, with a **per-frame cap** on such rows that the Oracle's release derives from §17.3's error model. This is the translation of Francesco's "±1 scanline" into a criterion that accepts what §17.3 produces — local, event-bound displacement — and rejects what nothing in the design can produce, such as a whole frame shifted; a whole-frame offset with no horizontal tolerance, which revision 2 wrote, accepted the latter and rejected the former. **Francesco ratified this translation on 2026-09-29.**
- **Audio**: the DMA sample stream compared **exactly** (under v2.1 the audio DMA engine is a member of the bus process, so there is no latency to allow for; the one-line rule v2.0 stated is kept defined for a machine that reintroduces one); under v2.1 the output stream too is compared exactly, sample by sample (R0514 Rule 1 applied to the output stream, per O-AUDIO-DMA), and the spectral rule stays defined; where a machine admits a latency, the output stream is compared **spectrally** over windows of one field (20 ms) within a decibel tolerance the Oracle's release derives from a stated basis — the Reference's *board* run-to-run resampling variation, which is measured and non-zero, or a stated psychoacoustic floor — and documents.
- **Progress**: per stage, the software reaches each stage of a frame-locked title within a drift **bounded relative to the stage's length**, derived from §17.3's error model — **zero under v2.1**, whose §17.3 states no estimate; for a title that is not frame-locked — Workbench — Progress is **stage reachability plus identity of quiescent frames** (written in v2.0 because a per-line CPU estimate could not hold a boot of thousands of frames to one; at ε = 0 Workbench's anchors are held to drift 0 as well, and the quiescent rule is an extra check). Frame pairing for the frame rule above uses these stage anchors.
- **Input** is recorded and replayed **at scanline granularity, applied at the first step boundary at or after the named line's start** — the point the Reference's exporter already uses — in both machines; on the board, live input is recorded at that same grain so that the host run the board's hash stream is compared with can replay it; without a stated grain "the same input sequence" is undefined across them.

The Oracle is validated the only way an oracle can be: against deliberately broken builds it must fail — a shifted palette, a dropped line, a detuned channel, a stage reached a frame early. Because the machine is deterministic at the scanline (§4.4), one run suffices for a verdict, and running twice tests the determinism itself. It runs on the host against the Reference's golden output. **On the board** the comparison is **against the scanline machine's own host run** — the same build, the same published state — through a per-field hash stream over the UART, at a stated cost; floating-point stays out of the published state unless a release proves its result identical on host and board. When the Oracle rejects an output that a human judges faithful, the Oracle is not overruled by argument: either its derivation is corrected through a release, or the approximation is.

The Oracle is the regression suite of the scanline machine. No release ships against the acceptance set without it. **Under v2.1 the machine's stated error bound is zero** (no estimated position exists, §17.3): rows exact, audio exact, progress exact. The tolerance rules above stay defined — they are what a future release that reintroduces an estimate must derive its bound under — and the Oracle's validation against broken builds stands as the proof that it can fail.

---

# 18. Memory and Bus Architecture Principles

## 18.1 Memory Is Hardware

Memory is not only an address space.

Memory behavior includes:

- address mapping;
- access rules;
- timing;
- hardware visibility;
- contention behavior.

The memory subsystem must reproduce the characteristics that software historically observed.

---

## 18.2 Bus Architecture Model

Aminds must represent the communication model between:

- CPU;
- Chip RAM;
- custom chipset;
- DMA controllers;
- peripheral devices.

The bus model defines:

- ownership;
- arbitration;
- access priority;
- contention behavior.

---

## 18.3 Agnus Bus Arbitration and DMA Slot Model

Chip RAM access must respect historical Agnus arbitration behavior.

The architecture must model:

- DMA slot allocation;
- CPU bus availability;
- chipset priority;
- Blitter and Copper interaction;
- display and audio DMA requirements.

From v2.1 the arbitration is modelled **per slot inside the bus process, exactly as the Frozen Reference models it**: R0395's frozen slot grid, ADR-0015 D4 as amended by R0506 (the 68000 takes the first open slot of either parity), ADR-0026's bitplane cells and ADR-0028's sprite positions, ADR-0036's per-word Blitter template and node012B's nasty rule (three colour clocks of an unsatisfied 68000, one released — ADR-0036 D7-A2.1), the Copper's even-slot fetches, the audio and disk engines' per-slot transfer conditions — colour clock by colour clock, with the 68000's demand the real one because the 68000 is in the same process. The slot counts and their interleaving are historical. *(v2.0 modelled the arbitration as a per-line budget with the Blitter–CPU share computed from line-start state; six blind Gate 2 reviews found no such rule with a sound error bound, and v2.1 withdraws the budget.)* What the barrier changes is not the arbitration but who consumes its results — Denise, Paula's output, the HAL-side models' host-facing halves — and when: at the line.

The slot allocation is determined deterministically according to:

- chipset configuration;
- DMA enable state;
- machine profile.

The objective is reproducing historical hardware behavior at the granularity §17.6 selects.

---

## 18.4 Memory Map Definition

Every machine profile must define:

- address space;
- memory regions;
- ownership;
- access permissions;
- hardware interaction.

The memory model must represent the original machine architecture.

---

## 18.5 Memory Access Authority

Every memory access must follow the rules of the recreated hardware.

Software convenience must never override hardware behavior.

---

# 19. Custom Chipset Architecture

## 19.1 Custom Hardware as a Unified System

The Amiga custom chipset is not considered a collection of independent peripherals.

Aminds models the custom chipset as an integrated hardware subsystem.

The architecture must preserve the relationship between:

- Agnus;
- Denise;
- Paula;
- DMA mechanisms;
- Copper;
- Blitter;
- display generation;
- audio generation.

The behavior of each component emerges from their interaction — from v2.1, an interaction expressed at every colour clock inside the bus process and at the scanline barrier across processes (§17.3). The chipset remains one subsystem in what it *is*; in how it *executes* it is the bus process plus Denise and Paula's output.

---

## 19.2 Agnus Architecture Model

Agnus represents the central coordination element of the Amiga chipset.

Aminds must model Agnus responsibilities including:

- DMA arbitration;
- memory access scheduling;
- Copper execution support;
- Blitter coordination;
- chipset timing generation.

Agnus behavior must be derived from:

- documented hardware behavior;
- validated observations;
- the scanline execution rules of §17.3 and the per-slot arbitration of §18.3 inside the bus process.

---

## 19.3 Denise Architecture Model

Denise represents the video generation logic of the original Amiga.

The architecture must model:

- bitplane processing;
- sprite generation;
- display timing;
- graphics pipeline behavior;
- video register effects.

Video output must originate from the recreated Denise behavior. The display pipeline must not directly generate images from application-level information.

---

## 19.4 Paula Architecture Model

Paula represents the Amiga audio and peripheral controller subsystem.

The architecture must model:

- audio channel behavior;
- DMA audio transfer;
- interrupt generation;
- disk-related functionality where applicable;
- peripheral interaction.

Audio output must emerge from Paula hardware behavior.

---

## 19.5 Copper Execution Model

The Copper is considered a hardware processor within the Amiga architecture.

Aminds must model:

- Copper instruction execution;
- synchronization with display timing;
- register modification timing;
- interaction with Agnus arbitration.

The Copper must not be implemented as a high-level graphics script processor. Its behavior must derive from hardware timing.

From v2.0 the Copper's **horizontal position within the line is modelled exactly**: its WAITs are beam positions, its register writes carry their colour-clock position to Denise (§17.3); from v2.1 so does every member of the bus process, the Copper among them. The beam-synchronised effects the acceptance set depends on rest on this, and it is cheap.

---

## 19.6 Blitter Execution Model

The Blitter is considered a hardware acceleration engine with independent timing behavior.

Aminds must model:

- blit operations;
- memory access patterns;
- DMA interaction;
- bus contention;
- operation timing.

Blitter execution must preserve its impact on the machine state.

From v2.1 the Blitter is a **member of the bus process**: a blit starts at the colour clock of its `BLTSIZE` write and proceeds slot by slot under §18.3's arbitration, exactly as in the Frozen Reference; its results are chip-RAM writes at their slots, its busy and zero flags exact (§17.3). *(v2.0's independent Blitter, starting at a barrier and completing at an estimated position, was withdrawn in v2.1.)*

---

# 20. CPU Architecture Principles

## 20.1 CPU as a Hardware Component

The MC68000 processor is modeled as part of the complete Amiga hardware system.

The CPU is not treated as an isolated software interpreter.

Its interaction with:

- memory;
- interrupts;
- DMA;
- bus availability;
- timing;

is part of the machine model.

---

## 20.2 Instruction Accuracy

CPU instruction behavior must preserve:

- opcode semantics;
- register behavior;
- status register effects;
- exception handling;
- addressing modes.

Instruction implementation must be validated against:

- Motorola MC68000 documentation;
- known hardware behavior;
- deterministic test cases.

---

## 20.3 CPU Timing Model

Instruction execution timing is part of the machine behavior.

The CPU subsystem must expose timing information required by:

- bus arbitration;
- DMA scheduling;
- interrupt handling.

From v2.1 instruction execution interleaves with DMA per colour clock inside the bus process, exactly as in the Frozen Reference (ADR-0015's timed bus path, R0425's prefetch model): instruction timing is the MC68000's own and every cycle DMA takes from the 68000 is taken at its slot. There is no per-line budget and no debt; a line boundary is invisible to the 68000. *(v2.0's per-scanline cycle budget and deterministic debt were withdrawn in v2.1.)*

---

## 20.4 CPU and Bus Interaction

The CPU does not own the bus permanently.

Aminds must model:

- CPU bus access;
- DMA stealing;
- chipset priority;
- unavailable bus cycles.

CPU execution must respect the recreated hardware arbitration model — from v2.1, the Frozen Reference's per-slot arbitration (§18.3), kept inside the bus process: DMA stealing, chipset priority and unavailable cycles are individual bus cycles, as on the hardware.

---

# 21. Input, Output and Peripheral Architecture

## 21.1 Physical Interaction Philosophy

Aminds aims to preserve the original computer interaction model.

The user should interact with the virtual machine through devices that resemble the original experience.

Supported physical integrations may include:

- keyboard;
- mouse;
- joystick;
- storage devices;
- external peripherals.

---

## 21.2 Input Latency Model

Input handling is part of the machine experience.

The architecture must consider:

- acquisition latency;
- event timestamping;
- synchronization with machine time;
- deterministic delivery.

Input responsiveness must be evaluated as a historical fidelity requirement.

---

## 21.3 Display Pipeline Architecture

The display pipeline must preserve the relationship between:

- Denise output;
- framebuffer generation;
- display timing;
- physical video output.

The display system must not bypass the recreated video hardware model.

The correct flow is:

Virtual Amiga Video State
↓
Display Representation
↓
Platform Output Layer
↓
Physical Display

---

## 21.4 Audio Pipeline Architecture

Audio output must preserve the relationship between:

- Paula audio generation;
- DMA timing;
- audio buffering;
- physical output.

The audio subsystem must avoid introducing timing behavior that changes the original machine experience.

---

# 22. Storage and Media Architecture

## 22.1 Storage as a Virtual Hardware Device

Storage devices are modeled as part of the Amiga machine environment.

Aminds must distinguish between:

Physical Storage Medium

and

Virtual Amiga Storage Device

The storage abstraction must preserve historical software expectations.

---

## 22.2 Disk Image and Media Representation

Historical media representations must preserve:

- data layout;
- filesystem structure;
- access behavior;
- compatibility requirements.

The objective is not only reading files. The objective is recreating the original storage environment.

---

## 22.3 Physical Storage Integration

Future physical storage integrations may include:

- real floppy interfaces;
- removable media;
- external storage devices.

Physical storage access must remain isolated through proper architectural boundaries.

---

# 23. Debugging, Tracing and Observability Architecture

## 23.1 Observability as an Architectural Requirement

A preservation platform must be understandable.

Aminds requires integrated mechanisms for:

- tracing;
- inspection;
- debugging;
- validation.

Observability is not an optional development convenience. It is part of preserving technical knowledge.

---

## 23.2 Deterministic Tracing

Tracing systems must preserve deterministic execution at the scanline (§4.4); a trace that records the published state at each barrier is complete for regression purposes, and intra-line traces are diagnostic aids whose ordering is not guaranteed across cores.

Tracing must:

- observe machine behavior;
- record relevant events;
- support analysis.

Tracing must not:

- alter execution timing;
- introduce hidden state;
- modify machine behavior.

---

## 23.3 Debugging Boundaries

Debugging tools must remain external to the Virtual Machine model.

The machine must execute identically:

- with debugging enabled;
- without debugging enabled.

Diagnostic capabilities must never become dependencies of the emulation core.

---

# 24. Architecture Evolution Principles

## 24.1 Evolution Through Validated Releases

Architecture evolves through controlled releases.

Architectural changes require:

- documented motivation;
- impact analysis;
- validation strategy;
- release integration.

---

## 24.2 Backward Compatibility of Machine Behavior

Previously validated machine behaviors must not regress without explicit justification.

A new architectural approach must preserve existing validated behavior or explicitly redefine it through a controlled release.

v2.0 is such a redefinition, made through this Manifest revision: the granularity at which validated behaviour is preserved becomes the scanline, measured perceptually against the Frozen Reference (§17.8), and demonstrated on the acceptance set — *State of the Art*, *Capricorn One*, *Workbench 1.3*. The Reference itself is the record of the behaviour previously validated.

---

## 24.3 Architectural Debt Management

Technical debt must be documented and consciously managed.

Undocumented compromises become future risks.

Every known limitation must have:

- explanation;
- impact;
- possible resolution path.

---

# 25. Architecture Non-Goals

## 25.1 Not a General Purpose Emulator

Aminds is not intended to become a universal emulator supporting every possible platform or architecture.

The project focuses exclusively on preserving the Amiga experience.

---

## 25.2 Not a Compatibility Shortcut Layer

Aminds does not achieve compatibility by:

- application-specific patches;
- hidden exceptions;
- undocumented workarounds.

Compatibility must emerge from accurate machine reproduction.

---

## 25.3 Not a Modernized Amiga Replacement

Aminds does not attempt to redesign the Amiga into a modern computer.

The objective is preservation, not reinvention.

Modern improvements are acceptable only when they do not compromise historical behavior.

v2.0 redesigns how the machine is *executed* — independent components, a scanline barrier, every core — not what the machine *is*: what software observes is the Amiga, deterministic at the scanline and exact where §17.6 says it is, and the Frozen Reference keeps the cycle-exact account beside it.

---

## 25.4 Not an Operating System Dependency

Aminds is not designed as an application running on a general-purpose operating system.

The final target is a dedicated hardware platform. The machine experience must remain independent from host operating system assumptions.

---

# 26. Final Architecture Statement

The Aminds architecture is based on a simple principle:

"The original machine defines the architecture."

The target ARM64 platform — Raspberry Pi 4 as the reference implementation — provides the physical foundation. Modern engineering provides the implementation discipline.

The architecture exists to preserve:

- hardware behavior;
- timing;
- software compatibility;
- user experience;
- technical knowledge.

Aminds does not emulate only software. Aminds preserves a computer.

---

# Part V — Release Engineering Framework

# 27. Release Engineering Philosophy

## 27.1 Release Engineering Purpose

Release Engineering defines how Aminds evolves while preserving the principles established in previous parts of this Manifest.

The purpose of Release Engineering is not simply managing software versions.

Its purpose is guaranteeing that every evolution of Aminds remains:

- historically accurate;
- architecturally coherent;
- reproducible;
- validated;
- understandable over time.

A release represents a controlled engineering iteration that transforms approved specifications into preserved machine behavior.

---

## 27.2 Release as an Engineering Artifact

An Aminds release is a complete engineering artifact.

A release is not:

- a collection of commits;
- a temporary development state;
- a feature package;
- an arbitrary software snapshot.

A release represents the complete relationship between:

- engineering objective;
- technical specification;
- architecture;
- implementation;
- validation;
- documentation.

A release becomes meaningful only when all these elements are aligned.

---

## 27.3 Release Engineering Principles

Release Engineering follows the principles established by the Aminds Manifest.

Every release must preserve:

- historical fidelity — from v2.0, perceptual fidelity to the Frozen Reference (§17.8);
- specification-driven development;
- deterministic behavior — at the scanline (§4.4);
- architectural integrity;
- documented knowledge.

No release process may introduce shortcuts that compromise the fundamental values of Aminds.

---

## 27.4 Controlled Evolution Principle

Aminds evolves through incremental and validated engineering iterations.

Uncontrolled expansion is considered a risk.

Each release must define:

- what will be implemented;
- what will not be implemented;
- which architectural areas are affected;
- how success will be measured.

Controlled limitation is preferred over uncontrolled complexity.

---

# 28. Release Lifecycle Model

## 28.1 Release Lifecycle Overview

Every Aminds release follows a defined lifecycle.

The lifecycle transforms an engineering objective into a validated historical artifact.

The lifecycle is:

Release Planning
↓
Specification
↓
Architecture Review
↓
Implementation
↓
Validation
↓
Freeze
↓
Preservation

Each phase has a specific purpose and defined completion criteria.

---

## 28.2 Roadmap Is Direction, Release Is Commitment

The Aminds roadmap defines long-term evolution direction.

A release represents a concrete engineering commitment.

The relationship is:

Roadmap
↓
Release Definition
↓
Specifications
↓
Implementation
↓
Validation
↓
Release Freeze

The roadmap provides strategic direction. The release defines the active technical commitment.

---

## 28.3 Release Planning Phase and Creation Criteria

The Release Planning phase establishes the purpose and boundaries of the release.

The release definition must identify:

- engineering objective;
- expected outcome;
- affected subsystems;
- excluded functionality;
- validation expectations.

A new release must be created when at least one of the following conditions applies:

- a new machine capability is introduced;
- a new hardware subsystem is implemented;
- a validated machine behavior changes;
- new technical specifications are required;
- new acceptance tests are required;
- an architectural decision modifies existing boundaries.

Minor corrections that do not change architectural behavior may be included within an active release only if explicitly approved.

Implementation cannot begin without a clear release objective.

---

## 28.4 Specification Phase

The Specification phase transforms engineering intent into precise technical requirements.

Specifications must define:

- expected behavior;
- constraints;
- interfaces;
- acceptance criteria;
- validation requirements.

Specifications represent the engineering contract of the release.

---

## 28.5 Architecture Review Phase

Before implementation begins, architectural implications must be evaluated.

The review must verify consistency with:

- Aminds architecture principles;
- machine model boundaries;
- scanline determinism and the barrier contract (§4.4, §17.3) — or, for a release correcting the Frozen Reference, v1.3's cycle-level requirements;
- hardware integration strategy.

Architecture decisions must be understood before implementation.

---

## 28.6 Implementation Phase

Implementation transforms approved specifications into source code.

Implementation must remain within:

- release scope;
- architectural boundaries;
- validation requirements.

Unexpected discoveries during implementation must trigger engineering review when they affect assumptions or architecture.

---

## 28.7 Validation Phase

Validation demonstrates that the implementation satisfies:

- specifications;
- architecture;
- historical behavior;
- acceptance criteria.

Validation is not optional. A feature without validation is incomplete.

---

## 28.8 Freeze Phase

A release enters the Frozen state only after successful completion of all required engineering gates.

A frozen release represents:

- validated implementation;
- preserved knowledge;
- stable historical reference.

---

## 28.9 Preservation Phase

After freeze, the release becomes part of Aminds engineering history.

Its purpose is enabling future engineers to understand:

- what changed;
- why it changed;
- how it was validated.

---

# 29. Release Failure and Recovery

## 29.1 Failed Release Handling

A release may be:

- completed;
- postponed;
- cancelled;
- superseded.

A failed release is not deleted. Knowledge generated during the attempt remains part of project history.

---

## 29.2 Deferred Objectives

Incomplete objectives must be documented.

They may become:

- future release objectives;
- rejected approaches;
- architectural lessons.

---

# 30. Release Documentation Framework

## 30.1 Documentation Philosophy

Documentation is a primary engineering artifact of every Aminds release.

Source code alone is insufficient to describe an engineering iteration.

Every release must preserve:

- engineering intent;
- architectural decisions;
- implementation boundaries;
- validation evidence.

Documentation is part of the product.

---

## 30.2 Standard Release Directory Structure

Every release must follow a consistent repository organization.

The standard structure is:

releases/
RXXXX_ShortName/
RXXXX_ShortName.md
specs/
tests/
host/
target/
docs/
src/

Each artifact must have a clearly defined responsibility. Release identifiers follow the RXXXX_ShortName naming convention defined in Part III, Sec. 10.1.

---

## 30.3 Release Definition Document

The Release Definition Document is the entry point of each release.

It defines:

- objective;
- scope;
- exclusions;
- constraints;
- expected behavior;
- completion criteria;
- the machine configuration baseline, as defined in Part III, Sec. 10.2.

It defines the engineering contract of the release: a release is successful only when this contract has been fulfilled and verified through both Host-Side Automated Validation and Bare-Metal Target Validation. Any modification affecting the Release Definition Document requires explicit review and approval.

---

## 30.4 Technical Specifications

Technical specifications define the required behavior of the active release.

They describe:

- functional requirements;
- technical constraints;
- interfaces;
- validation requirements.

Specifications describe the current release only. They do not replace the complete architecture documentation.

---

## 30.5 Acceptance Test Documentation

Acceptance tests are engineering specifications that define how release objectives will be verified during the Validation phase.

Each acceptance test must define:

- objective;
- configuration;
- execution method;
- expected behavior;
- pass criteria.

A requirement without validation criteria is incomplete.

---

## 30.6 Dual-Layer Test Organization

Aminds validation is divided into two complementary execution environments.

### Host-Side Tests

Host-side tests validate isolated components.

Examples:

- CPU execution logic;
- memory subsystem;
- deterministic algorithms;
- state transitions.

### Bare-Metal Target Tests

Target tests execute on physical ARM64 hardware — Raspberry Pi 4 for the reference implementation, and the corresponding board for any other supported platform.

Examples:

- timing behavior;
- display synchronization;
- audio behavior;
- physical peripherals.

Both layers are required for complete validation.

---

## 30.7 Architectural Decision Records

Architectural decisions must be documented through ADRs, as required by Part II, Sec. 7.5.

Each ADR must describe:

- problem;
- alternatives;
- selected solution;
- consequences;
- future implications.

ADRs preserve engineering reasoning.

---

## 30.8 Traceability Model

Every release must maintain traceability between:

Engineering Objective
↓
Specification
↓
Architecture Decision
↓
Implementation
↓
Acceptance Test
↓
Validation Evidence
↓
Frozen Release

Every major capability must have a documented origin.

---

## 30.9 Documentation Consistency

All release documentation must remain consistent.

Changes affecting specifications, architecture or implementation require review of related documentation.

Documentation inconsistency is considered an engineering defect.

---

## 30.10 Release Documentation Completeness

A release is complete only when documentation explains:

- why it exists;
- what it implements;
- how it works;
- how it was validated;
- what limitations remain.

---

## 30.11 Build and Artifact Reproducibility

Aminds releases must preserve all information required to reproduce validated target artifacts, for every ARM64 platform the release targets.

Release documentation must include:

- compiler toolchain identification;
- build environment information;
- target architecture configuration;
- artifact generation process;
- deployment procedure;
- validation environment details.

Build reproducibility is considered part of digital preservation.

---

# 31. Engineering Gates

## 31.1 Engineering Gate Philosophy

Engineering Gates are formal verification points in the Aminds lifecycle.

A Gate confirms that a release satisfies the requirements necessary to proceed.

A Gate is not an administrative milestone. It is an engineering decision point.

---

## 31.2 Gate 0 — Release Planning

Gate 0 verifies that the release objective is:

- justified;
- aligned with Aminds vision;
- appropriately scoped;
- technically achievable.

---

## 31.3 Gate 1 — Specification Approval

Gate 1 verifies that:

- specifications exist;
- requirements are clear;
- validation criteria are defined.

Implementation cannot begin without approved specifications.

---

## 31.4 Gate 2 — Architecture Review

Gate 2 verifies that the proposed implementation respects:

- Aminds architecture;
- machine model boundaries;
- scanline determinism and the barrier contract (§4.4, §17.3) — or, for a release correcting the Frozen Reference, v1.3's cycle-level requirements.

---

## 31.5 Gate 3 — Implementation Readiness

Gate 3 confirms that the release is ready for implementation.

Before entering implementation, the following conditions must exist:

- approved technical specifications;
- completed architecture review;
- defined acceptance tests;
- validated implementation boundaries.

Gate 3 does not approve the final implementation. Gate 3 authorizes the beginning of implementation activities within the approved release scope.

---

## 31.6 Gate 4 — Dual-Layer Validation

Gate 4 verifies that implementation satisfies the validation requirements defined by the Aminds Validation Framework.

The release may proceed only after successful completion of:

- Host-Side Automated Validation;
- Bare-Metal Target Validation;
- Regression Validation;
- Historical Compatibility Validation.

Validation methodology is defined in Chapter 34.

Gate 4 represents the Validation phase defined in the Aminds Development Model.

---

## 31.7 Gate 5 — Release Freeze

Gate 5 freezes the release as part of Aminds history.

Required:

- final implementation;
- specifications;
- ADRs;
- validation evidence;
- acceptance results.

The completion criteria a release must satisfy to pass Gate 5 are defined in Chapter 32, *Definition of Done*.

---

## 31.8 Gate Failure Policy

A failed Gate is a normal engineering outcome.

Possible corrective actions:

- specification refinement;
- architecture revision;
- validation improvement;
- scope reduction.

A rejected release is preferable to an invalid frozen release.

---

## 31.9 Engineering Gate Traceability

Every Gate decision must preserve:

- evaluation;
- reviewers;
- artifacts;
- decision;
- corrective actions.

---

## 31.10 Engineering Integrity Principle

Engineering Gates protect Aminds from uncontrolled evolution.

A release without successful Gates is not considered a preserved engineering milestone.

---

# 32. Definition of Done

## 32.1 Functional Completion

A release is functionally complete when all defined capabilities are implemented according to specifications.

---

## 32.2 Technical Completion

Technical completion requires:

- architectural consistency;
- code quality;
- absence of undocumented behavior;
- compliance with Aminds principles.

---

## 32.3 Validation Completion

Validation completion requires:

- Host-Side Automated Validation;
- Bare-Metal Target Validation where applicable;
- historical behavior verification where required.

---

## 32.4 Documentation Completion

Documentation completion requires:

- updated specifications;
- validation evidence;
- ADRs;
- known limitations.

A release without documentation is incomplete.

---

# 33. Implementation Governance

## 33.1 Implementation Governance Philosophy

Implementation is the translation of approved specifications into validated machine behavior.

Implementation does not define architecture. Implementation follows engineering intent.

---

## 33.2 Implementation Boundaries

Every release defines explicit implementation boundaries.

Developers and AI coding agents must operate within:

- approved scope;
- architectural constraints;
- validation requirements.

---

## 33.3 Out-of-Scope Change Control

Changes outside the approved release scope must not be silently introduced.

Out-of-scope changes must be:

- documented;
- technically justified;
- reviewed;
- assigned to a future release or explicitly approved.

Scope expansion requires explicit authorization.

---

## 33.4 Specification Compliance

Every significant implementation element must trace back to:

- a specification;
- an architectural decision;
- an acceptance test.

---

## 33.5 Controlled Specification Evolution

Specifications may evolve only through controlled review.

A specification change requires:

- documented reason;
- impact analysis;
- validation review.

---

## 33.6 Code Review and Engineering Review

Implementation changes must be reviewed for:

- correctness;
- architecture;
- historical fidelity;
- maintainability.

---

## 33.7 Refactoring Policy

Refactoring is permitted only when it improves:

- clarity;
- correctness;
- maintainability;
- determinism.

Unrelated refactoring must be isolated.

---

## 33.8 Experimental Code Management

Experimental code must remain isolated from validated architecture.

Promotion requires:

- specification;
- review;
- testing;
- validation.

---

## 33.9 Change Impact Analysis

Changes must evaluate impact on:

- CPU model;
- timing;
- memory;
- hardware abstraction;
- validation.

---

## 33.10 Dependency Management

Dependencies must be evaluated for:

- determinism;
- compatibility;
- long-term availability;
- architectural impact.

---

## 33.11 Implementation Completion Criteria

Implementation is complete only when:

- specifications are satisfied;
- validation exists;
- documentation is updated;
- architecture is preserved.

---

# 34. Validation Framework

## 34.1 Validation Philosophy

Validation transforms an implementation into a trusted Aminds engineering artifact.

A feature is not considered complete because:

- the code compiles;
- the system starts;
- a demonstration scenario works.

A feature becomes part of Aminds only when its behavior has been demonstrated to conform with:

- approved specifications;
- architectural principles;
- historical machine behavior;
- acceptance criteria.

Validation is an engineering activity integrated into the entire development lifecycle.

---

## 34.2 Validation Objectives

Every release validation process must verify:

### Functional Correctness

The implementation satisfies the defined technical specifications.

### Architectural Correctness

The implementation respects Aminds architecture boundaries.

### Historical Fidelity

The recreated behavior corresponds to the original machine behavior — from v2.0, as the Perceptual Oracle measures it against the Frozen Reference (§17.8).

### Deterministic Execution

The same:

- machine profile;
- software environment;
- configuration;
- input sequence;

must produce reproducible behavior.

### Long-Term Maintainability

The implementation remains understandable and evolvable.

---

## 34.3 Dual-Layer Validation Strategy

Aminds validation requires two complementary execution environments.

Both layers are mandatory.

The validation model is:

Host-Side Validation
+
Bare-Metal Target Validation
↓
Validated Aminds Behavior

Host-side validation provides development efficiency. Bare-metal validation provides physical machine verification, on the reference platform and on any other ARM64 platform the release targets. Neither layer can replace the other.

---

## 34.4 Host-Side Automated Validation

Host-side validation executes on development environments.

Its purpose is rapid verification of isolated components.

Typical validation areas include:

- MC68000 instruction execution;
- register behavior;
- memory mapping;
- address decoding;
- deterministic subsystem logic;
- state transitions;
- from v2.0, the Perceptual Oracle against the Frozen Reference (§17.8).

Host-side tests must be:

- automated;
- repeatable;
- deterministic — at the scanline (§4.4).

---

## 34.5 Bare-Metal Target Validation

Bare-metal validation executes directly on physical ARM64 hardware — Raspberry Pi 4 for the reference implementation.

Its purpose is validating real execution behavior.

Validation areas include:

- hardware initialization;
- real-time execution;
- display timing;
- framebuffer behavior;
- audio timing;
- input latency;
- physical peripheral interaction.

The target hardware is part of the preservation objective.

---

## 34.6 Timing Validation

Timing behavior is a fundamental component of historical fidelity.

Correct output produced with historically incorrect timing is not considered valid — at the granularity §17.6 selects. From v2.1, timing within a scanline is the Frozen Reference's inside the bus process, and what crosses processes is exact at the barrier (§17.3); the Oracle (§17.8) compares exactly and its tolerance is unused. Validation is through the Oracle, against the Reference's golden output, not by argument.

Timing validation must consider:

- master clock progression;
- scanline execution and the barrier (v2.0; CCK execution in the Frozen Reference);
- the per-slot arbitration inside the bus process (v2.1 — the Frozen Reference's own cycle accounting, kept);
- DMA arbitration;
- Copper timing;
- Blitter timing;
- frame synchronization.

Timing errors represent machine behavior errors.

---

## 34.7 Historical Compatibility Validation

Compatibility must emerge from accurate machine reconstruction.

Validation must consider:

- machine configuration;
- ROM environment;
- memory layout;
- chipset behavior;
- peripheral assumptions.

Application-specific workarounds must not replace correct hardware modeling.

---

## 34.8 Regression Validation

Every release must preserve previously validated behavior unless intentional evolution has been approved.

Regression validation protects:

- CPU behavior;
- timing behavior;
- memory behavior;
- chipset behavior;
- peripheral behavior.

Previously validated behavior represents accumulated preservation knowledge.

---

## 34.9 Validation Evidence Package

Every frozen release must contain validation evidence.

The package includes:

- executed tests;
- results;
- reports;
- known limitations;
- compatibility information.

Validation evidence transforms a release from a code snapshot into an engineering milestone.

---

## 34.10 Validation Integrity Principle

Validation does not prove only that software works.

Validation proves that the recreated machine behaves according to Aminds engineering intent.

---

# 35. AI Engineering Workflow

## 35.1 AI Engineering Philosophy

Aminds supports collaboration between human engineers and AI coding agents.

AI coding agents are engineering collaborators operating within defined constraints.

They are not:

- autonomous architects;
- unrestricted code generators;
- replacements for engineering judgment.

AI assists the engineering process. Human responsibility remains authoritative.

---

## 35.2 AI Release Context

Every AI coding activity must operate inside an explicit release context.

The context priority is:

1. Aminds Development Manifest;
2. frozen architecture principles;
3. active Release Definition Document;
4. Technical Specifications;
5. Acceptance Tests;
6. Architectural Decision Records.

The active release context defines the permitted scope of work. This is the canonical, complete context-loading hierarchy for AI agents; the release-level authority hierarchy it extends is defined in Part III, Sec. 11.1.

---

## 35.3 Specification-First AI Operation

Before modifying code, an AI agent must understand:

- the required behavior;
- the specification reference;
- the responsible architecture layer;
- the validation method.

The correct workflow is:

Understand
↓
Analyze
↓
Propose
↓
Implement
↓
Validate
↓
Document

Code generation without engineering understanding is prohibited.

---

## 35.4 AI Working Boundaries

AI agents must not independently modify:

- core architecture;
- hardware abstraction boundaries;
- repository organization;
- frozen specifications;
- engineering philosophy.

Architectural changes require explicit human approval.

---

## 35.5 AI and Historical Knowledge Discipline

AI agents must not invent:

- hardware behavior;
- undocumented compatibility rules;
- historical assumptions;
- technical specifications.

When information is uncertain:

- uncertainty must be identified;
- authoritative sources must be consulted;
- assumptions must not become architecture.

---

## 35.6 AI Implementation Process

AI contributions follow the same engineering process required from human developers.

The process is:

Specification Analysis
↓
Implementation Proposal
↓
Code Modification
↓
Automated Validation
↓
Target Validation
↓
Documentation Update

---

## 35.7 AI Change Transparency

Significant AI-generated changes must explain:

- modified components;
- reason for change;
- specification reference;
- expected impact;
- validation performed.

The objective is preserving engineering understanding.

---

## 35.8 AI Session Continuity

Long-term development continuity must rely on project artifacts.

Authoritative sources are:

- Manifest;
- Release Documents;
- Specifications;
- ADRs;
- Validation Evidence.

The project must never depend on undocumented conversational memory.

---

## 35.9 AI Review and Approval Model

AI-generated contributions require the same review process as human contributions.

Review criteria include:

- specification compliance;
- architecture compliance;
- validation completeness;
- maintainability;
- historical fidelity.

---

## 35.10 AI Engineering Multiplier Principle

The value of AI is not measured by generated code volume.

The value of AI is measured by its ability to improve:

- engineering quality;
- documentation;
- analysis;
- validation;
- development efficiency.

AI serves the engineering process.

---

# 36. Release Preservation

## 36.1 Frozen Release Principle

A frozen release represents a permanent historical state of Aminds.

A frozen release contains:

- validated implementation;
- approved specifications;
- acceptance tests;
- architectural decisions;
- validation evidence;
- documented limitations.

A release becomes historical only after successful completion of all mandatory engineering gates.

---

## 36.2 Release Baseline and Immutability

Every frozen release establishes a validated engineering baseline, representing:

- validated machine behavior;
- known implementation state;
- documented architecture;
- accepted limitations;
- validation evidence.

Future releases must preserve previous validated baselines unless intentional architectural evolution is approved. Breaking a validated baseline requires documentation of reason, expected impact, migration strategy and validation approach.

Frozen releases must remain immutable. The following artifacts must not be modified:

- Release Definition Document;
- Technical Specifications;
- Acceptance Tests;
- Validation Evidence;
- source state associated with the release;
- ADRs.

Any correction or evolution must occur through a new release.

---

## 36.3 Historical Release Record

Every frozen release must preserve enough information to answer:

- What changed?
- Why was it changed?
- How was it implemented?
- How was it validated?
- What limitations remained?

---

## 36.4 Repository Evolution Model

The Aminds repository evolves through accumulated validated releases.

Each release contributes:

- new capabilities;
- validated machine behaviors;
- engineering knowledge.

Evolution must remain traceable.

---

## 36.5 Release Knowledge Package

Each frozen release must contain:

- Release Definition Document;
- Technical Specifications;
- source implementation;
- Acceptance Tests;
- validation reports;
- ADRs;
- limitations;
- compatibility information.

---

## 36.6 Long-Term Traceability

Aminds must preserve the relationship between:

Historical Objective
↓
Release
↓
Specification
↓
Implementation
↓
Validation Evidence
↓
Current Architecture

---

## 36.7 Preservation of Failed Attempts

Significant rejected approaches may be preserved through:

- ADRs;
- experimental documentation;
- engineering notes.

The objective is preserving engineering reasoning.

---

## 36.8 Release Archive Integrity

A release archive must preserve:

- source state;
- build information;
- configuration;
- dependencies;
- validation results.

Reproducibility is a fundamental preservation requirement.

---

## 36.9 Knowledge Transfer Principle

Aminds must remain understandable beyond the original contributors.

Future engineers must not depend on undocumented human memory.

---

## 36.10 Preservation Over Time

Aminds must continuously protect:

- historical machine behavior;
- architectural intent;
- engineering knowledge;
- reproducibility.

---

## 36.11 Release Preservation Principle

Aminds does not preserve arbitrary software versions.

Aminds preserves validated steps in the reconstruction of the Amiga computer.

---

# 37. Final Engineering Statement

## 37.1 The Meaning of an Aminds Release

An Aminds release represents a verified step in reconstructing a historical computer system.

It represents the complete engineering chain:

- understanding;
- specification;
- architecture;
- implementation;
- validation;
- preservation.

---

## 37.2 Engineering Discipline as Preservation

Engineering discipline exists to protect:

- authenticity;
- understandability;
- sustainability.

It is not bureaucracy. It is the mechanism that preserves the machine experience.

---

## 37.3 The Relationship Between Past and Future

Aminds combines modern engineering tools with historical preservation objectives.

Modern technology is the means. Historical authenticity is the objective.

---

## 37.4 The Complete Aminds Engineering Model

The complete Aminds engineering philosophy can be summarized as:

- **Vision:** Recreate the Amiga computer experience as a living virtual machine.
- **Values:** Preserve historical fidelity through disciplined engineering principles.
- **Development Model:** Transform engineering intent into validated implementation through specification-driven development.
- **Architecture:** Build a deterministic virtual Amiga platform on the ARM64 bare-metal platform family — Raspberry Pi 4 as the reference implementation — with clear separation between machine model and hardware platform, ported across boards through a Hardware Abstraction Layer.
- **Release Engineering:** Evolve the project through controlled, documented and immutable engineering iterations.

---

## 37.5 The Final Principle

The ultimate objective of Aminds is not simply running old software.

The objective is preserving the relationship between:

- hardware;
- operating system;
- software;
- peripherals;
- user interaction;
- engineering knowledge.

---

## 37.6 Final Manifest Statement

Aminds shall always evolve according to the following principle:

> Build the machine before the software, understand before implementing, specify before coding, validate before releasing, and preserve every step of the journey.

Every release is a commitment to historical accuracy. Every architectural decision is a commitment to future understanding. Every line of code contributes to preserving the Amiga computer for future generations.

Aminds does not recreate the past by imitation. Aminds preserves the past through engineering.

---

# Appendix A — Glossary

- **ADR (Architectural Decision Record):** the documented record of an architectural decision — problem, alternatives, chosen solution, consequences, future implications.
- **ARM64:** the 64-bit ARM processor architecture used by the Aminds bare-metal platform family, including the reference Raspberry Pi 4 implementation.
- **CCK (Colour Clock):** the Amiga's fundamental hardware timing unit; from v2.1 the unit of horizontal position and of the bus process's internal interleaving; the scanline is the unit of execution across processes (§17.2).
- **DMA (Direct Memory Access):** hardware-mediated memory access used by the Amiga chipset (Agnus, Copper, Blitter, audio/video DMA) without CPU intervention.
- **ECS (Enhanced Chip Set):** the second generation of Amiga custom chipset, succeeding OCS.
- **HAL (Hardware Abstraction Layer):** the Aminds layer that exposes physical-platform resources (display, audio, input, timers, storage, peripherals) to the emulation core, and is the mechanism enabling portability across ARM64 boards.
- **MC68000:** the Motorola CPU used in the Amiga 500 and modeled as a hardware component of the Virtual Amiga Machine.
- **OCS (Original Chip Set):** the first generation of Amiga custom chipset, used by the Amiga 500 reference machine profile.
- **POSIX:** the portable operating system interface standard that Aminds' bare-metal target explicitly does not depend on.
- **HAL-side models:** from v2.1, the keyboard model, the pointing model, the serial line's far end and disk-image I/O. Their machine-facing steps execute at the barrier against the bus process's state; their host-facing halves are line-granular processes (§17.3).
- **Bus process:** from v2.1, the one process that executes the 68000, the Copper, the Blitter, Agnus's slot arbitration, the audio and disk DMA engines, the drive, the serial port and the CIAs colour clock by colour clock inside a line, exactly as the Frozen Reference's bus loop does, and publishes its results at the barrier (§17.3).
- **Scanline Barrier:** the synchronisation point at the end of every scanline at which all components publish their state and from which the next line starts (§17.3); from v2.0 the synchronisation point between lines; inside a line only the schedule's named dependencies exist (§17.3); *from v2.2 Denise publishes her collision results to the `CLXDAT` read, not to the barrier.*
- **Frozen Reference:** the cycle-exact Aminds, named by commit once every open release is dispositioned and the acceptance set runs on it, kept buildable as its own tree and changed only by a Reference-correcting release (§2.3.1, §2.3.2).
- **Perceptual Oracle:** the instrument that compares the machine's frames and audio with the Frozen Reference's — rows exact except beside estimated-position events (none under v2.1), audio within a stated spectral tolerance (exact under v2.1), progress per stage (§17.8).
- **Acceptance Set:** the software on which v2.0's correctness is demonstrated — *State of the Art*, *Capricorn One*, *Workbench 1.3* (§24.2).
- **ROM (Read-Only Memory):** here referring to the Amiga Kickstart ROM, part of a machine profile's software environment.

---
