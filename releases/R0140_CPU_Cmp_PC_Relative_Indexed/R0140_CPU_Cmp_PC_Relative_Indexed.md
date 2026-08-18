# Release R0140
## CPU Cmp: PC-relative Indexed

**Release ID:** R0140
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0140 decodes and executes `CMP.L (d8,PC,Xn),Dn` — CMP's own NINTH
addressing-mode mechanism, PC-relative Indexed, mirroring ADD's own
R0083/SUB's own R0119 establishment pattern. Scoped to `.L` only,
CMP's own ONLY direction at this mechanism (real hardware has no
PC-relative destination form).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as PC-relative Displacement; PC-relative
Indexed is register-field `011` (one more than PC-relative
Displacement's own `010`). `MATCH = 0xB0BB`, one more than R0138's own
`0xB0BA`, reused directly from ADD's own R0083 finding
(`AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH = 0xD0BB`).

**No new ADR is introduced** — the 17th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**This mechanism combines two previously-separate machinery pieces**,
confirmed by direct inspection of ADD's own `handle_add_l_pcix_dn`:
the SAME brief-extension-word index-decode formula as Indexed (bit 15
index type, bits 14-12 index register, bit 11 index size, bits 7-0
signed 8-bit displacement — from R0132's own finding), but with
`base = cpu->pc + 2u` (PC-relative Displacement's own R0138 finding)
INSTEAD of an address register base. Neither piece is new; their
combination at this one mechanism is. TWO fallible Memory operations
(extension word, effective address). CCR reuses CMP.L (An),Dn's own
R0124 formula unchanged. NO base address register at all (PC is not
general-purpose), but the INDEX role IS applicable (a genuine `An`/
`Dn` register) — A7 aliasing applies to the index role only, re-
confirmed independently in both privilege modes.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 18 new
tests. All 18 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's
own only direction at this mechanism) that fetches a brief extension
word, decodes an index register and 8-bit displacement, sums `pc+2`
with the index value and displacement to compute the effective
address, reads a 32-bit value from that address, computes
destination-minus-source purely to set N/Z/V/C, and stores the
comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_pcix_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  fifty-nine entries)
- Host-Side Automated Validation: 18 new tests / 32 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism,
  and PC-relative has none on real hardware at all)
- `CMP.B/W (d8,PC,Xn),Dn` (the byte/word wave)
- CMP's own final mechanism, Immediate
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
no-write-direction structural fact. R0132 (frozen, CMP Indexed) — the
brief-extension-word index-decode formula. R0138 (frozen, CMP
PC-relative Displacement) — the `pc+2` base formula. R0083 (frozen,
ADD)/R0119 (frozen, SUB) — the combination of both, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_pcix_dn` — the
  PC-relative Indexed address-computation template, confirmed by
  direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (d8,PC,Xn),Dn`,
  including correct `pc+=4` advancement, correct index decoding (data
  register word/long-sized, address register), and a non-collision
  proof against CMP.L (d16,PC),Dn (R0138), CMP.L (d8,An,Xn),Dn
  (R0132), CMP.L Dn,Dn (R0012), and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 18 new tests / 32 new
  checks (960 total in this suite)
- CMP's own PC-relative Indexed mechanism established at `.L` size,
  its own only direction — the NINTH of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_pcix_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_pcix_opcode() helper, 18 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0140 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0140 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (960 checks, including R0012's-R0139's
  own 928 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0140 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- address-register-as-index and 8-bit-displacement sign-extension are
  confirmed correctly against the `pc+2` base;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently;
- A7 aliasing confirmed at the index role, in both privilege modes;
- non-collision is confirmed against CMP.L (d16,PC),Dn (R0138), CMP.L
  (d8,An,Xn),Dn (R0132), CMP.L Dn,Dn (R0012), and CMPA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Given `CMP.L (16,PC,A3),D2` at `pc=0x10` with `A3=0x10`, `D2=4`, and
Memory[0x22..0x25]=4 (0x22 = pc+2+A3), `D2` remains `4` (unchanged),
`Z` is set (4 = 4), and `pc` advances by exactly 4.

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

As R0001-R0139: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP, and PC-relative has
none on real hardware at all). `CMP.B/W (d8,PC,Xn),Dn`. CMP's own
final mechanism, Immediate. AND/OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (d8,PC,Xn),Dn` (PC-relative Indexed's own byte/word wave,
bundled into one Release as CMP's own structural guarantee, mirroring
ADD's own R0084/SUB's own R0120 read-direction pattern). The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0140_CPU_Cmp_PC_Relative_Indexed/
    ├── R0140_CPU_Cmp_PC_Relative_Indexed.md   (this document)
    ├── specs/
    │   ├── cmp_pcix_dn_semantics.md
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
