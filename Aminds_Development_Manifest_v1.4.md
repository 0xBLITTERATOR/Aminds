# Aminds Development Manifest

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

## Guiding Principles for Human Developers and AI Coding Agents

Version: 1.4
Status: Living Document (v1.4 PROPOSED 2026-09-29, awaiting Francesco's ratification)

### Revision History

- **v1.0** — Initial Manifest.
- **v1.1** — Closed the chapter-numbering gap in the original draft; consolidated the release-engineering content previously duplicated between Part III and Part V into a single authoritative treatment; generalized the target platform from an exclusive Raspberry Pi 5 focus to the ARM64 bare-metal platform family, with Raspberry Pi 5 as the reference implementation, ported through a Hardware Abstraction Layer; added a Glossary; clarified Manifest revision governance and the status of project licensing.
- **v1.2** — Changed the reference ARM64 bare-metal platform from Raspberry Pi 5 to Raspberry Pi 4 Model B (Cortex-A72), per ADR-0002: Raspberry Pi 5's I/O sits behind a PCIe-attached southbridge (RP1) rather than being directly memory-mapped, making a first bare-metal bring-up disproportionately difficult for this project's team, and no Raspberry Pi 5 hardware was yet owned. Raspberry Pi 4 has a complete official peripherals datasheet and a mature bare-metal tutorial ecosystem. Raspberry Pi 5 remains in scope as the leading future candidate for the ARM64 platform portability objective (Sec. 13.6), once the HAL boundary has been proven on the new reference platform.
- **v1.3** — Renamed the project from "AMinds" to "Aminds" throughout the document. Editorial change only; no principle, architecture, or process defined by the Manifest is affected.
- **v1.4** — **PROPOSED 2026-09-29 on Francesco's instruction; a change to fundamental principles, requiring his deliberate ratification.** Introduces **editions** (§2.9) and a second edition of Aminds, **Aminds Fast**, governed by a new **Part VI**. Aminds Fast abandons determinism absolutely and pursues performance as its sole objective, to answer one bounded question: how fast can an Amiga 500 emulation run on the reference ARM64 platform when every hardware resource — all cores, each core's FPU and SIMD unit, the GPU — is used without restraint (the FPU added on Francesco's instruction the same day: *"Includi anche la FPU"*). The Reference Edition — everything this Manifest defined before v1.4 — is unchanged in substance: its identity, values, architecture and process stand as written, and Part VI states precisely which of them Fast inherits and which it sets aside. Motivation: Francesco's question. The Deterministic Temporal Parallelism research track (R0485–R0494, R0499, closed 2026-09-24) **proved two multicore candidates exact** and refused them on **economics never measured** and on **historical per-clock coupling** — its own words: *"Exactness, so conditioned, is not the obstacle. Economics is."* Fast does not remove those obstacles; it inherits them. What it buys is stated precisely in §38.3 — a place to build the exact workers the research designed, release from the constitutional bars, presentation latency as fluidity, and no single-core ordering — and **not** a looser join: Fast's workers owe the same Amiga-time exactness R0494's invariants already required. The track's map of the machine is Fast's design basis. Carve-out notes are added at §1.6.1, §4.3, §4.4, §4.5, §4.5.1, §7.3, §7.6, §13.1 and §13.5, all pointing at §39.6; Appendix A gains four terms.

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

- historical accuracy;
- architectural quality;
- reproducibility;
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

> *Editions (§2.9): the objective "preserve deterministic machine behaviour" above is the Reference Edition's. Part VI §39.6 gives the Performance Edition's reading of every clause of Parts I–V.*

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

The license under which Aminds' own source code and documentation are distributed is a governance decision reserved for the project maintainer(s), and will be recorded here once defined. This is independent from the legal boundary described above: regardless of the license eventually chosen for Aminds, the project will not distribute copyrighted Amiga system software.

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

---

## 2.9 Editions

Aminds exists in **two editions**, built by one project, in one repository, on one platform layer.

**The Reference Edition — "Aminds".** Everything this Manifest defines: the deterministic, historically faithful reconstruction of the Amiga 500, whose identity is §2.8 and whose values are Part II. Where this Manifest says *Aminds* without qualification, it means the Reference Edition.

**The Performance Edition — "Aminds Fast".** A second edition that **abandons determinism absolutely** and pursues **performance as its sole objective**. It exists to answer one question: *how fast can an Amiga 500 emulation run on the reference ARM64 platform when every hardware resource is used without restraint?* Its specification is the Reference Edition itself. It is governed by **Part VI**, which states which principles of this Manifest it inherits and which it sets aside.

The two editions share the platform layer and the release process. They do not share machine code: Fast's machine model is a separate tree that begins as a copy of the Reference and diverges freely (§40.1). The Reference Edition never depends on Fast; Fast may be discontinued without touching it (§41.5).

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

> *Editions (§2.9): for Aminds Fast the Reference Edition is the specification for machine semantics (§39.3); the host platform's ground truth binds it fully. Part VI §39.6 gives the Performance Edition's reading of every clause of Parts I–V.*

Software compatibility must emerge from:

- accurate hardware modeling;
- correct timing behavior;
- coherent machine configuration;
- historically valid software environments.

The correct question is not:

"How do we make this application work?"

The correct question is:

"What behavior of the original machine allowed this application to work?"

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

Aminds must prioritize deterministic behavior.

Given the same:

- machine profile;
- system software;
- configuration;
- input sequence;

the virtual machine should produce reproducible behavior.

Determinism is essential for:

- debugging;
- regression testing;
- architectural validation;
- AI-assisted development.

Non-deterministic behavior must be considered an engineering concern and investigated.

> *Editions (§2.9): this section binds the Reference Edition only. Aminds Fast abandons determinism absolutely (§39.1); in Fast, runs that differ are not a defect. See Part VI, and §39.6 for the reading of every clause.*

---

## 4.5 Correctness Before Optimization

Performance optimization must never compromise machine correctness.

The priority order is:

1. correct behavior;
2. architectural clarity;
3. reproducibility;
4. maintainability;
5. performance optimization.

Premature micro-optimization is considered a risk when it introduces complexity before correctness has been demonstrated.

> *Editions (§2.9): in Aminds Fast the order is §39.2's — observable correctness is a gate and performance is the objective; reproducibility is absent from the list. See Part VI, and §39.6 for the reading of every clause.*

---

### 4.5.1 Real-Time Execution Boundary

Achieving hard real-time execution requirements is not considered optional performance optimization.

Requirements such as:

- 50Hz/60Hz frame pacing;
- DMA slot timing;
- Copper execution timing;
- input latency constraints;

are classified as requirements of Historical Fidelity.

Real-time execution behavior is part of reproducing the original machine.

> *Editions (§2.9): for Aminds Fast real time is the floor, not the goal — its figure of merit is capacity above real time (§39.4). See Part VI, and §39.6 for the reading of every clause.*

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

When multiple engineering solutions exist, decisions must follow this strict priority order:

1. Historical Fidelity
2. Architectural Correctness
3. Maintainability
4. Reproducibility
5. Performance
6. Development Convenience

Development convenience is never the deciding factor.

> *Editions (§2.9): Aminds Fast decides by §39.2's order, in which Historical Fidelity is replaced by observable correctness against the Reference Edition and Reproducibility does not appear. See Part VI, and §39.6 for the reading of every clause.*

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

> *Editions (§2.9): Aminds Fast is not an experiment inside the Reference Edition — it is a separate tree (§40.1), which is how this section is honoured rather than waived. See Part VI, and §39.6 for the reading of every clause.*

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

> *Editions (§2.9): the fourth objective above — deterministic execution — is the Reference Edition's. Aminds Fast runs on the same bare-metal platform for the first three and for unrestrained access to every core and the GPU (§40.3). See Part VI, and §39.6 for the reading of every clause.*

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

Aminds may leverage the target ARM64 platform's multi-core capabilities while preserving deterministic machine execution.

Multi-core utilization must never compromise:

- machine timing;
- event ordering;
- reproducibility;
- hardware fidelity.

Parallel execution is allowed only when architectural boundaries guarantee deterministic behavior.

> *Editions (§2.9): this constraint binds the Reference Edition. Aminds Fast is released from it entirely (§40.3); the responsibility groups below remain a starting point it may depart from. See Part VI, and §39.6 for the reading of every clause.*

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

Communication between emulated hardware components must preserve deterministic behavior.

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

Aminds uses the Amiga Color Clock (CCK) as the fundamental timing reference for machine execution.

System time is derived from the historical Amiga timing model.

The emulation engine advances through discrete timing units based on CCK events.

The target ARM64 processor clock — the Cortex-A72 clock on the reference Raspberry Pi 4 implementation — is used only to execute machine state transitions within available real-time deadlines.

The host processor clock does not define Amiga time. The Amiga timing model defines execution.

---

## 17.3 CCK Execution Principle

The CCK timing model provides the reference for:

- CPU synchronization;
- DMA scheduling;
- display events;
- audio events;
- chipset operations.

A CCK event represents a fundamental machine timing transition. Higher-level hardware events must be derived from this timing model.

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

---

## 17.7 Real-Time Execution Boundary

Real-time execution requirements are part of historical fidelity.

Requirements include:

- 50Hz/60Hz display timing;
- DMA slot scheduling;
- Copper execution timing;
- input responsiveness.

Real-time behavior is not treated as optional optimization. It is part of recreating the machine.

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

Bus contention must be calculated deterministically according to:

- chipset configuration;
- DMA enable state;
- machine profile.

The objective is reproducing historical hardware behavior.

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

The behavior of each component emerges from their interaction.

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
- deterministic execution rules.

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

Instruction execution must not advance independently from the global machine timing model.

---

## 20.4 CPU and Bus Interaction

The CPU does not own the bus permanently.

Aminds must model:

- CPU bus access;
- DMA stealing;
- chipset priority;
- unavailable bus cycles.

CPU execution must respect the recreated hardware arbitration model.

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

Tracing systems must preserve deterministic execution.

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

- historical fidelity;
- specification-driven development;
- deterministic behavior;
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
- deterministic execution requirements;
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
- deterministic execution requirements.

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

The recreated behavior corresponds to the original machine behavior.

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
- state transitions.

Host-side tests must be:

- automated;
- repeatable;
- deterministic.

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

Correct output produced with historically incorrect timing is not considered valid.

Timing validation must consider:

- master clock progression;
- CCK execution;
- CPU cycle accounting;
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

# Part VI — Aminds Fast, the Performance Edition

*Added in v1.4 on Francesco's instruction of 2026-09-29. This Part governs the Performance Edition alone. Nothing in it alters the Reference Edition, whose constitution is Parts I–V as written.*

# 38. Purpose

## 38.1 The Question

Aminds Fast exists to answer one bounded engineering question:

> **How fast can an Amiga 500 emulation run on the reference ARM64 platform when every hardware resource — all processor cores, **the FPU and SIMD unit of each core**, the GPU, the memory system — is used without restraint, and determinism is not required?**

The question has a measurable answer: **capacity above real time**, on the board, on real software. Aminds Fast is the instrument that produces it.

## 38.2 What Aminds Fast Is Not

It is not a second preservation platform, not a replacement for the Reference Edition, and not a place where the Reference Edition's discipline is relaxed for convenience. It is a machine built for speed, held to correctness by the Reference Edition, and run under the same engineering process.

## 38.3 Origin

The Deterministic Temporal Parallelism research track (R0485–R0494, R0499; closed 2026-09-24) is the design basis of this Part, and it must be cited for what it found, not for what would be convenient. It **proved** that two candidate workers — the blitter's per-slot work and the presentation pipeline — can execute on another core **exactly**, word for word and clock for clock, under stated invariants (R0494). It refused both on two grounds that had nothing to do with determinism: the **economics were never measured**, because no core other than Core 0 has ever executed Aminds code, and the largest costs — bitplane DMA, the 68000's bus accounting — are **historically coupled per clock** (Class A) and cannot move at all. Its verdict was explicit: *"Exactness, so conditioned, is not the obstacle. Economics is."*

Aminds Fast therefore **inherits both obstacles**. What abandoning determinism buys is **narrower than the words suggest, and it is stated exactly so it is not overclaimed**. It does **not** buy a looser join: the research's worker designs already joined only at Amiga-time flush clocks, with no lock and no wait (R0494 I1–I3), and Fast's workers owe **exactly that same Amiga-time materialisation** under §39.3. What it buys is four things. **(1) A place to build them**: the exact-worker designs the research proved could not be built inside the Reference without risking its determinism, its fidelity and its benchmark; Fast is a separate tree with no regression exposure to it. **(2) Release from the constitutional bars** — §13.5's constraint, §4.4, §4.6 — that forbade the Reference from trying. **(3) Presentation latency and dropped fields as fluidity, not fidelity** (§39.4), which lets the display run a field behind. **(4) No single-core ordering constraint**, so the machine core may batch between observation points and the workers may run ahead of it. The cross-core cost the research could not measure is **still unmeasured**, and Fast inherits it. The first thing the Fast track does is therefore not build a worker but **release a core and measure** (Roadmap: SMP Bring-Up), so that every later decision rests on measured cost.

**And R0494's proof is quoted with its own condition**: the blitter's exactness rests on a same-core argument R0494 itself calls *"untested under every blit shape"* (`determinism_proof.md:100`), and R0499 §12 carries it as *"conditionally on R0490's untested same-core argument"*. Fast's oracle is what will test it.

---

# 39. Principles of the Performance Edition

## 39.1 Determinism Is Abandoned Absolutely

Aminds Fast makes no promise of reproducible **execution**. Which core does what and when, how long a field takes on the host, when a frame reaches the screen, how work is batched between the points the guest can observe — none of this is required to repeat from run to run, and a difference there is not a defect. §4.4, the fourth objective of §13.1, the constraint of §13.5 and the *Reproducibility* term of §7.3 do not apply to it.

**What is abandoned is precisely stated, because "absolutely" needs an object: run-to-run reproducibility of host execution and presentation.** It is *not* the machine's behaviour in Amiga time at the points the guest observes — that is the subject of correctness (§39.3), and a Fast machine that let a demo's Amiga-time timeline drift would not be fast, it would be wrong. This choice is made once, here, for the whole edition.

## 39.2 Correctness Is a Gate; Performance Is the Objective

Aminds Fast has one objective — performance — and one constraint — correctness. Its priority order, replacing §4.5 and §7.3:

1. **Observable correctness against the Reference Edition** (a gate: a Fast release that fails it does not ship, whatever it gains);
2. **Performance**;
3. **Maintainability**;
4. **Architectural clarity**;
5. **Development convenience**.

*Historical Fidelity* is not on this list because Fast does not read the historical record: it reads the Reference Edition, which does. *Reproducibility* is not on this list at all.

## 39.3 The Reference Edition Is the Specification

For the Reference Edition, the original hardware is the specification (§4.3). **For Aminds Fast, the Reference Edition is the specification.** Fast does not consult the Authorized Technical Ground Truth (§4.3.1); it matches Aminds.

*Correct*, for Aminds Fast, means **the machine's own output is identical to the Reference Edition's, in Amiga time**: the image of every field as the machine produces it, and the audio sample stream as the machine produces it, for the same software and input, **by exact hash** — not by tolerance. Two things follow, and both are deliberate. First, Fast must preserve the Reference's Amiga-time behaviour **wherever the guest can observe it** — the 68000's cycle accounting, DMA cycle stealing, a blitter's busy status at the moment it is read — because a guest that reads a different value takes a different branch and no tolerance recovers the timeline; those points are the Class A coupling the research named, and Fast keeps them. Second, everything the guest *cannot* observe is free: on which core a blit executes, when its pixels are composed, how the host clock is batched between observation points, how many host runs it takes. What the display shows late or drops is **fluidity**, measured separately from correctness (§39.4), never folded into it.

Where Fast and the Reference disagree, the Reference is right by definition. The one exception: if the disagreement reveals the Reference itself to be wrong against ground truth, the Reference is corrected first, through its own release process, and Fast follows.

**The ground truth Fast does not consult is the Amiga's** — the Hardware Reference Manual, the ROM Kernel manuals, the 68000 manual (§4.3.1's first family) — because the Reference Edition has already read them and is their result. **The host platform's ground truth binds Fast fully** — the Arm Architecture Reference Manual, the BCM2711 datasheet, and whatever §4.3.1's second family names — because Fast's HAL and multi-core work stand on it and nothing else does.

## 39.4 Real Time Is the Floor, Not the Goal

For the Reference Edition, real-time execution is a requirement of Historical Fidelity (§4.5.1). For Aminds Fast it is the **minimum acceptable result**: the question is how far *above* real time the machine can go. The edition's figure of merit is **capacity** — the ratio of achievable speed to real time, measured unpaced on the board — and for the user the machine is paced back to real time, because a demo that plays fast is not correct.

## 39.5 What Is Not Abandoned

Aminds Fast is fast, not undisciplined. It inherits, unchanged:

- **Architecture Before Implementation** (§4.1) and **Specification-Driven Development** (Chapter 5);
- **No Magic** (§7.2, as read by §39.6, which adds a measured performance technique to its admissible reasons) and **No Fabricated Knowledge** (§6.4) — every performance figure names its environment and evidence class, and a claim without a measurement is a hypothesis;
- **Smallest Correct Change** (§6.5) and **Architectural Authority** (§6.3);
- **Architectural Decision Records** (§7.5);
- the **release process, gates, freeze and identifiers** of Part V, in the same repository and the same numbering — **as read by §39.6**, since Part V as written asks every release to preserve determinism;
- the **Hidden Compatibility Logic Principle** (§2.6) and its kin (§15.4, §25.2), **strengthened**: an edition with one named acceptance demo is the edition most tempted to special-case it, and a State of the Art–specific path is an architectural defect however well documented;
- **No Hidden Coupling, State Ownership and No Leakage** (Part IV), which bind a four-core machine harder than a one-core one;
- the **legal boundary** (§1.9): Fast reads the same ROMs and disk images in place, and embeds nothing;
- and two rules that live in the Roadmap rather than here, restated so Part VI is complete on its own: **Human-Scale Increments** (Roadmap §10), and that **Bare-Metal Target Validation is performed by the project's owner alone** (Roadmap §3).

## 39.6 Reading Parts I–V for the Performance Edition

**The default rule.** Every clause of Parts I–V binds Aminds Fast **unless** this section gives it a Fast reading or Part VI sets it aside by name. §2.9's statement that an unqualified *Aminds* means the Reference Edition applies to **identity and description**, never to **obligation**: it says whose machine a sentence is about, not whom a rule excuses. The carve-out notes scattered through Parts I–V are reminders of this section, not a list of exemptions — a clause without a note is still read here.

**Clauses that name determinism or historical fidelity as a requirement of every release, and their Fast reading:**

| clause | as written | for Aminds Fast |
|---|---|---|
| §27.3 Release Engineering Principles | every release preserves historical fidelity and deterministic behaviour | every release preserves **observable correctness against the pinned Reference** (§39.3); determinism of host execution is not required |
| §28.5, §31.4 Gate 2 | verifies deterministic execution requirements | verifies the **oracle's exactness requirements** are met by design, and that **no change to the shared substrate (§40.2) can regress the Reference** |
| §31.6 Gate 4 | Historical Compatibility Validation | **oracle validation**: exact per-field and audio-stream hashes against the pinned Reference, on the host **and on the board** (§40.4), over N runs |
| §34.2 Validation Objectives | Historical Fidelity; Deterministic Execution | observable correctness; **Deterministic Execution is set aside** |
| §34.4 Host-Side Automated Validation | host tests are deterministic | host oracle tests are **repeatable in verdict** across N runs; their execution need not repeat |
| §34.6 Timing Validation | correct output with historically incorrect timing is not valid | **holds unchanged in Amiga time** — that is exactly §39.3; it does not apply to host time |
| §7.7, §33.10, §35.9, §36.8, §36.10 | regression and reproducibility of behaviour | the **oracle is the regression suite**; build reproducibility (§30.11) holds; run reproducibility is set aside |
| §4.3, §4.3.1, §4.2, §6.4 | the machine and its ground truth are the specification | the **Reference Edition** is the specification for machine semantics; the **host-platform ground truth** binds fully (§39.3) |
| §4.6 Historical Constraints Over Modern Patterns | historical structure over modern convenience | historical **semantics** at observation points; modern structure everywhere else is the point |
| §7.2 No Magic — admissible reasons | hardware, configuration, documented environment | **plus a measured performance technique**, cited to its measurement |
| §13.1 fourth objective, §13.5 constraint, §4.4, §4.5, §4.5.1, §7.3 | as noted at each | set aside or replaced as §39.1, §39.2 and §39.4 state |
| **Any clause requiring determinism or reproducibility of *machine behaviour*** (among them §12.3, §15.7, §16.4, §17.5, §23.2, §23.3, §27.1, §33.6) | as written | reads as **§39.3's Amiga-time exactness at the guest's observation points**; any requirement of it in **host execution** is set aside. §16.4's "communication between emulated hardware components must preserve deterministic behaviour" is exactly the inter-core boundary, and it is read this way |
| Preface, *The Aminds Commitment* | prioritises reproducibility; the project "does not aim to create a modern replacement" | the Commitment is the **Reference Edition's**; Fast is not a replacement of anything — it is the same machine asked a different question (Roadmap §12), and its reproducibility term reads as §39.3 |
| §33.7 Refactoring | permitted for clarity, correctness, maintainability or determinism | **plus measured performance**, which in this edition is the objective |
| §21.2, §17.7 | deterministic delivery; input responsiveness as historical fidelity | delivery is exact in Amiga time; **presentation latency and its bound on responsiveness are fluidity (§39.4)**, measured and disclosed, never folded into correctness |
| Part V's remaining clauses; Part IV's ownership, coupling and leakage principles; §5, §6, §14.3, §14.4 | as written | **as written** |

---

# 40. Architecture of the Performance Edition

## 40.1 A Separate Tree

Aminds Fast's machine model lives in its own source tree, **separate from the Reference Edition's**. It **begins as a copy** of the Reference machine model **and of its public headers**, under Fast's own namespace, and **diverges freely** from there — that is the cheapest correct start, and the research track's map is a map of exactly that code. The copy is complete: the Reference's headers carry its struct layouts and size assertions, and a Fast tree that borrowed them would be bound to the Reference's memory layout at every change.

It is **never** a compile-time variant, a flag, or a conditional path inside the Reference Edition's machine model. §7.6 forbids experimental paths inside the validated platform, and a non-deterministic branch inside a deterministic machine would be a hidden coupling of the kind Part IV exists to prevent. The Reference Edition's tree does not know that Fast exists.

## 40.2 A Shared Platform Layer

The platform layer is shared **where it is genuinely neutral and nowhere else**, and neutrality is a fact of the code, established by audit and not by category. The **substrate** is whatever a file-by-file **include audit** finds carries no machine header, directly or through its own header — a list this Manifest deliberately does not carry, because two attempts to write it from memory were both wrong. Illustratively, today: the boot and MMU code, the UART, the SD and storage drivers, the PWM/DMA path and the hashing are neutral; the framebuffer and disk-select drivers are neutral in their `.c` but not in their `.h`, and are **pending neutralisation**; the main loop, the guest loader, the keyboard ingest, the audio delivery, the PMU profile hooks and the linker script that pins the Reference's hot symbols are the Reference's **platform-integration layer** and not a platform's. Only the substrate is shared. **Fast has its own platform-integration layer**, and its first milestone includes an **include audit** that fixes this list from the code rather than from memory, and a neutralisation release on the Reference side for any driver whose header has grown a machine dependency.

The shared substrate is **extended** for Fast — secondary-core release, per-core stacks and vector tables, coherency, the interrupt controller, inter-core signalling, GPU access — and the Reference Edition does not call the extensions. But **the substrate is the code Core 0 runs at boot**, so a change to it is a Reference regression risk whether or not the Reference calls the new paths. Therefore: **every change to the shared substrate passes the Reference Edition's full host verification and a board benchmark against its last frozen reading before it ships**, and a regression there blocks the Fast release that caused it. The HAL boundary discipline of §13.4 and §14.4 binds both editions equally, and GPU shader or kernel code that implements machine semantics lives in Fast's machine tree, not in the substrate.

## 40.3 Permitted Means

Aminds Fast may use, **in kind**: every processor core; **each core's floating-point and SIMD unit** (on the Cortex-A72, the shared VFPv4/NEON unit — one resource, two instruction sets); the GPU; any memory layout; speculative, batched or event-driven execution; run-ahead with late reconciliation; dynamic recompilation.

**One constraint on the FPU follows from §39.3 and is stated here so it is not discovered in a failing oracle.** The Reference Edition computes in integer arithmetic — Q30 coefficients and Q12 state in the audio filter, integer pixel paths — deliberately, so that its output is identical on every platform and compiler. Fast's output must equal it **bit for bit**. Therefore: **integer SIMD is free everywhere**; **floating-point is free wherever its result never reaches the compared output** — internal 3D arithmetic the guest performs is the guest's own, in 68000 integer code, and is untouched by this; but **any Fast path whose result reaches the per-field image or the audio sample stream must reproduce the Reference's integer result exactly**, and a floating-point implementation of such a path is admitted only on an **exactness argument** — why its rounding can never differ from the integer result — **confirmed by the oracle**; a finite oracle corpus cannot prove floating-point exact on its own, and an argument the oracle contradicts is wrong. **The unit is also OFF in today's image**: the shared build passes `-mgeneral-regs-only` and no core ever enables the FPU in `CPACR_EL1`, so using it is a substrate change on Core 0's boot path — per-core enablement, floating-point state saved across exceptions, a separate compile-flag set for Fast — under §40.2's regression gate. *In kind* means no principle of this Manifest forbids the class of means; it does not mean any instance is pre-authorised — each is an architectural decision under §6.3 and §7.5, with its own ADR and its own ratification, and dynamic recompilation in particular is a last resort (Roadmap). Nothing in §13.5's constraint list binds it. §13.5's grouping of responsibilities — emulation, presentation, peripheral, diagnostic — is a starting point it may depart from as measurement dictates.

## 40.4 The Oracle Instrument

Correctness (§39.3) is enforced by an **oracle instrument** built on **golden output**: for a given ROM, disk image and input sequence, the Reference Edition records — once, from a **named frozen release** — the hash of every field's image and of the audio sample stream, in Amiga time. Fast produces the same streams, on the host **and on the board** (a per-field hash stream over the UART, since the concurrency that makes Fast non-deterministic exists only on the board), and the oracle compares them **exactly**. Every Fast release names the Reference release its golden output is pinned to.

The instrument is a **Fast asset**: the Reference Edition contributes only an exporter of its own output, a generic instrument it has nearly had since R0484, and gains no knowledge of Fast (§40.1, §41.5). The oracle is itself validated the only way an oracle can be — **against deliberately broken builds**, which it must fail — because passing the Reference against itself proves nothing. Acceptance is taken over **N runs**, not one, since Fast's execution does not repeat. **Hashing every field on the board costs Core time** — the BCM2711's cores carry no cryptographic extensions — so oracle runs and capacity runs are **separate runs**, and a capacity figure taken with hashing on says so.

What remains for the first Roadmap milestone is not the *definition* of correctness, which is §39.3's, but its **instrumentation**: the exporter, the board-side hash stream, the broken-build corpus, and N.

## 40.5 Platform

ARM64 bare-metal, with Raspberry Pi 4 as the reference platform, exactly as Chapter 13 — the same board, the same boot, the same HAL. Host builds remain development tools (§13.3). Aminds Fast is the same kind of thing as the Reference Edition: a machine that owns its hardware.

---

# 41. Governance of the Performance Edition

## 41.1 One Process

Fast releases use the Reference Edition's release process — Gates, specifications, acceptance tests, freeze, rollback — and draw identifiers from the **same sequence**, in the **same repository**. Every Fast release document states its edition in its first line.

## 41.2 One Roadmap, Two Tracks

Aminds Fast's milestones form a **separate track** in the Strategic Roadmap. The Reference Edition's track continues unchanged. **The Fast track depends on the Reference track once** — its acceptance software must have run and been frozen on the Reference before Fast can pin to it (§41.5) — **and thereafter neither track gates the other.** The Roadmap states the Fast track's acceptance milestone.

## 41.3 Measurement Discipline

Every Aminds Fast performance figure names its **environment** (host or board) and its **evidence class**. Host profiler figures and board capacity figures are different units, and **host figures are never converted into board figures** — Francesco's rule for the research track (its brief, §19), which this Part makes constitutional and, for symmetry, applies in both directions. A speed claim without a board measurement is a hypothesis.

## 41.4 Knowledge Flow

Correctness flows one way: a Reference Edition defect discovered by Fast is fixed in the Reference, through the Reference's process, first. Engineering flows both ways: a Fast technique that turns out to be deterministic may be proposed back to the Reference Edition through an ordinary release and its ordinary review.

## 41.5 Independence

The Reference Edition never depends on Aminds Fast. Fast may be paused, discontinued or deleted without a single change to the Reference Edition's machine tree, tests or documents; what the Reference keeps — its output exporter and the shared substrate's extensions — are platform instruments and drivers that stand on their own. **The dependency runs the other way, once and then by pin**: Fast's golden output comes from a frozen Reference release, so the acceptance software must have run on the Reference first, and every Fast release names the Reference release it is judged against.

---

# Appendix A — Glossary

- **ADR (Architectural Decision Record):** the documented record of an architectural decision — problem, alternatives, chosen solution, consequences, future implications.
- **ARM64:** the 64-bit ARM processor architecture used by the Aminds bare-metal platform family, including the reference Raspberry Pi 4 implementation.
- **CCK (Colour Clock):** the Amiga's fundamental hardware timing unit, used by Aminds as the master timing reference for machine execution.
- **DMA (Direct Memory Access):** hardware-mediated memory access used by the Amiga chipset (Agnus, Copper, Blitter, audio/video DMA) without CPU intervention.
- **ECS (Enhanced Chip Set):** the second generation of Amiga custom chipset, succeeding OCS.
- **HAL (Hardware Abstraction Layer):** the Aminds layer that exposes physical-platform resources (display, audio, input, timers, storage, peripherals) to the emulation core, and is the mechanism enabling portability across ARM64 boards.
- **MC68000:** the Motorola CPU used in the Amiga 500 and modeled as a hardware component of the Virtual Amiga Machine.
- **OCS (Original Chip Set):** the first generation of Amiga custom chipset, used by the Amiga 500 reference machine profile.
- **POSIX:** the portable operating system interface standard that Aminds' bare-metal target explicitly does not depend on.
- **Edition:** one of the two forms of Aminds built by this project — the Reference Edition and the Performance Edition (§2.9).
- **Reference Edition ("Aminds"):** the deterministic, historically faithful reconstruction defined by Parts I–V; the specification against which the Performance Edition is judged.
- **Performance Edition ("Aminds Fast"):** the second edition, governed by Part VI, which abandons determinism absolutely and pursues performance as its sole objective, held to correctness by the Reference Edition.
- **Oracle Instrument:** the Performance Edition's own asset that compares Fast's per-field image and audio-stream hashes — on the host and on the board — **exactly** against golden output exported once from a named frozen Reference Edition release (§40.4).
- **ROM (Read-Only Memory):** here referring to the Amiga Kickstart ROM, part of a machine profile's software environment.

---
