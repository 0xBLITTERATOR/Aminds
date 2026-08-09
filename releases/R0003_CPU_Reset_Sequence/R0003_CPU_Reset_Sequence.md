# Release R0003
## CPU Reset Sequence

**Release ID:** R0003
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0003 gives the CPU subsystem its first real state — the MC68000
register file — and its first real, historically-grounded behavior:
the documented MC68000 RESET exception sequence. This is literally the
first thing a real Amiga's CPU does at power-on, before executing a
single instruction, and requires no instruction decoding — that is
left for a later Release.

It advances the project from the Roadmap's Machine Skeleton milestone
(completed by R0002) into the CPU Architecture milestone.

R0003 is entirely Host-Side: it does not depend on Raspberry Pi 4
hardware in any way. The reference hardware, ordered by the project
owner, has not yet arrived; R0003 was deliberately scoped to continue
machine-model progress while decoupled from physical hardware.

---

# 2. Architectural Rationale

R0002's ADR-0004 ("Deferred Machine Bus") explicitly declined to build
a Machine Bus abstraction because no subsystem had a real reason to
communicate with another yet, and named "the first Release that gives
the CPU a real reason to read Memory" as the point to revisit that
decision. R0003 is that Release: the MC68000 RESET exception sequence
requires the CPU to read the initial SSP and PC from Memory.

The Manifest's CPU Architecture Principles (Sec 20.1) state the CPU
"is not treated as an isolated software interpreter" — its interaction
with memory is part of the machine model from the start. R0003 applies
this narrowly: the CPU reads Memory through Memory's own owned
accessor (`am_memory_read32`), never through a Machine Bus (none
exists yet) and never by reaching into Memory's internal storage
(State Ownership, Manifest Sec 15.6).

The full reasoning, alternatives considered, and consequences are
recorded in [ADR-0005](../../docs/adr/0005-cpu-memory-interaction.md).

---

# 3. Engineering Goal

Produce a compiling, host-side-testable MC68000 register file and a
correct implementation of the documented RESET exception sequence,
reading its initial SSP/PC from an interim Memory backing store, with
no dependency of any kind on a physical platform or HAL.

---

# 4. Scope

### Included

- Real `am_cpu_t` register file: `D0-D7`, `A0-A6`, `USP`, `SSP`, `PC`,
  `SR` (system byte + CCR low byte)
- `am_cpu_reset(am_cpu_t*, const am_memory_t*)` implementing the
  documented MC68000 RESET exception sequence
- `am_cpu_dump_state` — caller-buffer register dump for Host-Side test
  readability (Manifest Sec 23.1)
- ADR-0005, resolving ADR-0004's deferred CPU-Memory bus question
- Interim `am_memory_t` real backing store (`am_memory_read32`/`write32`
  plus a fixed-size flat array, sized to the real MC68000 exception
  vector table — 1024 bytes)
- Updated `am_machine_reset` cascading the new `am_cpu_reset` signature
- Host-Side Automated Validation (`test_cpu_reset`)

### Excluded

- Any instruction decoding or execution (opcodes, addressing-mode
  fetch/effective-address computation, the general exception/vector-table
  mechanism for non-RESET vectors)
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
  (Manifest Sec 20.3/20.4 — see `specs/accuracy_classification.md`)
- The historical Amiga memory map, Chip RAM sizing, address
  decoding/overlay (ROM/RAM swap) — remains the Memory System
  milestone's job
- A Machine Bus abstraction (ADR-0005 declines it again, for the same
  reason ADR-0004 did)
- Odd-address (Address Error) checking on memory accesses — see
  `specs/reset_exception_sequence.md`, "Known Architectural Gaps"
- `am_cpu_get_a7`/`am_cpu_set_a7` accessors — nothing in this Release
  addresses A7 logically; deferred to the Release that decodes
  instructions
- New `am_status_t` values / a dedicated CPU fault type
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0002 (frozen) — the Machine Skeleton this Release extends: the four
placeholder subsystems, the `am_machine_t` lifecycle, and ADR-0004,
which this Release's ADR-0005 directly resolves.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0002's frozen state (Machine Skeleton, ADR-0003, ADR-0004) as the
  concrete constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) for the RESET exception
  sequence and register model

---

# 7. Outputs

- Real `am_cpu_t`/`am_memory_t` implementations replacing R0002's
  placeholders
- A passing host-side test suite (`test_cpu_reset`) demonstrating
  correct, deterministic, idempotent RESET behavior and correct
  rejection of invalid/uninitialized use
- A passing static check confirming no dynamic allocation was
  introduced
- ADR-0005, recording the CPU-Memory interaction decision this Release
  makes

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (rewritten)
    am_memory.h   (rewritten)

src/machine/
    am_cpu.c      (rewritten)
    am_memory.c   (rewritten)
    am_machine.c  (one-line update: am_cpu_reset call site)

tests/machine/
    test_cpu_reset.c

docs/adr/
    0005-cpu-memory-interaction.md
```

---

# 9. Acceptance Criteria

R0003 is considered complete when:

- `aminds_machine`, `test_machine_skeleton` and `test_cpu_reset` build
  successfully under the same warnings-as-errors configuration
  established in R0001;
- every check in `test_cpu_reset` passes;
- `test_machine_skeleton` continues to pass unchanged (no regression
  in R0002's own behavior);
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- ADR-0005 is reviewed and accepted by the project owner.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's checks, R0002's Machine Skeleton test suite, the new CPU Reset
Sequence test suite (33 individual `[PASS]`/`[FAIL]` lines), and the
static allocation check — all passing. Given a memory image seeded with
a chosen SSP and PC at addresses 0 and 4, the CPU deterministically
reaches exactly that SSP/PC with `SR = 0x2700` after reset — the same
observable event a real Amiga's 68000 produces at power-on, before any
instruction executes.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_reset` (see Section 9)
  and `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (ADR-0005)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001/R0002: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No instruction decoding or execution. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work. No new
`am_status_t` values.

---

# 15. Next Release

Not prescribed by this document. The next Release within the CPU
Architecture milestone (further register/instruction work) or the
deferred Raspberry Pi 4 Platform Bring-Up (once the ordered hardware
arrives) are both candidates; the choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001/R0002:

```
releases/
└── R0003_CPU_Reset_Sequence/
    ├── R0003_CPU_Reset_Sequence.md   (this document)
    ├── specs/
    │   ├── cpu_register_model.md
    │   ├── reset_exception_sequence.md
    │   ├── interim_memory_model.md
    │   ├── accuracy_classification.md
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
