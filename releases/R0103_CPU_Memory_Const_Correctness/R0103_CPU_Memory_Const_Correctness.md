# Release R0103
## CPU Memory API const Correctness

**Release ID:** R0103
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0103 is a small, standalone, opportunistic Release: it changes
`am_cpu_execute_instruction`'s own `memory` parameter, and every
opcode handler's own `memory` parameter, from `const am_memory_t *` to
`am_memory_t *`, removing the accumulated `(am_memory_t *)memory`
casts that write-direction handlers had each locally required since
R0022 (BSR) and R0026 (MOVE.L Dn,(An)).

This is one of two items APPROVED, for opportunistic non-blocking
scheduling, by the 2026-08-14 independent architectural review
Francesco requested (see `docs/README.md` and
`aminds_dev_process.md` for the full review). It is scheduled now, at
the natural pause point immediately after SUB's own Displacement
mechanism reached full completion (R0102) and before Indexed (SUB's
own fifth mechanism) begins.

---

# 2. Architectural Rationale

At R0003 (`am_cpu_reset`'s own establishment, ADR-0005), `const
am_memory_t *` was the correct signature — the CPU only *read* Memory.
By R0022 (BSR, the first write-direction handler) and especially by
R0026 onward (MOVE/ADD/SUB's own write-direction `<ea>` forms), that
premise became false at a large and growing fraction of real call
sites: as of R0102, roughly a quarter of the 203-entry opcode dispatch
table decodes to a handler that genuinely mutates Memory.

The original design (documented in `am_cpu_execute_instruction`'s own
R0004-era doc comment) kept the shared signature `const` and had each
write-direction handler locally discard `const` via a cast, reasoning
that this "preserves the read-only guarantee in the type system for
every OTHER handler." That reasoning no longer holds once "every
other handler" is a shrinking majority, not a near-totality — and the
cast itself, repeated identically at every write-direction call site
with an explanatory comment reciting the same stale premise, is
exactly the kind of undocumented-reason-turned-stale workaround
Manifest §7.2 ("No Magic") flags as a technical defect once its
premise no longer holds.

**No new ADR is introduced.** This is a mechanical API correctness
fix — the shared handler dispatch shape (ADR-0007) and the CPU-Memory
direct-call interaction (ADR-0005) are both unaffected; only the
`const`-ness of one already-existing parameter changes.

---

# 3. Engineering Goal

Change `am_cpu_execute_instruction`'s own signature and every opcode
handler's own signature from `(am_cpu_t *cpu, const am_memory_t
*memory, uint16_t opcode)` to `(am_cpu_t *cpu, am_memory_t *memory,
uint16_t opcode)`, removing every now-unnecessary
`(am_memory_t *)memory` cast and its accompanying stale explanatory
comment, with zero behavioral change.

---

# 4. Scope

### Included

- `am_cpu_execute_instruction`'s own signature (declaration in
  `am_cpu.h`, definition in `am_cpu.c`) and doc comment
- The `am_cpu_opcode_handler_t` typedef
- Every one of the 203 opcode handler function signatures in
  `am_cpu.c`
- Removal of all ~55 `(am_memory_t *)memory` casts and their 27
  accompanying stale explanatory comment blocks

### Excluded

- `am_cpu_reset`'s own signature — correctly remains
  `const am_memory_t *`, since it genuinely only reads Memory (ADR-0005)
- `resolve_conditional_branch`'s and `resolve_dbcc`'s own signatures —
  correctly remain `const am_memory_t *`, since neither ever writes
  Memory (verified by direct inspection, not assumed)
- Any behavioral change to any handler — this Release is a pure
  signature refactor
- Every SUB addressing-mode mechanism (Indexed, Absolute Short,
  Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate) — unrelated, continues on its own schedule
- CLR.B/W, NOT.B/W — the second APPROVED opportunistic item, its own
  separate Release (R0104)
- The architecture-review-proposed EA abstraction, PC/transient-state
  restructuring, and `set_nz_flags` size parameterization — all three
  remain deferred with named triggers
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

The 2026-08-14 architectural review (see `aminds_dev_process.md`),
which approved this item for opportunistic scheduling. ADR-0005
(CPU-Memory Interaction), whose own original `const` premise this
Release retires without revisiting the ADR's own actual decision
(direct CPU-to-Memory calls, no Machine Bus) — that decision is
unaffected.

---

# 6. Inputs

- Aminds Development Manifest v1.3, §7.2 ("No Magic")
- The 2026-08-14 architecture review's own recommendation
- Direct inspection of every `const am_memory_t *` call site in
  `am_cpu.c`/`am_cpu.h` to confirm which genuinely need to stay const
  (`am_cpu_reset`, `resolve_conditional_branch`, `resolve_dbcc`) versus
  which do not (every opcode handler, `am_cpu_execute_instruction`)

---

# 7. Outputs

- `am_cpu_execute_instruction` and all 203 opcode handler signatures
  now correctly non-const where Memory is genuinely mutable
- Zero `(am_memory_t *)memory` casts remaining in `am_cpu.c`
- The full pre-existing test suite (7016 checks, twenty executables)
  passes with an identical total count before and after — the
  acceptance criterion for a pure refactor

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (am_cpu_execute_instruction signature + doc comment)

src/machine/
    am_cpu.c      (am_cpu_opcode_handler_t typedef, all 203 handler
                    signatures, cast removal)

CMakeLists.txt    (release counter, brief scope comment)
```

No new ADR. No test file modified — the existing suite is the
acceptance evidence. `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`, and
`include/aminds/am_memory.h`/`.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0103 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001, with zero warnings from the signature change itself;
- every check in every one of the twenty test executables passes,
  with the SAME total check count (7016) as immediately before this
  Release — any change in count would indicate an unintended
  behavioral difference;
- `git diff --stat` on every test file in `tests/` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `am_cpu_reset`, `resolve_conditional_branch`, and `resolve_dbcc` are
  confirmed to still take `const am_memory_t *` (verified by direct
  inspection after the refactor, not assumed);
- zero `(am_memory_t *)memory` casts remain anywhere in `am_cpu.c`;
- zero stale explanatory comments about the removed casts remain.

---

# 10. Observable Result

`grep -c "(am_memory_t \*)memory" src/machine/am_cpu.c` returns `0`
(was 55). `cmake --build build --target verify` reports the same 7016
total checks, all passing, as the immediately preceding frozen state
(R0102).

---

# 11. Validation

- **Host-Side Automated Validation:** the full pre-existing regression
  suite (see Section 9) — no new tests are added, since this Release
  introduces no new behavior to test; the existing suite's own
  unchanged pass/fail outcome IS the validation. Plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0102: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`am_cpu_reset`'s own signature (correctly stays const). Any behavioral
change to any handler. Every SUB addressing-mode mechanism. CLR.B/W,
NOT.B/W (R0104, separate Release). The architecture-review-proposed EA
abstraction, PC/transient-state restructuring, and `set_nz_flags` size
parameterization (all deferred with named triggers). Any change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is R0104 — the
second APPROVED opportunistic item, `CLR.B`/`CLR.W`/`NOT.B`/`NOT.W`
(ordinary register-direct byte/word ISA breadth). After both
opportunistic items land, SUB's own `<ea>` sequence resumes with
Indexed (the fifth mechanism).

---

# 16. Release Directory Structure

```
releases/
└── R0103_CPU_Memory_Const_Correctness/
    ├── R0103_CPU_Memory_Const_Correctness.md   (this document)
    ├── specs/
    │   ├── memory_const_correctness.md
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
