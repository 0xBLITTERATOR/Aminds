# Release R0169
## CPU And: Absolute Long, Write Direction

**Release ID:** R0169
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0169 decodes and executes `AND.L Dn,(xxx).L` — the write-direction
mirror of AND.L (xxx).L,Dn (R0168), mirroring ADD's own R0079
establishment pattern. This closes AND's own Absolute Long mechanism
at `.L` size, both directions.

---

# 2. Architectural Rationale

`MATCH = 0xC1B9`, from AND.L (xxx).L,Dn's own R0168 `0xC0B9` via the
established `+0x100` write-opmode step, cross-checked against ADD's
own actual `AM_CPU_OPCODE_ADD_L_DN_AL_MATCH = 0xD1B9`. `MASK = 0xF1FF`
(identical to R0168's own mask, unchanged).

**No new ADR is introduced** — the twenty-sixth consecutive Release in
AND's own fresh sub-streak (46th overall since R0123's own ADR-0008).

Combines R0165's own extension-word-first read-modify-write ordering
with R0168's own single-32-bit-read, no-sign-extension address
computation, confirmed by direct inspection of ADD's own
`handle_add_l_dn_al`. THREE fallible Memory operations (address-word
read, destination read, destination write) — re-verified fresh, not
assumed from the READ direction's own TWO-operation count — the read
and write sharing one bounds check at the same address (the "shared
bounds check" finding, re-confirmed). A7 aliasing NOT APPLICABLE,
re-confirmed for the WRITE direction too.

CCR reuses R0145's own write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 22 new
tests. All 22 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
absolute-address extension via a single big-endian read, reads the old
32-bit value there, ANDs it with the source data register, writes the
result back, and sets N/Z (V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_DN_AL_MASK`/`MATCH` — public constants
- `handle_and_l_dn_al` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and two
  entries)
- Host-Side Automated Validation: 22 new tests / 40 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W (xxx).L,Dn` / `AND.B/W Dn,(xxx).L` (the byte/word wave,
  both directions)
- Every other AND addressing-mode mechanism beyond Absolute Long
  (PC-relative Displacement, PC-relative Indexed, Immediate)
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

R0168 (frozen, AND.L (xxx).L,Dn) — the address-computation shape and
A7 finding. R0165 (frozen, AND.L Dn,(xxx).W) — the extension-word-
first read-modify-write ordering. R0145 (frozen, AND.L Dn,(An)) — the
write-direction shared-bounds-check finding. R0079 (frozen, ADD) — the
Absolute Long write-direction shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_DN_AL_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_dn_al` — the
  Absolute Long write-direction template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `AND.L Dn,(xxx).L`, including
  correct `pc+=6` advancement, no-sign-extension confirmation, and
  non-collision proofs against AND.L (xxx).L,Dn (R0168), AND.L
  Dn,(xxx).W (R0165), AND.L Dn,(An) (R0145), AND.L Dn,Dn (R0016), and
  MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 22 new tests / 40 new
  checks (1598 total in this suite)
- AND's own Absolute Long mechanism 100% complete at `.L` size, both
  directions — the byte/word wave still outstanding

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_dn_al, 1 table row)

tests/machine/
    test_cpu_and.c   (and_l_dn_al_opcode() helper, 22 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0169 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0169 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1598 checks, including R0016's/
  R0019's/R0144-R0168's own 1558 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0169 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- absence of sign-extension is explicitly proven for the WRITE
  direction too;
- A7 aliasing is explicitly confirmed NOT APPLICABLE for the WRITE
  direction;
- all THREE fallible Memory operations (address-word read, destination
  read, destination write) are documented, re-verified fresh (not
  assumed from the READ direction), with the shared-bounds-check
  finding explicitly recorded;
- non-collision is confirmed against AND.L (xxx).L,Dn (R0168), AND.L
  Dn,(xxx).W (R0165), AND.L Dn,(An) (R0145), AND.L Dn,Dn (R0016), and
  MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.L D1,(0x00000100).L` at `pc=0x10` with `D1=0xFF` and
Memory[0x100]=0x0F, Memory[0x100] receives `0x0F`, `D1` remains
unchanged, and `pc` advances by exactly 6.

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

As R0001-R0168: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W (xxx).L,Dn`/`AND.B/W Dn,(xxx).L` (byte/word wave, both
directions). Every other AND addressing-mode mechanism. OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Long now 100% complete
at `.L` size, both directions, the natural candidate is Absolute
Long's own byte/word wave, mirroring ADD's own establishment pattern,
before AND's own addressing-mode surface moves on to PC-relative
Displacement. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0169_CPU_And_Absolute_Long_Write/
    ├── R0169_CPU_And_Absolute_Long_Write.md   (this document)
    ├── specs/
    │   ├── and_dn_al_semantics.md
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
