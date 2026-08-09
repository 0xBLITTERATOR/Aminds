# Release R0004
## CPU Instruction Cycle

**Release ID:** R0004
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0004 gives the CPU subsystem its first real instruction fetch-decode-
execute cycle. It deliberately implements exactly one instruction —
NOP (opcode 0x4E71) — to prove the fetch/decode/execute mechanism
end-to-end without requiring the full MC68000 instruction set in one
Release. NOP is chosen because it has zero operands, zero extension
words, and zero register/flag/memory effects: the simplest possible
vehicle for the mechanism itself.

It continues the Roadmap's CPU Architecture milestone, building on
R0003's register file and RESET sequence.

---

# 2. Architectural Rationale

R0002's `execution_lifecycle.md` and `am_machine.h` both explicitly
defer `am_machine_step`'s real meaning ("one CPU instruction" or "one
historical bus cycle") to the future Machine Timing milestone, stating
it currently "has no historical meaning." R0004 must not silently
redefine it by wiring real instruction execution into it. Instead, a
new, separate, CPU-subsystem-local function —
`am_cpu_execute_instruction` — is introduced, never wired into
`am_machine_step`, with `am_machine.c`/`am_machine.h` left at zero
diff (verified: `git diff` on both files is empty).

The full reasoning is recorded in
[ADR-0006](../../docs/adr/0006-cpu-level-instruction-execution-primitive.md).

---

# 3. Engineering Goal

Produce a compiling, host-side-testable
`am_cpu_execute_instruction(am_cpu_t*, const am_memory_t*)` that
correctly fetches, decodes, and executes NOP, honestly rejects any
other opcode, and leaves CPU state completely unmodified on any
rejection — with no dependency of any kind on a physical platform or
HAL.

---

# 4. Scope

### Included

- `am_cpu_execute_instruction(am_cpu_t*, const am_memory_t*)` —
  fetches the opcode at `cpu->pc`, decodes it, executes it if
  recognized
- `AM_CPU_OPCODE_NOP` (0x4E71) — the only decoded instruction
- `am_memory_read16`/`am_memory_write16` — 16-bit big-endian Memory
  accessors, needed because opcode fetch is always word-sized
- `AM_ERROR_OPCODE_NOT_IMPLEMENTED` — new `am_status_t` value,
  appended (not inserted), reporting a fetched opcode with no decode
  entry, explicitly distinct from the real MC68000 Illegal Instruction
  exception (vector 4)
- ADR-0006, resolving the `am_machine_step` tension described above
- Host-Side Automated Validation (`test_cpu_instruction_cycle`)

### Excluded

- Any instruction other than NOP
- The general vector-table-driven exception mechanism (only RESET's
  hardwired sequence exists, from R0003)
- Odd-`pc` (Address Error) checking on the opcode fetch — a known,
  deliberately deferred gap, evaluated and reaffirmed during this
  Release's planning (see `specs/cpu_instruction_cycle.md`, "Known
  Architectural Gaps")
- CCR (X N Z V C) bit masks — NOP affects none
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map (Memory System milestone)
- A Machine Bus abstraction (ADR-0005's "CPU↔Memory only" scope stays
  intact — still exactly one caller of Memory)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0003 (frozen) — the register file and RESET sequence this Release
extends; ADR-0005, whose CPU↔Memory direct-call scope this Release
continues without modification.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0003's frozen state (register file, RESET sequence, ADR-0005) as
  the concrete constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) for NOP's opcode
  encoding, documented effect, and execution time
- Emu68 (github.com/michalsc/Emu68), per the secondary cross-check
  policy agreed with the project owner: consulted only for
  understanding/cross-verification, never as primary source, never as
  a code donor (MPL-2.0 licensing, Aminds' own license still
  undecided per Manifest Sec 1.9.1)

---

# 7. Outputs

- Real `am_cpu_execute_instruction` implementing NOP fetch-decode-
  execute
- Real `am_memory_read16`/`write16` accessors
- A passing host-side test suite (`test_cpu_instruction_cycle`)
  demonstrating correct execution, correct PC advance, non-
  interference with other registers, determinism, repeatability,
  atomic rejection of unimplemented opcodes and out-of-range fetches
  (including at the exact edge of the interim memory backing store),
  and correct rejection of invalid/uninitialized use
- A passing static check confirming no dynamic allocation was
  introduced
- ADR-0006, recording the CPU-level-execution-vs-`am_machine_step`
  decision this Release makes

---

# 8. Deliverables

```
include/aminds/
    am_status.h   (append AM_ERROR_OPCODE_NOT_IMPLEMENTED)
    am_memory.h   (add am_memory_read16/write16)
    am_cpu.h      (add AM_CPU_OPCODE_NOP, am_cpu_execute_instruction)

src/machine/
    am_memory.c   (add am_memory_read16/write16)
    am_cpu.c      (add am_cpu_execute_instruction)

tests/machine/
    test_cpu_instruction_cycle.c

docs/adr/
    0006-cpu-level-instruction-execution-primitive.md
```

`src/machine/am_machine.c` and `include/aminds/am_machine.h` are
explicitly NOT in this list — zero diff, per ADR-0006.

---

# 9. Acceptance Criteria

R0004 is considered complete when:

- `aminds_machine`, `test_machine_skeleton`, `test_cpu_reset` and
  `test_cpu_instruction_cycle` build successfully under the same
  warnings-as-errors configuration established in R0001;
- every check in `test_cpu_instruction_cycle` passes;
- `test_machine_skeleton` and `test_cpu_reset` continue to pass
  unchanged (no regression in R0002/R0003 behavior);
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c` and
  `include/aminds/am_machine.h` is empty;
- ADR-0006 is reviewed and accepted by the project owner.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's, R0002's and R0003's checks, the new CPU Instruction Cycle test
suite (26 individual `[PASS]`/`[FAIL]` lines), and the static
allocation check — all passing. Given a memory image seeded with NOP
at the CPU's current PC, `am_cpu_execute_instruction` deterministically
advances PC by exactly 2 and changes nothing else — the same
observable event a real Amiga's 68000 produces executing a NOP, and
the first time Aminds has ever executed anything resembling a program
instruction rather than a one-time hardware sequence.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_instruction_cycle`
  (see Section 9) and `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (ADR-0006)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001/R0002/R0003: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No instruction other than NOP. No general vector-table exception
mechanism. No odd-address checking. No CCR bit masks. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. A further CPU Architecture Release
(decoding a second instruction, which is also the point at which a
dispatch mechanism becomes justified — see
`specs/cpu_instruction_cycle.md`) or the deferred Raspberry Pi 4
Platform Bring-Up (once the ordered hardware arrives) are both
candidates; the choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001/R0002/R0003:

```
releases/
└── R0004_CPU_Instruction_Cycle/
    ├── R0004_CPU_Instruction_Cycle.md   (this document)
    ├── specs/
    │   ├── cpu_instruction_cycle.md
    │   ├── nop_semantics.md
    │   ├── interim_memory_word_access.md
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
