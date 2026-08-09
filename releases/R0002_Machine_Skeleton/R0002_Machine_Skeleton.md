# Release R0002
## Machine Skeleton

**Release ID:** R0002
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** Machine Skeleton
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0002 establishes the first coherent structural skeleton of the Aminds
Virtual Machine: subsystem boundaries, ownership, and a minimal
execution lifecycle — with no historical Amiga behavior and no
Raspberry Pi-specific code of any kind.

It advances the project from the Roadmap's Machine Foundation milestone
(completed by R0001) into the Machine Skeleton milestone.

---

# 2. Architectural Rationale

The Manifest requires architecture to exist before implementation
(Sec 4.1, Sec 12.4) and models the Virtual Amiga Machine as the central
architectural entity, owning distinct subsystems that each own their own
state (Sec 15.1, Sec 15.6).

R0002 applies this by establishing four subsystem placeholders — CPU,
Memory, Timing, Custom Chipset — coordinated by a top-level machine
object, before any of them contains real historical behavior. This gives
every future subsystem-specific Release (CPU Architecture, Machine
Timing, Memory System, Custom Chipset) a stable structure to fill in,
rather than requiring each of them to also invent the surrounding
architecture as they go.

The full reasoning, alternatives considered, and consequences are
recorded in [ADR-0003](../../docs/adr/0003-machine-skeleton-decomposition.md)
(decomposition and lifecycle) and
[ADR-0004](../../docs/adr/0004-deferred-machine-bus.md) (why no Machine
Bus abstraction yet).

---

# 3. Engineering Goal

Produce a compiling, host-side-testable `am_machine_t` coordinating four
placeholder subsystems, with a minimal, deterministic lifecycle
(init → reset → step → shutdown), and no dependency of any kind on a
physical platform or HAL.

---

# 4. Scope

### Included

- `am_status_t` — shared status/error type
- Four placeholder subsystems: `am_cpu_t`, `am_memory_t`, `am_timing_t`,
  `am_chipset_t`
- `am_machine_t` — top-level coordinator and lifecycle
  (`init`, `reset`, `step`, `shutdown`)
- Host-Side Automated Validation (test program)
- A static architectural check enforcing the no-dynamic-allocation rule
  from R0001's coding standard

### Excluded

- Any historical Amiga behavior (MC68000 instructions, OCS chipset
  behavior, memory semantics, DMA, raster behavior, historical timing,
  Kickstart, Workbench)
- Raspberry Pi 4 boot code, target-specific linker scripts,
  `kernel8.img` or equivalent artifacts, firmware configuration, target
  UART/exception-vector setup, target deployment procedures
- A Machine Bus abstraction (deferred — see ADR-0004)
- Any HAL interface or implementation
- Bare-Metal Target Validation (deferred to R0003)

---

# 5. Dependencies

R0001 (frozen) — repository, build system, coding and versioning
conventions, which this Release extends without modification.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0001's frozen state (specs, ADR-0001, coding standard) as the
  concrete constraint this Release builds on

---

# 7. Outputs

- A compiling static library (`aminds_machine`) implementing the Machine
  Skeleton
- A passing host-side test suite demonstrating deterministic
  initialization, idempotent reset, a working (placeholder) step
  function, subsystem isolation, and correct rejection of
  use-before-init
- A passing static check confirming no dynamic allocation was
  introduced
- ADR-0003 and ADR-0004, recording the architectural decisions this
  Release makes

---

# 8. Deliverables

```
include/aminds/
    am_status.h
    am_cpu.h
    am_memory.h
    am_timing.h
    am_chipset.h
    am_machine.h

src/machine/
    am_cpu.c
    am_memory.c
    am_timing.c
    am_chipset.c
    am_machine.c

tests/machine/
    test_machine_skeleton.c

tests/
    check_no_dynamic_allocation.sh

docs/adr/
    0003-machine-skeleton-decomposition.md
    0004-deferred-machine-bus.md
```

---

# 9. Acceptance Criteria

R0002 is considered complete when:

- `aminds_machine` and `test_machine_skeleton` build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_machine_skeleton` passes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- ADR-0003 and ADR-0004 are reviewed and accepted by the project owner.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's checks, the Machine Skeleton test suite (20 individual
`[PASS]`/`[FAIL]` lines), and the static allocation check — all passing.
This is the project's first working piece of machine-modeling code,
fully inspectable and testable without any physical hardware.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_machine_skeleton` (see
  Section 9) and `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`. Deferred to R0003.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (ADR-0003, ADR-0004)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal Target
  Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No historical Amiga behavior. No Raspberry Pi-specific code. No Machine
Bus. No HAL. No target hardware validation.

---

# 15. Next Release

**R0003 — Raspberry Pi 4 Platform Bring-Up**: ARM64 bare-metal boot on
the real reference hardware, and the project's first genuine Bare-Metal
Target Validation. R0003's own Research and Release Planning determine
its full scope; this document does not prescribe it.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001:

```
releases/
└── R0002_Machine_Skeleton/
    ├── R0002_Machine_Skeleton.md   (this document)
    ├── specs/
    │   ├── machine_skeleton_architecture.md
    │   ├── execution_lifecycle.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
