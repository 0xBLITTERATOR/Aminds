# Release R0134
## CPU Cmp: Absolute Short

**Release ID:** R0134
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0134 decodes and executes `CMP.L (xxx).W,Dn` — CMP's own SIXTH
addressing-mode mechanism, Absolute Short, mirroring ADD's own
R0075/SUB's own R0109 establishment pattern. Deliberately scoped to
`.L` only, CMP's own only direction.

---

# 2. Architectural Rationale

Absolute Short is ea-mode `111` with register-field `000` — the FIRST
CMP mechanism where the register field is overloaded to select a
sub-addressing-mode (000=Absolute Short, 001=Absolute Long, 010=
PC-relative Displacement, 011=PC-relative Indexed, 100=Immediate)
rather than naming a source register. The MASK therefore widens from
CMP's own `0xF1F8` (used at every mechanism R0124-R0133) to `0xF1FF`,
reused directly from ADD's own R0075 finding
(`AM_CPU_OPCODE_ADD_L_AW_DN_MASK = 0xF1FF`). `MATCH = 0xB0B8`,
continuing the established `+0x08` ea-mode step from R0132's own
`0xB0B0`.

**No new ADR is introduced** — the 11th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

Absolute Short has NO base address register at all — the effective
address comes directly from a 16-bit extension word, sign-extended to
32 bits (the defining real-hardware fact of this mechanism, reused
unchanged from ADD's own R0075/SUB's own R0109 finding). This removes
the base-role A7-aliasing question entirely, not merely "not
applicable" as at Indexed — there is no `An` field in this encoding at
all. TWO fallible Memory operations (extension word, effective
address). CCR reuses CMP.L (An),Dn's own R0124 formula unchanged.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 17 new
tests, including a directed-failure test proving sign-extension (an
extension word with its own top bit set addresses a HIGH 32-bit
address, provably outside the interim Memory's own 1024-byte range).
All 17 passed on the first full build/test run — zero test-authoring
bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's
own only direction) that fetches a 16-bit extension word, sign-extends
it to a 32-bit effective address, reads a 32-bit value from that
address, computes destination-minus-source purely to set N/Z/V/C, and
stores the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_AW_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_aw_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and fifty
  entries)
- Host-Side Automated Validation: 17 new tests / 30 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- `CMP.B/W (xxx).W,Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond Absolute Short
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
no-write-direction structural fact. R0075 (frozen, ADD)/R0109 (frozen,
SUB) — the Absolute Short sign-extension address-computation shape and
the widened `0xF1FF` MASK, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_AW_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_aw_dn` — the
  Absolute Short address-computation template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (xxx).W,Dn`, including
  correct `pc+=4` advancement, correct sign-extension of the 16-bit
  absolute address, and a non-collision proof against CMP.L
  (d8,An,Xn),Dn/(d16,An),Dn (R0132/R0130), CMP.L Dn,Dn (R0012), and
  CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 17 new tests / 30 new
  checks (709 total in this suite)
- CMP's own Absolute Short mechanism established at `.L` size, its own
  only direction — the SIXTH of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_aw_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_aw_opcode() helper, 17 new test functions,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0134 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0134 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (709 checks, including R0012's-R0133's
  own 679 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0134 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- sign-extension of the 16-bit absolute address is confirmed via a
  directed-failure test (a high-bit-set extension word addresses far
  outside the interim Memory's own range);
- BOTH fallible reads (extension word, effective address) are
  confirmed independently;
- non-collision is confirmed against CMP.L (d8,An,Xn),Dn/(d16,An),Dn
  (R0132/R0130), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111
  shape.

---

# 10. Observable Result

Given `CMP.L (0x100).W,D1` at `pc=0x10` with `D1=20` and
Memory[0x100..0x103]=8, `D1` remains `20` (unchanged), `Z` is clear
(20 ≠ 8), and `pc` advances by exactly 4.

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

As R0001-R0133: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). `CMP.B/W
(xxx).W,Dn`. Every other CMP addressing-mode mechanism. AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (xxx).W,Dn` (Absolute Short's own byte/word wave, bundled
into one Release as CMP's own structural guarantee, mirroring ADD's
own R0076/SUB's own R0111-R0112 read-direction pattern). The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0134_CPU_Cmp_Absolute_Short/
    ├── R0134_CPU_Cmp_Absolute_Short.md   (this document)
    ├── specs/
    │   ├── cmp_aw_dn_semantics.md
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
