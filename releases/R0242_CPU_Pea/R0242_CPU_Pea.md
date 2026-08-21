# Release R0242
## CPU Program Control: PEA <ea> (Push Effective Address)

**Release ID:** R0242
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0242 decodes and executes `PEA <ea>` across all seven of its own
valid "control" addressing submodes: Address Register Indirect (AI),
Displacement (DI), Indexed (IX), Absolute Short (AW), Absolute Long
(AL), PC-relative Displacement (PCDI), and PC-relative Indexed (PCIX)
— the exact same seven submodes LEA (R0241) computes, but PEA pushes
the result onto the current stack (A7) instead of storing it into an
arbitrary An.

**This Release is the union of two already-proven mechanisms**: LEA's
own R0241 address-computation formulas (reused byte-for-byte
unchanged) and BSR's own R0022 stack-push discipline (reused
unchanged) — a textbook case for the CPU Architecture Release
Optimization Protocol's own "batch aggressively when patterns are
proven" principle, since PEA introduces genuinely new architecture
(the composition itself, and one new failure class) but every one of
its own building blocks was already independently validated.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: seven more table rows.
Encoding `0100 1000 01 mmm rrr` — unlike LEA's own `aaa` destination
field, PEA has NO destination-register field at all (the destination
is always A7), so ten bits are fixed rather than LEA's own seven.
Cross-checked against the well-known real-hardware opcode value
`PEA (A0) = 0x4850` — matches this derivation exactly.

Each handler's own address computation is reused byte-for-byte from
its corresponding `handle_lea_*` R0241 handler. The push itself reuses
`handle_bsr`'s own R0022 discipline exactly: `am_cpu_get_a7`/
`am_cpu_set_a7` (not `read_address_register`/`write_address_register`
— A7 is always the CURRENT stack pointer, with no register-number
field to extract), decrement by 4 BEFORE the write, commit the new A7
only AFTER a successful `am_memory_write32`.

**A genuinely new failure class this Release introduces**: unlike
every LEA submode (which can only fail at its own extension-word read,
if any), PEA can ALSO fail at the push itself (an out-of-range new
stack address) — the first time a "destination write" failure mode
applies to an instruction whose destination is always A7 rather than
an arbitrary operand. A dedicated test confirms this failure leaves
`cpu` completely unchanged, A7 included (not decremented).

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for PEA's own seven new opcode
values. Found ZERO existing constants or handlers in this range.

`tests/machine/test_cpu_pea.c` is a **new file**, mirroring the
"new mnemonic, new file" precedent every prior first-Release-of-a-
mnemonic has followed (most recently R0241's own `test_cpu_lea.c`).

---

# 3. Engineering Goal

Extend the opcode dispatch table with seven handlers that each compute
an effective address from their own already-proven per-submode formula
(reused unchanged from LEA's own R0241 handlers) and push the result
onto A7's own current stack using BSR's own R0022 push discipline.

---

# 4. Scope

### Included

- Seven new `AM_CPU_OPCODE_PEA_{AI,DI,IX,AW,AL,PCDI,PCIX}_MASK`/
  `MATCH` constant pairs
- Seven new private handlers: `handle_pea_{ai,di,ix,aw,al,pcdi,pcix}`
- Seven new table rows in `k_opcode_table`
- New file `tests/machine/test_cpu_pea.c`, new `test_cpu_pea`
  executable (CMakeLists.txt)
- Host-Side Automated Validation: 42 checks across 25 tests

### Excluded

- Every other `0100`-prefixed instruction (NEGX, CLR, NEG, NOT, TST,
  JSR, JMP, MOVEM, LINK, UNLK, TRAP, RTS, RTE, CHK) — entirely
  unscoped, no Gate 0 research done on any of them yet
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0241 (frozen) — every one of LEA's own seven address-computation
formulas, reused unchanged. R0022 (frozen) — BSR's own stack-push
discipline (`am_cpu_get_a7`/`am_cpu_set_a7`, decrement-before-write,
commit-only-after-success), reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0241's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- `handle_lea_ai`'s/`handle_lea_di`'s/`handle_lea_ix`'s/
  `handle_lea_aw`'s/`handle_lea_al`'s/`handle_lea_pcdi`'s/
  `handle_lea_pcix`'s own R0241 source, consulted directly for each
  submode's own address-computation formula
- `handle_bsr`'s own R0022 source, consulted directly for the push
  discipline rather than assumed
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Seven new table entries correctly decoding `PEA <ea>` across all
  seven valid control addressing submodes
- `tests/machine/test_cpu_pea.c` — new file, 42 checks across 25 tests
- All other pre-R0242 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 7 PEA opcode constant pairs)

src/machine/
    am_cpu.c      (add 7 handlers, 7 table rows)

tests/machine/
    test_cpu_pea.c   (NEW FILE)

CMakeLists.txt   (new test_cpu_pea executable, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0242 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0242 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the new `test_cpu_pea` (42 total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0242 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the entire CCR is bit-for-bit unchanged;
- a dedicated test confirms a push failure (out-of-range new stack
  address) leaves `cpu` completely unchanged, A7 NOT decremented — the
  genuinely new failure class this Release introduces;
- a dedicated test confirms `PEA (A7)` correctly reads A7's own OLD
  value as the source before independently decrementing A7 as the
  destination stack pointer;
- dedicated regressions confirm each submode's own real opcode still
  decodes through its own handler when a sibling submode's opcode is
  also present in the table.

### Note: zero test-authoring bugs

Every test address was chosen from a pre-planned, sequential range,
with the stack pointer itself deliberately kept in its own separate
range from every opcode/extension-word address, BEFORE any test was
written. All checks passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus the new suite's own total, all
passing. Given `A0 = 0x204` and `usp = 0x300`, `PEA (A0)` writes
`0x204` to address `0x2FC` and sets `usp = 0x2FC`, leaving `A0` and
the entire SR completely unchanged, advancing `pc` by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_pea` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; scope determined
  per the Release Optimization Protocol — union of two proven
  mechanisms, batched submodes)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other `0100`-prefixed instruction. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include the
Shift/Rotate family, MULU/MULS/DIVU/DIVS, bit manipulation
(BTST/BCHG/BCLR/BSET), or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0242_CPU_Pea/
    ├── R0242_CPU_Pea.md
    ├── specs/
    │   ├── pea_semantics.md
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
