# Release R0142
## CPU Cmp: Immediate

**Release ID:** R0142
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0142 decodes and executes `CMP.L #imm,Dn` — CMP's own TENTH and FINAL
addressing-mode mechanism, Immediate, mirroring ADD's own R0085/SUB's
own R0121 establishment pattern. Scoped to `.L` only, CMP's own ONLY
direction (no Immediate destination form exists for any instruction on
real hardware).

---

# 2. Architectural Rationale

Register field `100` (one more than PC-relative Indexed's own `011`).
`MASK = 0xF1FF` unchanged. `MATCH = 0xB0BC`, one more than R0140's own
`0xB0BB`, reused directly from ADD's own R0085 finding
(`AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`).

**No new ADR is introduced** — the 19th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**ONLY ONE FALLIBLE OPERATION — the single biggest structural
simplification of this mechanism**, confirmed by direct inspection of
ADD's own `handle_add_l_imm_dn`: the immediate value is read directly
from `pc+2` and used AS the comparison operand; there is no separate
effective-address computation or second Memory read at all, unlike
every other mechanism R0124-R0141 (all of which had TWO fallible
operations). `.L` reads 4 bytes, `pc += 6`. CCR reuses CMP.L (An),Dn's
own R0124 formula unchanged. No base address register, no index
register, nothing to alias A7 against at all — the simplest mechanism
in CMP's own entire surface.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 16 new
tests, including misdecode-regression checks against SIX sibling
mechanisms (PC-relative Indexed, PC-relative Displacement, Absolute
Long, Address Register Indirect, Dn,Dn, and CMPA) since Immediate is
the last row added to the mode-`111` register-field ladder. All 16
passed on the first full build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's
own only direction) that reads a 32-bit immediate value directly from
`pc+2`, computes destination-minus-source purely to set N/Z/V/C, and
stores the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_IMM_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_imm_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  sixty-two entries)
- Host-Side Automated Validation: 16 new tests / 30 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism,
  and Immediate has no destination form for any instruction)
- `CMP.B/W #imm,Dn` (the byte/word wave)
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

R0124 (frozen, CMP) — the CCR formula and CMP's own permanent
no-write-direction structural fact. R0085 (frozen, ADD)/R0121 (frozen,
SUB) — the single-fallible-read Immediate shape and the `0xF1FF` MASK
with register-field `100`, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_IMM_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_imm_dn` — the
  Immediate address-computation template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L #imm,Dn`, including
  correct `pc+=6` advancement, and non-collision proofs against
  CMP.L (d8,PC,Xn),Dn (R0140), CMP.L (d16,PC),Dn (R0138), CMP.L
  (xxx).L,Dn (R0136), CMP.L (An),Dn (R0124), CMP.L Dn,Dn (R0012), and
  CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 16 new tests / 30 new
  checks (1046 total in this suite)
- CMP's own Immediate mechanism established at `.L` size, its own only
  direction — the TENTH of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_imm_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_imm_opcode() helper, 16 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0142 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0142 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (1046 checks, including R0012's-R0141's
  own 1016 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0142 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the single-fallible-operation shape is confirmed (only one directed
  failure test exists, not two);
- non-collision is confirmed against all six sibling shapes listed in
  Section 7.

---

# 10. Observable Result

Given `CMP.L #4,D1` at `pc=0x10` with `D1=20`, `D1` remains `20`
(unchanged), `Z` is clear (20 ≠ 4), and `pc` advances by exactly 6.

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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0141: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP or for Immediate on
any instruction). `CMP.B/W #imm,Dn`. AND/OR/EOR's own `<ea>` support.
Every other non-MOVE/non-ADD/non-SUB instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W #imm,Dn` (Immediate's own byte/word wave, bundled into one
Release as CMP's own structural guarantee, mirroring ADD's own
R0086/SUB's own R0122 read-direction pattern). Once complete, **CMP's
own entire addressing-mode surface reaches 100% completion** — the
milestone can then open AND's own `<ea>` phase. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0142_CPU_Cmp_Immediate/
    ├── R0142_CPU_Cmp_Immediate.md   (this document)
    ├── specs/
    │   ├── cmp_imm_dn_semantics.md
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
