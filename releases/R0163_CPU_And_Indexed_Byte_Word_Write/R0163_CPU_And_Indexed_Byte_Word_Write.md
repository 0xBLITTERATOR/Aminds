# Release R0163
## CPU And: Indexed, Byte/Word, Write Direction

**Release ID:** R0163
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0163 decodes and executes `AND.B Dn,(d8,An,Xn)` and
`AND.W Dn,(d8,An,Xn)` — the write-direction mirror of R0162's own
Indexed byte/word read direction, mirroring ADD's own R0074/SUB's own
R0107-R0108 pattern. This closes AND's own Indexed mechanism at every
size and direction — the FIFTH of AND's own ten addressing-mode
mechanisms to reach that full state.

---

# 2. Architectural Rationale

From R0162's own byte/word READ-direction `MATCH = 0xC030`/`0xC070`,
write is opmode `100`/`101` (`MATCH = 0xC130`/`0xC170`) via the
established `+0x100` write-opmode step, cross-checked against ADD's
own actual `AM_CPU_OPCODE_ADD_B_DN_IX_MATCH = 0xD130` /
`AM_CPU_OPCODE_ADD_W_DN_IX_MATCH = 0xD170`.

**No new ADR is introduced** — the twentieth consecutive Release in
AND's own fresh sub-streak (40th overall since R0123's own ADR-0008).

Combines R0159's own byte/word write-direction three-fallible-
operation extension-word-first read-modify-write shape with R0160's
own brief-extension-word index-decode formula, confirmed by direct
inspection of ADD's own `handle_add_b_dn_ix`/`handle_add_w_dn_ix`.
THREE fallible Memory operations per size (extension word, destination
read, destination write), the read and write sharing one bounds check
at the same address (the "shared bounds check" finding, re-confirmed).
NO A7 exception at either size, for either the base or the index
role — Indexed has no auto-modify side effect at all, re-confirmed
explicitly for the WRITE direction too, per ADD's own R0074 finding.

CCR reuses R0147's own byte/word write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 48 new
tests. All 48 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a brief
index extension word, decode the index register/type/size and the
8-bit displacement, compute the effective address as base + index +
displacement, read the old byte/word value there, AND it with the
source data register's own low byte/word, write the result back, and
set N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_IX_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_DN_IX_MASK`/`MATCH` — public constants
- `handle_and_b_dn_ix`, `handle_and_w_dn_ix` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  ninety-four entries)
- Host-Side Automated Validation: 48 new tests / 91 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- Every other AND addressing-mode mechanism beyond Indexed (Absolute
  Short, Absolute Long, PC-relative Displacement, PC-relative Indexed,
  Immediate)
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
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

R0162 (frozen, AND.B/W (d8,An,Xn),Dn) — the byte/word read-direction
shape and A7 finding. R0159 (frozen, AND.B/W Dn,(d16,An)) — the
byte/word write-direction three-fallible-operation ordering. R0160
(frozen, AND.L (d8,An,Xn),Dn) — the index-decode formula. R0074
(frozen, ADD)/R0107-R0108 (frozen, SUB) — the Indexed byte/word write-
direction shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DN_IX_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_DN_IX_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_dn_ix`/
  `handle_add_w_dn_ix` — the Indexed byte/word write-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B Dn,(d8,An,Xn)` and
  `AND.W Dn,(d8,An,Xn)`, including correct `pc+=4` advancement, and
  non-collision proofs against AND.L Dn,(d8,An,Xn) (R0161), AND.L
  Dn,(An) (R0145), AND.L Dn,Dn (R0016), each other, and MULU.W's own
  opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 48 new tests / 91 new
  checks (1311 total in this suite)
- *** AND's own Indexed mechanism reaches 100% COMPLETION at every
  size and direction — the FIFTH of AND's own ten addressing-mode
  mechanisms to reach that full state. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DN_IX / AND_W_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_dn_ix, handle_and_w_dn_ix, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_dn_ix_opcode()/and_w_dn_ix_opcode()
                       helpers, 48 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0163 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0163 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1311 checks, including R0016's/
  R0019's/R0144-R0162's own 1220 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0163 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of any A7 byte-size stack-alignment exception is explicitly
  confirmed at both roles and both sizes for the WRITE direction;
- all THREE fallible Memory operations (extension word, destination
  read, destination write) are documented, with the shared-bounds-
  check finding explicitly recorded;
- non-collision is confirmed against AND.L Dn,(d8,An,Xn) (R0161),
  AND.L Dn,(An) (R0145), AND.L Dn,Dn (R0016), each other, and MULU.W's
  own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B D1,(4,A0,D2.L)` at `pc=0x10` with `A0=0x100`, `D2=8`,
`D1=0xFF`, and Memory[0x10C]=0x0F, Memory[0x10C] receives `0x0F`, `D1`
remains unchanged, and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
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

As R0001-R0162: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other AND addressing-mode mechanism (Absolute Short, Absolute
Long, PC-relative Displacement, PC-relative Indexed, Immediate).
OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB/
non-CMP instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With AND's own Indexed mechanism now
100% complete at every size and direction, the natural candidate is
AND's own sixth addressing-mode mechanism, Absolute Short, mirroring
MOVE's/ADD's own establishment pattern. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0163_CPU_And_Indexed_Byte_Word_Write/
    ├── R0163_CPU_And_Indexed_Byte_Word_Write.md   (this document)
    ├── specs/
    │   ├── and_dn_ix_semantics_bw.md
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
