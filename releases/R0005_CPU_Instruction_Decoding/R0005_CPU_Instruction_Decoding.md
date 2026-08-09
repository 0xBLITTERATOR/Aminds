# Release R0005
## CPU Instruction Decoding

**Release ID:** R0005
**Status:** FROZEN (2026-08-09 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0005 decodes and executes a second MC68000 instruction, MOVEQ (Move
Quick), and generalizes opcode decoding from R0004's single exact-match
comparison into a private `{mask, match, handler}` dispatch table.
MOVEQ was chosen because it stays register-only (no memory addressing
modes, no extension words — same PC-advance simplicity as NOP) while
introducing two genuinely new things: an instruction with an operand
embedded in the opcode itself (register number + immediate, requiring
bit-extraction rather than equality comparison), and the first live
use of condition code flags (N/Z data-dependent, V/C unconditionally
cleared, X explicitly unaffected).

It continues the Roadmap's CPU Architecture milestone, building on
R0004's fetch-decode-execute mechanism.

---

# 2. Architectural Rationale

R0004's own spec (`cpu_instruction_cycle.md`) explicitly declined a
dispatch table for its single exact-match opcode, naming the trigger
for revisiting: "the table becomes justified the moment a second
opcode needs decoding." MOVEQ's encoding requires mask/pattern
matching (`opcode & 0xF100 == 0x7000`), a structurally different
comparison shape than NOP's plain equality — writing the two as
differently-shaped `if` statements side by side would itself be the
inconsistency Manifest Sec 4.6 warns against. This is what actually
crosses R0004's stated threshold: a second exact-match-only opcode
would not have forced it.

The full reasoning is recorded in
[ADR-0007](../../docs/adr/0007-opcode-dispatch-table.md).

---

# 3. Engineering Goal

Produce a compiling, host-side-testable opcode dispatch table that
correctly decodes and executes MOVEQ, correctly and provably leaves
NOP's behavior unchanged (zero edits to R0004's own test file), and
correctly rejects any opcode matching neither table entry — including
the specific hardware nuance of `bit8=1` patterns within MOVEQ's own
opcode nibble, which must not be silently mis-decoded as MOVEQ.

---

# 4. Scope

### Included

- CCR bit masks `AM_CPU_SR_N`/`Z`/`V`/`C` (X still deliberately
  deferred)
- `AM_CPU_OPCODE_MOVEQ_MASK`/`MATCH` — public constants documenting
  MOVEQ's real encoding, mirroring `AM_CPU_OPCODE_NOP`'s precedent
- A private `{mask, match, handler}` opcode dispatch table in
  `am_cpu.c`, replacing R0004's single `if` — `handle_nop` (pure
  refactor, byte-identical behavior) and `handle_moveq` (new)
- `set_nz_flags` — private helper computing N/Z from a 32-bit result
- ADR-0007, resolving the dispatch-table question R0004 deliberately
  left open
- Host-Side Automated Validation (`test_cpu_moveq`, new file)

### Excluded

- Any instruction besides NOP and MOVEQ
- Any addressing mode that touches memory (MOVEQ is register-only)
- Extension words (MOVEQ has none)
- `AM_CPU_SR_X` — no instruction in this Release touches it
- Odd-`pc` (Address Error) checking — still deferred, unchanged
  posture from R0003/R0004
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — the fetch-decode-execute mechanism and NOP decoding
this Release extends; ADR-0006, whose CPU-level-primitive scope
(never wired into `am_machine_step`) this Release continues without
modification.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0004's frozen state (fetch-decode-execute, NOP, ADR-0006) as the
  concrete constraint this Release builds on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) for MOVEQ's opcode
  encoding, documented effect, and execution time — cross-checked via
  web search against published MC68000 instruction-execution-time
  tables, matching the sourcing discipline established for NOP
- Emu68 (github.com/michalsc/Emu68), secondary cross-check reference
  only, per the policy agreed with the project owner

---

# 7. Outputs

- A private opcode dispatch table in `am_cpu.c`, decoding NOP and
  MOVEQ
- A passing host-side test suite (`test_cpu_moveq`) demonstrating
  correct register targeting, sign-extension at both boundaries,
  correct N/Z/V/C behavior, X and system-byte non-interference,
  determinism, repeatability, non-partial-update on rejection, and
  correct rejection of the `bit8=1` hardware edge case
- `test_cpu_instruction_cycle.c` (R0004) requiring **zero source
  edits** and its 26 existing checks still passing — the concrete
  proof the dispatch-table refactor is behavior-preserving for NOP
- A passing static check confirming no dynamic allocation was
  introduced
- ADR-0007, recording the dispatch-table decision this Release makes

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CCR N/Z/V/C masks, AM_CPU_OPCODE_MOVEQ_MASK/MATCH)

src/machine/
    am_cpu.c      (add dispatch table, handle_nop, handle_moveq, set_nz_flags)

tests/machine/
    test_cpu_moveq.c   (new)

docs/adr/
    0007-opcode-dispatch-table.md
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are explicitly NOT in this list — MOVEQ
touches no memory and introduces no new failure mode beyond the
existing `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.

---

# 9. Acceptance Criteria

R0005 is considered complete when:

- `aminds_machine`, `test_machine_skeleton`, `test_cpu_reset`,
  `test_cpu_instruction_cycle` and `test_cpu_moveq` build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_moveq` passes;
- `test_machine_skeleton`, `test_cpu_reset` and
  `test_cpu_instruction_cycle` continue to pass unchanged (no
  regression);
- `git diff --stat tests/machine/test_cpu_instruction_cycle.c` shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c` and
  `include/aminds/am_machine.h` is empty;
- ADR-0007 is reviewed and accepted by the project owner.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's, R0002's, R0003's and R0004's checks, the new CPU Instruction
Decoding (MOVEQ) test suite (27 individual `[PASS]`/`[FAIL]` lines,
120 total across all suites), and the static allocation check — all
passing. Given a memory image seeded with `MOVEQ #5,D5`, the CPU
deterministically sets D5 to 5, clears V and C, sets N/Z correctly,
leaves every other register and X untouched, and advances PC by
exactly 2 — the first time Aminds has executed an instruction that
actually carries and stores a value, not just consumes a cycle.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_moveq` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (ADR-0007)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0004: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

No instruction besides NOP and MOVEQ. No memory-addressing modes. No
`AM_CPU_SR_X`. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. A natural "second wave" of
MOVEQ-shaped, register-only, simple-flag instructions (CLR, NOT, EXT,
SWAP — deliberately excluded from this Release to respect the
R0004-calibrated size ceiling) is now well-motivated, since the
dispatch table and CCR-flag mechanism this Release proves make them
each a single new table row rather than a new mechanism. The deferred
Raspberry Pi 4 Platform Bring-Up remains an alternative candidate once
the ordered hardware arrives. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0004:

```
releases/
└── R0005_CPU_Instruction_Decoding/
    ├── R0005_CPU_Instruction_Decoding.md   (this document)
    ├── specs/
    │   ├── cpu_dispatch_table.md
    │   ├── moveq_semantics.md
    │   ├── condition_code_register.md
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
