# Release R0138
## CPU Cmp: PC-relative Displacement

**Release ID:** R0138
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0138 decodes and executes `CMP.L (d16,PC),Dn` — CMP's own EIGHTH
addressing-mode mechanism, PC-relative Displacement, mirroring ADD's
own R0081/SUB's own R0117 establishment pattern. Scoped to `.L` only,
CMP's own ONLY direction at this mechanism (real hardware has no
PC-relative destination form).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as Absolute Short/Long; PC-relative
Displacement is register-field `010` (one more than Absolute Long's
own `001`). `MATCH = 0xB0BA`, one more than R0136's own `0xB0B9`,
reused directly from ADD's own R0081 finding
(`AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH = 0xD0BA`).

**No new ADR is introduced** — the 15th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**PC-relative base is the address of the extension word itself, not
the opcode word** — confirmed by direct inspection of ADD's own
`handle_add_l_pcdi_dn`: `base = cpu->pc + 2u`, then
`address = base + sign_extend_16(ext_word)`. This is architecturally
correct 68000 PC-relative addressing (the displacement is relative to
the extension word's own address). TWO fallible Memory operations
(16-bit extension word, effective address). CCR reuses CMP.L (An),Dn's
own R0124 formula unchanged. NO base address register at all (PC is
not a general-purpose address register).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 17 new
tests, including the self-overlapping zero-displacement test that
proves the base is exactly `pc+2` (reused unchanged from MOVE's own
R0053/ADD's own R0081 finding). All 17 passed on the first full
build/test run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's
own only direction at this mechanism) that fetches a 16-bit
sign-extended displacement, adds it to `pc+2` to compute the effective
address, reads a 32-bit value from that address, computes
destination-minus-source purely to set N/Z/V/C, and stores the
comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_pcdi_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  fifty-six entries)
- Host-Side Automated Validation: 17 new tests / 31 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism,
  and PC-relative has no write direction on real hardware at all)
- `CMP.B/W (d16,PC),Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond PC-relative
  Displacement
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
no-write-direction structural fact. R0081 (frozen, ADD)/R0117 (frozen,
SUB) — the PC-relative Displacement base formula (`pc+2`) and the
`0xF1FF` MASK with register-field `010`, reused directly. R0053
(frozen, MOVE) — the original source of the `pc+2` base finding.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_pcdi_dn` — the
  PC-relative Displacement address-computation template, confirmed by
  direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (d16,PC),Dn`, including
  correct `pc+=4` advancement, correct `pc+2` base and sign-extended
  displacement, and a non-collision proof against CMP.L (xxx).L,Dn
  (R0136), CMP.L (An),Dn (R0124), CMP.L Dn,Dn (R0012), and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 17 new tests / 31 new
  checks (875 total in this suite)
- CMP's own PC-relative Displacement mechanism established at `.L`
  size, its own only direction — the EIGHTH of CMP's own ten
  mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_pcdi_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_pcdi_opcode() helper, 17 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0138 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0138 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (875 checks, including R0012's-R0137's
  own 844 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0138 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the `pc+2` base (not `pc`, not `pc+4`) is confirmed via the
  self-overlapping zero-displacement test;
- sign-extension of the 16-bit displacement is confirmed via a
  dedicated negative-displacement test;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently;
- non-collision is confirmed against CMP.L (xxx).L,Dn (R0136), CMP.L
  (An),Dn (R0124), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111
  shape.

---

# 10. Observable Result

Given `CMP.L (16,PC),D2` at `pc=0x10` with `D2=20` and
Memory[0x22..0x25]=8 (0x22 = pc+2+16), `D2` remains `20` (unchanged),
`Z` is clear (20 ≠ 8), and `pc` advances by exactly 4.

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

As R0001-R0137: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP, and PC-relative has
none on real hardware at all). `CMP.B/W (d16,PC),Dn`. Every other CMP
addressing-mode mechanism. AND/OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (d16,PC),Dn` (PC-relative Displacement's own byte/word wave,
bundled into one Release as CMP's own structural guarantee, mirroring
ADD's own R0082/SUB's own R0118 read-direction pattern). The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0138_CPU_Cmp_PC_Relative_Displacement/
    ├── R0138_CPU_Cmp_PC_Relative_Displacement.md   (this document)
    ├── specs/
    │   ├── cmp_pcdi_dn_semantics.md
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
