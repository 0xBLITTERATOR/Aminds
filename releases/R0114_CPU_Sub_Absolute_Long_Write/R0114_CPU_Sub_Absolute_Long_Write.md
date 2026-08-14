# Release R0114
## CPU Sub: Absolute Long Write

**Release ID:** R0114
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0114 decodes and executes `SUB.L Dn,(xxx).L` — the write-direction
mirror of R0113's own `SUB.L (xxx).L,Dn`, completing Absolute Long's
`.L` size in both directions. Mirrors ADD's own R0079 establishment
pattern (itself mirroring R0078's own read-direction counterpart).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0113. `MATCH = 0x91B9` (from R0113's own
`0x90B9`, the identical `+0x100` opmode step R0088 first used deriving
`0x9190` from `0x9090`).

**No new ADR is introduced** — the 113th consecutive Release reaching
this determination.

This handler combines R0110's own extension-word-first read-modify-
write ordering (no base register at all) with R0113's own single-
32-bit-read address formula (no sign-extension) — a data-flow-level
composition of two already-proven mechanisms. THREE fallible Memory
operations (address word, destination read, destination write), the
SAME count R0110's own Absolute-Short-write mechanism used.

`tests/machine/test_cpu_sub.c` is **extended in place** with 22 new
tests, adapting ADD's own R0079 test template for SUB's own
subtraction semantics and non-commutative operand order.

All 22 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that reads a 32-bit extension value directly as the
effective address (no sign-extension, no base register at all), reads
the destination's own old 32-bit value from that address, subtracts a
source Dn from it, and writes the difference back to that same
address.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_AL_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_al` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  twenty-one entries)
- Host-Side Automated Validation: 22 new tests / 42 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (xxx).L,Dn` / `SUB.B/W Dn,(xxx).L` (the byte/word waves,
  closing Absolute Long entirely)
- Every other SUB addressing-mode mechanism beyond Absolute Long
  (PC-relative Displacement, PC-relative Indexed, Immediate)
- CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD instruction family's own addressing-
  mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0088 (frozen) — SUB's own read-modify-write write-direction shape and
CCR formula. R0113 (frozen) — SUB's own Absolute Long address-
computation machinery, reused unchanged. R0110 (frozen) — the
extension-word-first ordering for write-direction mechanisms.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 re .` catch-all row's own allowed-ea legend (`L` confirms
  absolute long as a legal destination class too)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,(xxx).L`, including
  correct `pc+=6` advancement, the direct (non-sign-extended) 32-bit
  address, the read-modify-write shape, and a non-collision proof
  against SUB.L (xxx).L,Dn (R0113), SUB.L Dn,(xxx).W (R0110), SUB.L
  Dn,(An) (R0088), SUB.L Dn,Dn (R0011), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 22 new tests / 42 new
  checks (1763 total in this suite)
- SUB's own Absolute Long mechanism now complete at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_al, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_dn_al_opcode() helper, 22 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0114 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0114 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1763 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0113's own 1721 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0114 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- a high-bit-set 32-bit address is confirmed to be used directly, NOT
  sign-extended, on the write direction too;
- a zero address word is confirmed to correctly address address 0;
- full isolation confirms EVERY register is completely untouched — no
  register operand at all;
- both fallible reads plus the fallible write (address word,
  destination read, destination write) are each confirmed
  independently;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (xxx).L,Dn (R0113, the read
  direction sibling), SUB.L Dn,(xxx).W (R0110, the same opmode at a
  different sub-mode), SUB.L Dn,(An) (R0088, the same opmode at a
  different ea-mode), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111
  shape.

---

# 10. Observable Result

Given `SUB.L D1,(0x00000100).L` at `pc=0x10` with `D1=5` and
Memory[0x100..0x103]=12, Memory[0x100..0x103] becomes `7`, `D1` stays
unchanged, and `pc` advances by exactly 6.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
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

As R0001-R0113: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (xxx).L,Dn` / `SUB.B/W Dn,(xxx).L` (byte/word waves). Every
other SUB addressing-mode mechanism beyond Absolute Long. CMP/AND/
OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
(xxx).L,Dn` (Absolute Long's own byte/word read-direction wave,
mirroring ADD's own R0080), followed by `SUB.B/W Dn,(xxx).L` (the
write wave), closing SUB's own Absolute Long mechanism entirely. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0114_CPU_Sub_Absolute_Long_Write/
    ├── R0114_CPU_Sub_Absolute_Long_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_al_semantics.md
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
