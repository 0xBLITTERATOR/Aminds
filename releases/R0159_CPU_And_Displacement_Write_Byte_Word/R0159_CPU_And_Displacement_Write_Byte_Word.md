# Release R0159
## CPU And: Displacement, Byte/Word, Write Direction

**Release ID:** R0159
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0159 decodes and executes `AND.B Dn,(d16,An)` and `AND.W Dn,(d16,An)`
— Displacement's own byte/word wave, WRITE direction, completing the
mechanism ADD's own R0071 bundled into a single Release but which
AND's own fresh sub-streak has consistently split by direction at
every prior mechanism (R0146/R0147, R0150/R0151, R0154/R0155,
R0158/R0159 here). With this Release, AND's own Displacement
mechanism is 100% complete at every size and direction.

---

# 2. Architectural Rationale

From R0158's own byte/word read-direction `MATCH = 0xC028`/`0xC068`,
the write direction is at the established `+0x100` opmode step
(`MATCH = 0xC128`/`0xC168`) — cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_DI_MATCH = 0xD128` /
`AM_CPU_OPCODE_ADD_W_DN_DI_MATCH = 0xD168`.

**No new ADR is introduced** — the sixteenth consecutive Release in
AND's own fresh sub-streak (36th overall since R0123's own ADR-0008).

**EXTENSION-WORD-FIRST READ-MODIFY-WRITE AT NARROW WIDTH, confirmed by
direct inspection of ADD's own `handle_add_b_dn_di`/`handle_add_w_dn_di`**:
combines R0157's own `.L`-size three-fallible-operation shape
(extension word, destination read, destination write) with R0147's
own narrow-width write-direction idiom. NO A7 exception at either
size, re-confirmed independently for the WRITE direction — not merely
assumed to transfer from R0158's own READ-direction finding.

THREE fallible Memory operations per size (extension word, destination
read, destination write), sharing one bounds check at the destination
address (the "shared bounds check" finding, re-confirmed). CCR reuses
R0147's own byte/word write-direction formula unchanged.

`tests/machine/test_cpu_and.c` is **extended in place** with 41 new
tests. All 41 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
displacement extension word, sign-extend it, add it to the destination
address register to compute the effective address, read the old
byte/word value there, AND it with the low byte/word of the source
data register, write the result back, and set N/Z (V/C unconditionally
cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_DN_DI_MASK`/`MATCH` — public constants
- `handle_and_b_dn_di`, `handle_and_w_dn_di` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  eighty-eight entries)
- Host-Side Automated Validation: 41 new tests / 88 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- Indexed and every other AND addressing-mode mechanism beyond
  Displacement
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

R0158 (frozen, AND.B/W (d16,An),Dn) — the read-direction A7 finding.
R0157 (frozen, AND.L Dn,(d16,An)) — the `.L`-size three-fallible-
operation ordering. R0147 (frozen, AND.B/W Dn,(An)) — the narrow-width
write-direction read-modify-write idiom. R0071 (frozen, ADD) — the
Displacement byte/word write-direction shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DN_DI_MASK`/
  `MATCH`/`AM_CPU_OPCODE_ADD_W_DN_DI_MASK`/`MATCH` and
  `src/machine/am_cpu.c`'s own `handle_add_b_dn_di`/
  `handle_add_w_dn_di` — the Displacement byte/word write-direction
  template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B Dn,(d16,An)` and
  `AND.W Dn,(d16,An)`, including correct `pc+=4` advancement, and
  non-collision proofs against AND.L Dn,(d16,An) (R0157), AND.B/W
  (d16,An),Dn (R0158), AND.B/W Dn,(An) (R0147), AND.B/W Dn,Dn (R0019),
  the sibling byte/word row, and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 41 new tests / 88 new
  checks (1055 total in this suite)
- AND's own Displacement mechanism 100% complete at every size and
  direction — the FOURTH of AND's own ten mechanisms to reach that
  full state

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DN_DI / AND_W_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_dn_di, handle_and_w_dn_di, 2 table
                    rows)

tests/machine/
    test_cpu_and.c   (and_b_dn_di_opcode()/and_w_dn_di_opcode()
                       helpers, 41 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0159 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0159 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1055 checks, including R0016's/
  R0019's/R0144-R0158's own 967 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0159 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the destination role at byte size in both
  privilege modes, and in supervisor mode at word size;
- all THREE fallible Memory operations per size (extension word,
  destination read, destination write) are documented, with the
  shared-bounds-check finding explicitly recorded;
- non-collision is confirmed against AND.L Dn,(d16,An) (R0157), AND.B/W
  (d16,An),Dn (R0158), AND.B/W Dn,(An) (R0147), AND.B/W Dn,Dn (R0019),
  the sibling byte/word row, and MULU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `AND.B D1,(8,A0)` at `pc=0x10` with `A0=0x100`, `D1=0xFF`, and
Memory[0x108]=0x0F, Memory[0x108] receives `0x0F`, `D1` remains
unchanged, and `pc` advances by exactly 4.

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

As R0001-R0158: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Indexed and every other AND addressing-mode mechanism. OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Displacement now 100% complete
at every size and direction, the natural candidate is AND's own FIFTH
addressing-mode mechanism, Indexed, mirroring ADD's own
R0072-R0074/SUB's own R0105-R0108/CMP's own R0132-R0133 establishment
pattern. The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0159_CPU_And_Displacement_Write_Byte_Word/
    ├── R0159_CPU_And_Displacement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_dn_di_semantics_bw.md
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
