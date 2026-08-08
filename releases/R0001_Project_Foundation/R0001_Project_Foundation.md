# Release R0001
## Project Foundation

**Release ID:** R0001
**Status:** FROZEN (2026-08-XX — Host-Side validation confermata su Debian ARM64/UTM)
**Milestone:** Machine Foundation
**Manifest Version:** 1.1
**Roadmap Version:** 1.1

---

# 1. Purpose

R0001 establishes the engineering foundation of AMinds.

No emulation functionality is implemented during this release.

The sole objective is creating a deterministic, reproducible and maintainable engineering environment upon which every subsequent release will be built.

---

# 2. Architectural Rationale

The Development Manifest defines that architecture precedes implementation.

Therefore, before implementing any emulator component, the project must establish:

- repository organization;
- build infrastructure;
- coding conventions;
- documentation structure;
- validation workflow.

Every subsequent Release depends on R0001.

---

# 3. Engineering Goal

Produce a fully operational development environment capable of building, testing and documenting AMinds in a deterministic manner.

This Release is also where the working process described in the Roadmap (§3, Engineering Philosophy and Team Composition) is exercised for the first time: the AI Engineering Partner proposes and implements the infrastructure; the project owner reviews, approves and runs it hands-on before it is considered accepted.

---

# 4. Scope

This Release includes only engineering infrastructure.

### Included

- Repository layout
- Build system
- Toolchain configuration
- Documentation structure
- Coding conventions
- Formatting rules
- Versioning conventions
- Basic CI preparation
- Release directory structure

### Excluded

- ARM64 boot
- HAL
- Framebuffer
- UART
- CPU
- Memory
- Chipset
- Timing
- Emulation logic

---

# 5. Dependencies

None. This is the first engineering Release.

---

# 6. Inputs

- AMinds Development Manifest v1.1
- AMinds Strategic Roadmap v1.1

---

# 7. Outputs

The project contains a complete engineering infrastructure ready for subsequent Releases.

Expected outputs include:

- repository initialized;
- deterministic build;
- documented project layout;
- Release directory hierarchy;
- specification directory structure;
- a plain-language build and verification guide, written for the project's non-developer owner, requiring no prior embedded systems knowledge to follow.

---

# 8. Deliverables

The Release shall produce:

```
/
├── docs/
├── releases/
├── src/
├── tests/
├── tools/
├── CMakeLists.txt
├── README.md
└── LICENSE
```

Each Release shall follow the Standard Release Directory Structure defined in the Manifest, §30.2 (see Section 16 below).

---

# 9. Acceptance Criteria

R0001 is considered complete when:

- the project builds successfully;
- the repository structure matches the Manifest;
- the documentation hierarchy is complete;
- the Release workflow is operational;
- directory conventions are frozen;
- the project owner has followed the build and verification guide independently, without additional assistance, and confirms it is clear and accurate.

---

# 10. Observable Result

The repository can be cloned on a clean machine and built successfully without manual intervention.

The project owner can follow the build and verification guide unaided and obtain the same result.

No emulator functionality is expected.

---

# 11. Validation

Validation consists of verifying:

- deterministic build;
- reproducible directory structure;
- documentation consistency;
- repository integrity;
- that the build and verification guide was successfully followed end-to-end by the project owner (Host-Side validation performed by the human, in place of Bare-Metal Target Validation, since this Release does not touch target hardware).

---

# 12. Gate Evaluation

The Release shall successfully pass all Engineering Gates defined in the Manifest, Part V, Chapter 31:

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (see Section 11: Host-Side only for this Release)
- Gate 5 — Release Freeze (see Section 13: Freeze Conditions)

---

# 13. Freeze Conditions

The Release may be frozen only after:

- all acceptance criteria are satisfied;
- validation has completed successfully;
- documentation is updated;
- all deliverables are committed.

---

# 14. Out of Scope

This Release explicitly excludes every emulator subsystem.

No hardware emulation is introduced.

---

# 15. Next Release

R0002 — Platform Abstraction Foundation (still within the Machine Foundation milestone; first Release to introduce ARM64 bare-metal boot and the HAL skeleton, per Manifest §13.6/§14.4).

---

# 16. Release Directory Structure and Specifications

This Release, like every AMinds Release, follows the Standard Release Directory Structure defined in the Manifest, §30.2:

```
releases/
└── R0001_Project_Foundation/
    ├── R0001_Project_Foundation.md   (this document)
    ├── specs/
    │   ├── repository_layout.md
    │   ├── build_system.md
    │   ├── coding_standard.md
    │   ├── documentation_structure.md
    │   └── versioning.md
    ├── tests/
    │   └── (build determinism and repository-integrity checks)
    ├── host/
    │   └── (Host-Side validation evidence: build logs, guide walkthrough confirmation)
    ├── target/
    │   └── (not applicable to this Release — no target hardware is touched; reserved for R0002 onward)
    ├── docs/
    │   └── (the plain-language build and verification guide, and validation summary)
    └── src/
        └── (project scaffolding produced by this Release, if any)
```

Technical specifications in `specs/` define **how** the objectives of this Release are implemented.

This document defines only **what** the Release must achieve.
