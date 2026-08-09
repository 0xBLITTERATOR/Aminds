# Aminds Strategic Roadmap
## Companion Document to the Aminds Development Manifest

**Document Version:** 1.3
**Status:** Living Document (non-normative)
**Companion To:** Aminds Development Manifest v1.3 (Living Document)

### Revision History

- **v1.0** — Initial issuance. Reconciled with Manifest v1.1: removed the "Release Catalogue" as a separate document (detailed release planning lives inside each Release Document instead, per Section 13); reduced Development Levels from four to three; clarified the relationship between the high-level lifecycle in Section 4 and the authoritative Release Lifecycle Model in the Manifest; updated the Engineering Philosophy to reflect the project's actual team composition; added a Human-Scale Increments policy; corrected the Definition of Done to point to the Manifest instead of restating it.
- **v1.1** — Resolved the open point on ARM64 platform portability (Section 12): validation is deferred, not scheduled within this Roadmap; portability is treated as an opportunity the disciplined HAL boundary leaves open for other developers, not a milestone this project commits to executing.
- **v1.2** — Reconciled with Manifest v1.2: the reference target platform changed from Raspberry Pi 5 to Raspberry Pi 4 (ADR-0002); references updated in Section 3 and Section 12, which now also names Raspberry Pi 5 as the leading candidate for the deferred ARM64 portability opportunity, consistent with the Manifest.
- **v1.3** — Renamed the project from "AMinds" to "Aminds" throughout, matching Manifest v1.3. Editorial change only.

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

The Manifest changes only to resolve verified architectural inconsistencies.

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
Historical Boot
        │
        ▼
Historical Validation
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
| Historical Boot | Execute original Amiga system software |
| Historical Validation | Demonstrate historical correctness |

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

Reconstruct the complete OCS chipset:

- Agnus
- Denise
- Paula
- CIA controllers

The objective is historical machine behavior rather than hardware imitation.

---

## Historical Boot

Execute original Amiga system software using the reconstructed machine.

The objective is the first successful historical software execution.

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

This roadmap is intentionally limited to the historical reconstruction of the original Amiga 500 OCS architecture, on the reference platform defined in the Manifest (Raspberry Pi 4).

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

At that point, a new Strategic Roadmap may be created for future machine families or for ARM64 platform portability, while preserving the same engineering principles. Such a roadmap is not necessarily executed by this project's original team: the disciplined HAL boundary maintained throughout this Roadmap is what makes that future work possible for other developers, whether or not this project's owner carries it out directly.
