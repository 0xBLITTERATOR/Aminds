# Release R0241
## CPU Program Control: LEA <ea>,An (Load Effective Address)

**Release ID:** R0241
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0241 decodes and executes `LEA <ea>,An` across all seven of its own
valid "control" addressing submodes: Address Register Indirect (AI),
Displacement (DI), Indexed (IX), Absolute Short (AW), Absolute Long
(AL), PC-relative Displacement (PCDI), and PC-relative Indexed (PCIX).

**This is the FIRST genuinely new instruction family since ADDQ/SUBQ
opened at R0225**, and the second Release executed under Francesco's
CPU Architecture Release Optimization Protocol. LEA computes an
effective address and stores it directly into an address register —
it NEVER reads or writes the destination through Memory, and NEVER
touches the CCR at all (not even N/Z), the first instruction in this
project's own history with zero CCR effect.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: seven more table rows.
Per the Release Optimization Protocol, LEA is treated as its own
isolated release (new architecture — a new instruction shape with no
CCR effect and no destination Memory access), but its seven addressing
submodes are batched into that one release, since each submode's own
address-computation formula is already fully proven elsewhere in this
codebase and LEA introduces no new addressing-mode machinery of its
own: AI reuses R0230's shape, DI reuses R0236's, IX reuses R0238's,
AW/AL reuse R0240's, and PCDI/PCIX reuse MOVE's own R0053/R0055
PC-relative establishment (`cpu->pc + 2`, the address of the extension
word itself, as the base — re-confirmed by direct inspection of
`handle_move_l_pcdi_dn`/`handle_move_l_pcix_dn`, not assumed).

Encoding `0100 aaa 111 mmm rrr` — `aaa` (bits 11-9) is the destination
address register, the fixed `111` at bits 8-6 is LEA's own opmode
field, `mmm rrr` is the source `<ea>`. Cross-checked against two
well-known real-hardware opcode values: `LEA (A0),A0 = 0x41D0` and
`LEA (xxx).W,A0 = 0x41F8` — both match this derivation exactly.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for LEA's own seven new opcode
values and the `0100`-prefixed opcode space generally. Found ZERO
existing constants or handlers in this range — LEA is genuinely
untouched territory, and no other `0100`-prefixed instruction (NEGX,
CLR, NEG, NOT, TST, JSR, JMP, MOVEM, LINK, UNLK, TRAP, RTS, RTE, CHK)
is implemented in this project yet, so no cross-mnemonic exclusion
regression is possible or necessary at this time.

`tests/machine/test_cpu_lea.c` is a **new file**, mirroring the
"new mnemonic, new file" precedent every prior first-Release-of-a-
mnemonic has followed.

---

# 3. Engineering Goal

Extend the opcode dispatch table with seven handlers that each compute
an effective address from their own already-proven per-submode formula
and store the result directly into the destination address register
via `write_address_register` — with no destination Memory access and
no CCR effect at all.

---

# 4. Scope

### Included

- Seven new `AM_CPU_OPCODE_LEA_{AI,DI,IX,AW,AL,PCDI,PCIX}_MASK`/`MATCH`
  constant pairs
- Seven new private handlers: `handle_lea_{ai,di,ix,aw,al,pcdi,pcix}`
- Seven new table rows in `k_opcode_table`
- New file `tests/machine/test_cpu_lea.c`, new `test_cpu_lea`
  executable (CMakeLists.txt)
- Host-Side Automated Validation: 45 checks across 27 tests

### Excluded

- `PEA` (Push Effective Address) — a related but structurally distinct
  instruction (writes to the stack, not a register; requires the
  Predecrement-to-SP machinery this project's own stack-operation
  instructions already use) — a natural next Release, not this one
- Dn/An-direct, Postincrement, Predecrement, and Immediate as a LEA
  source — permanently invalid on real hardware, no MASK/MATCH defined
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

R0230/R0236/R0238/R0240 (frozen) — the AI/DI/IX/AW/AL address-
computation formulas, reused unchanged. R0053/R0055 (frozen) — MOVE's
own PC-relative Displacement/Indexed establishment, reused unchanged
for PCDI/PCIX's own base.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0240's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- `handle_move_l_pcdi_dn`'s/`handle_move_l_pcix_dn`'s own R0053/R0055
  source, consulted directly to confirm the PC-relative base rather
  than assumed
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope (isolated-but-batched)

---

# 7. Outputs

- Seven new table entries correctly decoding `LEA <ea>,An` across all
  seven valid control addressing submodes, confirmed to touch no CCR
  bit at all and no destination Memory access
- `tests/machine/test_cpu_lea.c` — new file, 45 checks across 27 tests
- All other pre-R0241 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 7 LEA opcode constant pairs)

src/machine/
    am_cpu.c      (add 7 handlers, 7 table rows)

tests/machine/
    test_cpu_lea.c   (NEW FILE)

CMakeLists.txt   (new test_cpu_lea executable, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0241 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0241 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the new `test_cpu_lea` (45 total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0241 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the SR is bit-for-bit unchanged after
  execution, with every flag deliberately poisoned beforehand;
- a dedicated test confirms A7 aliases correctly to usp/ssp in BOTH
  its possible roles (as a source register, read-only; as the
  destination register, write-only) in the appropriate privilege mode;
- a dedicated test confirms the PC-relative base is the address of the
  extension word itself, not the opcode address;
- dedicated regressions confirm each submode's own real opcode still
  decodes through its own handler when a sibling submode's opcode is
  also present in the table.

### Note: zero test-authoring bugs

Every test address was chosen from a pre-planned, sequential range
BEFORE any test was written. All checks passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus the new suite's own total, all
passing. Given `A0 = 0x200`, `LEA (4,A0),A1` writes `0x204` directly
into `A1`, leaves `A0` and the entire SR completely unchanged, and
advances `pc` by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_lea` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; scope determined
  per the Release Optimization Protocol — isolated instruction family,
  batched submodes)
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

PEA. Every other `0100`-prefixed instruction. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include PEA (closely
related to LEA), the Shift/Rotate family, MULU/MULS/DIVU/DIVS, bit
manipulation (BTST/BCHG/BCLR/BSET), or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0241_CPU_Lea/
    ├── R0241_CPU_Lea.md
    ├── specs/
    │   ├── lea_semantics.md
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
