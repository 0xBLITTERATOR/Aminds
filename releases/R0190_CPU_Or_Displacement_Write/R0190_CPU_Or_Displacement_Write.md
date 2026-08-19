# Release R0190
## CPU Or: Displacement, Write Direction

**Release ID:** R0190
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0190 decodes and executes `OR.L Dn,(d16,An)` — the write-direction
mirror of OR.L (d16,An),Dn (R0189), mirroring AND's own R0157
establishment pattern. This closes OR's own Displacement mechanism at
`.L` size, both directions.

---

# 2. Architectural Rationale

`MATCH = 0x81A8`, from OR.L (d16,An),Dn's own R0189 `0x80A8` via the
established `+0x100` write-opmode step, cross-checked against AND's
own actual `AM_CPU_OPCODE_AND_L_DN_DI_MATCH = 0xC1A8` (from `0xC0A8`).

**No new ADR is introduced** — OR's own fresh sub-streak continues
unbroken since R0177's own re-entry into `<ea>` work.

**EXTENSION-WORD-FIRST READ-MODIFY-WRITE, confirmed by direct
inspection of AND's own `handle_and_l_dn_di`**: the extension word is
read FIRST (fallible operation #1), the effective address is computed,
THEN the destination is read (fallible operation #2) and written
(fallible operation #3) at that same address. **THREE FALLIBLE MEMORY
OPERATIONS — A GENUINELY NEW COUNT FOR OR**, different from every
prior mechanism's own two-operation write shape (Address Register
Indirect/Postincrement/Predecrement write directions all had exactly
two). On ANY failure, `cpu` is completely unmodified and `pc` is NOT
advanced.

CCR reuses OR.L Dn,(An)'s own R0178 write-direction formula unchanged.
No A7 exception.

`tests/machine/test_cpu_or.c` is **extended in place** with 22 new
tests. All 22 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 16-bit
displacement extension word, sign-extends it, adds it to the
destination address register to compute the effective address, reads
the old value there, ORs it with the source data register, writes the
result back, and sets N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_DN_DI_MASK`/`MATCH` — public constants
- `handle_or_l_dn_di` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and
  thirty-three entries)
- Host-Side Automated Validation: 22 new tests / 44 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.B/W (d16,An),Dn` / `OR.B/W Dn,(d16,An)` (the byte/word wave,
  both directions)
- Every other OR addressing-mode mechanism beyond Displacement
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0189 (frozen, OR.L (d16,An),Dn) — the read-direction CCR formula.
R0178 (frozen, OR.L Dn,(An)) — the write-direction shared-bounds-
check finding. R0157 (frozen, AND.L Dn,(d16,An)) — the Displacement
write-direction extension-word-first read-modify-write shape, reused
directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DN_DI_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_dn_di` — the
  Displacement write-direction template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L Dn,(d16,An)`,
  including correct `pc+=4` advancement, and non-collision proofs
  against OR.L (d16,An),Dn (R0189), OR.L Dn,(An) (R0178), OR.L
  Dn,Dn (R0016), and DIVU.W's own opmode-011 shape
- `tests/machine/test_cpu_or.c` extended with 22 new tests / 44 new
  checks (889 total in this suite)
- OR's own Displacement mechanism 100% complete at `.L` size, both
  directions — the byte/word wave still outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_dn_di, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_dn_di_opcode() helper, 22 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0190 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0190 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (889 checks, including R0016's/R0019's/
  R0177-R0189's own 845 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0190 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the destination role, in both privilege
  modes;
- all THREE fallible Memory operations (extension word, destination
  read, destination write) are documented, with the shared-bounds-
  check finding explicitly recorded rather than silently assumed;
- non-collision is confirmed against OR.L (d16,An),Dn (R0189), OR.L
  Dn,(An) (R0178), OR.L Dn,Dn (R0016), and DIVU.W's own opmode-011
  shape.

---

# 10. Observable Result

Given `OR.L D1,(8,A0)` at `pc=0x10` with `A0=0x100`,
`D1=0x0F000F00`, and Memory[0x108..0x10B]=0x00F000F0,
Memory[0x108..0x10B] receives `0x0FF00FF0`, `D1` remains unchanged,
and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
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

As R0001-R0189: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.B/W (d16,An),Dn` / `OR.B/W Dn,(d16,An)` (byte/word wave, both
directions). Every other OR addressing-mode mechanism. EOR's own
`<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Displacement's own byte/word wave, mirroring AND's own R0158-R0159
pattern, before OR's own addressing-mode surface moves on to Indexed.
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0190_CPU_Or_Displacement_Write/
    ├── R0190_CPU_Or_Displacement_Write.md   (this document)
    ├── specs/
    │   ├── or_dn_di_semantics.md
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
