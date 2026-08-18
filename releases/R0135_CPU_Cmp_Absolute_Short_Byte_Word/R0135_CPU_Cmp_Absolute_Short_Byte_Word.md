# Release R0135
## CPU Cmp: Absolute Short, Byte/Word

**Release ID:** R0135
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0135 decodes and executes `CMP.B (xxx).W,Dn` and `CMP.W (xxx).W,Dn`
— Absolute Short's own byte/word wave, bundled into one Release as
CMP's own structural guarantee. This closes CMP's own Absolute Short
mechanism, the SIXTH of CMP's own ten mechanisms to reach 100%
completion.

---

# 2. Architectural Rationale

Same opmode-weight step used at every prior CMP mechanism's own
byte/word wave: from `.L`'s own opmode `010` (`MATCH = 0xB0B8`,
R0134), byte is opmode `000` (`MATCH = 0xB038`, step `-0x80`) and word
is opmode `001` (`MATCH = 0xB078`, step `-0x40`). `MASK = 0xF1FF`
unchanged (the register field `000` still selects Absolute Short
regardless of the opmode field).

**No new ADR is introduced** — the 12th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

Reuses R0134's own Absolute Short sign-extended address-computation
machinery verbatim, narrowed to byte/word reads exactly as R0125/
R0127/R0129/R0131/R0133 narrowed their own `.L` predecessors. CCR
reuses CMP.B/W (An),Dn's own R0125 formula (N/Z/V/C from the
narrow-width result; X never touched).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 29 new
tests (53 new checks).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; CMP's
own only direction) that each fetch a 16-bit extension word,
sign-extend it to a 32-bit effective address, read a narrow value from
Memory, compute destination-minus-source purely to set N/Z/V/C at the
narrow width, and store the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_AW_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_AW_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_aw_dn`, `handle_cmp_w_aw_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  fifty-two entries)
- Host-Side Automated Validation: 29 new tests / 53 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- Every other CMP addressing-mode mechanism beyond Absolute Short
  (already established at `.L` via R0134; byte/word closes it here)
- AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB instruction family's own
  addressing-mode support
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

R0134 (frozen, CMP.L (xxx).W,Dn) — the Absolute Short
address-computation machinery, reused directly. R0125 (frozen,
CMP.B/W (An),Dn) — the narrow-width CCR formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_CMP_L_AW_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_cmp_l_aw_dn` —
  reused directly as the byte/word narrowing template

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B (xxx).W,Dn` and
  `CMP.W (xxx).W,Dn`, including correct `pc+=4` advancement, correct
  sign-extension of the 16-bit absolute address, and non-collision
  proofs against CMP.L (xxx).W,Dn (R0134), CMP.B/W (An),Dn (R0125),
  and each other
- `tests/machine/test_cpu_cmp.c` extended with 29 new tests / 53 new
  checks (762 total in this suite)
- CMP's own Absolute Short mechanism 100% complete — the SIXTH of ten

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B_AW_DN, CMP_W_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_aw_dn, handle_cmp_w_aw_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_aw_opcode(), cmp_w_aw_opcode() helpers,
                       29 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0135 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0135 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (762 checks, including R0012's-R0134's
  own 709 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0135 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension is confirmed independently at each size;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- non-collision is confirmed against CMP.L (xxx).W,Dn (R0134),
  CMP.B/W (An),Dn (R0125), and, for `.W`, the sibling `.B` shape.

---

# 10. Observable Result

Given `CMP.B (0x100).W,D1` at `pc=0x10` with `D1=8` and Memory[0x100]=4,
`D1` remains `8` (unchanged), `Z` is clear (8 ≠ 4), `N` is clear, and
`pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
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
  Target Not Applicable to this Release; see `tests/README.md` for a
  candid note on one test-authoring bug caught and fixed during this
  gate)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0134: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). Every other CMP
addressing-mode mechanism beyond Absolute Short (now 100% complete).
AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is CMP's own
SEVENTH mechanism, Absolute Long (`CMP.L (xxx).L,Dn`-style addressing
applied to CMP's own forward comparison role), mirroring ADD's/SUB's
own establishment pattern at that mechanism. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0135_CPU_Cmp_Absolute_Short_Byte_Word/
    ├── R0135_CPU_Cmp_Absolute_Short_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_aw_dn_semantics_bw.md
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
