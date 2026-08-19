# Release R0161
## CPU And: Indexed, Write Direction

**Release ID:** R0161
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0161 decodes and executes `AND.L Dn,(d8,An,Xn)` — the write-direction
mirror of AND.L (d8,An,Xn),Dn (R0160), mirroring ADD's own R0073/SUB's
own R0106 establishment pattern. This closes AND's own Indexed
mechanism at `.L` size, both directions.

---

# 2. Architectural Rationale

`MATCH = 0xC1B0`, from AND.L (d8,An,Xn),Dn's own R0160 `0xC0B0` via the
established `+0x100` write-opmode step, cross-checked against ADD's
own actual `AM_CPU_OPCODE_ADD_L_DN_IX_MATCH = 0xD1B0` (from `0xD0B0`).

**No new ADR is introduced** — the eighteenth consecutive Release in
AND's own fresh sub-streak (38th overall since R0123's own ADR-0008).

Combines R0157's own `.L`-size three-fallible-operation extension-
word-first read-modify-write shape with R0160's own brief-extension-
word index-decode formula, confirmed by direct inspection of ADD's
own `handle_add_l_dn_ix`. THREE fallible Memory operations (extension
word, destination read, destination write), the read and write
sharing one bounds check at the same address (the "shared bounds
check" finding, re-confirmed). A7 aliasing NOT APPLICABLE to the base
role; APPLICABLE to the index role, re-confirmed independently for the
WRITE direction too.

CCR reuses AND.L Dn,(An)'s own R0145 write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 25 new
tests. All 25 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a brief
index extension word, decodes the index register/type/size and the
8-bit displacement, computes the effective address as base + index +
displacement, reads the old value there, ANDs it with the source data
register, writes the result back, and sets N/Z (V/C unconditionally
cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_DN_IX_MASK`/`MATCH` — public constants
- `handle_and_l_dn_ix` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and ninety
  entries)
- Host-Side Automated Validation: 25 new tests / 47 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W (d8,An,Xn),Dn` / `AND.B/W Dn,(d8,An,Xn)` (the byte/word
  wave, both directions)
- Every other AND addressing-mode mechanism beyond Indexed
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

R0160 (frozen, AND.L (d8,An,Xn),Dn) — the read-direction index-decode
shape and A7 finding. R0157 (frozen, AND.L Dn,(d16,An)) — the
`.L`-size three-fallible-operation ordering. R0145 (frozen, AND.L
Dn,(An)) — the write-direction shared-bounds-check finding. R0073
(frozen, ADD)/R0106 (frozen, SUB) — the Indexed write-direction shape,
reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_DN_IX_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_dn_ix` — the
  Indexed write-direction template, confirmed by direct inspection
  this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L Dn,(d8,An,Xn)`,
  including correct `pc+=4` advancement, and non-collision proofs
  against AND.L (d8,An,Xn),Dn (R0160), AND.L Dn,(An) (R0145), AND.L
  Dn,Dn (R0016), and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 25 new tests / 47 new
  checks (1144 total in this suite)
- AND's own Indexed mechanism 100% complete at `.L` size, both
  directions — the byte/word wave still outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_dn_ix, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_dn_ix_opcode() helper, 25 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0161 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0161 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1144 checks, including R0016's/
  R0019's/R0144-R0160's own 1097 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0161 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed independently at both the base role (NOT
  APPLICABLE) and the index role (APPLICABLE, both privilege modes)
  for the WRITE direction;
- all THREE fallible Memory operations (extension word, destination
  read, destination write) are documented, with the shared-bounds-
  check finding explicitly recorded;
- non-collision is confirmed against AND.L (d8,An,Xn),Dn (R0160),
  AND.L Dn,(An) (R0145), AND.L Dn,Dn (R0016), and MULU.W's own
  opmode-011 shape.

---

# 10. Observable Result

Given `AND.L D1,(4,A0,D2.L)` at `pc=0x10` with `A0=0x100`, `D2=8`,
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

As R0001-R0160: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W (d8,An,Xn),Dn` / `AND.B/W Dn,(d8,An,Xn)` (byte/word wave,
both directions). Every other AND addressing-mode mechanism. OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Indexed now 100% complete at
`.L` size, both directions, the natural candidate is Indexed's own
byte/word wave, mirroring ADD's own R0074/SUB's own R0107-R0108
pattern, before AND's own addressing-mode surface moves on to Absolute
Short. The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0161_CPU_And_Indexed_Write/
    ├── R0161_CPU_And_Indexed_Write.md   (this document)
    ├── specs/
    │   ├── and_dn_ix_semantics.md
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
