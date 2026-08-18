# Release R0136
## CPU Cmp: Absolute Long

**Release ID:** R0136
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0136 decodes and executes `CMP.L (xxx).L,Dn` — CMP's own SEVENTH
addressing-mode mechanism, Absolute Long, mirroring ADD's own
R0078/SUB's own R0113 establishment pattern. Deliberately scoped to
`.L` only, CMP's own only direction.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as Absolute Short (the register field selects
the sub-addressing-mode); Absolute Long is register-field `001` (vs
Absolute Short's own `000`). `MATCH = 0xB0B9`, one more than R0134's
own `0xB0B8`, reused directly from ADD's own R0078 finding
(`AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9`, one more than its own
Absolute Short `0xD0B8`).

**No new ADR is introduced** — the 13th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**No sign-extension at all — a genuinely new fact for CMP**: unlike
Absolute Short's own 16-bit sign-extended extension word, Absolute
Long's extension word IS the full 32-bit effective address directly
(confirmed by direct inspection of ADD's own `handle_add_l_al_dn`).
`pc` advances by 6 (not 4) — opcode word plus FOUR bytes of absolute
address. TWO fallible Memory operations (32-bit address word,
effective address). CCR reuses CMP.L (An),Dn's own R0124 formula
unchanged. No base register at all, reused from R0134's own finding.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 17 new
tests, including a directed test proving the ABSENCE of sign-extension
(a high-bit-set low byte of the address must NOT be misread as a sign
bit). All 17 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's
own only direction) that fetches a 32-bit extension word (the
effective address directly, no sign-extension), reads a 32-bit value
from that address, computes destination-minus-source purely to set
N/Z/V/C, and stores the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_AL_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_al_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  fifty-three entries)
- Host-Side Automated Validation: 17 new tests / 31 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- `CMP.B/W (xxx).L,Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond Absolute Long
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
no-write-direction structural fact. R0078 (frozen, ADD)/R0113 (frozen,
SUB) — the Absolute Long full-32-bit-address computation shape and the
`0xF1FF` MASK with register-field `001`, reused directly. R0134
(frozen, CMP Absolute Short) — the sibling mechanism this Release is
distinguished from.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_L_AL_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_l_al_dn` — the
  Absolute Long address-computation template, confirmed by direct
  inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (xxx).L,Dn`, including
  correct `pc+=6` advancement, correct (absence of) sign-extension of
  the 32-bit absolute address, and a non-collision proof against
  CMP.L (xxx).W,Dn (R0134), CMP.L (An),Dn (R0124), CMP.L Dn,Dn (R0012),
  and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 17 new tests / 31 new
  checks (793 total in this suite)
- CMP's own Absolute Long mechanism established at `.L` size, its own
  only direction — the SEVENTH of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_al_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (cmp_l_al_opcode() helper, 17 new test functions,
                       updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0136 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0136 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (793 checks, including R0012's-R0135's
  own 762 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0136 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the ABSENCE of sign-extension is confirmed via a directed test (a
  high-bit-set low byte of the address is used directly, not
  misinterpreted as a sign bit);
- BOTH fallible reads (32-bit address word, effective address) are
  confirmed independently;
- non-collision is confirmed against CMP.L (xxx).W,Dn (R0134), CMP.L
  (An),Dn (R0124), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111
  shape.

---

# 10. Observable Result

Given `CMP.L (0x100).L,D1` at `pc=0x10` with `D1=4` and
Memory[0x100..0x103]=4, `D1` remains `4` (unchanged), `Z` is set
(4 = 4), and `pc` advances by exactly 6.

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

As R0001-R0135: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). `CMP.B/W
(xxx).L,Dn`. Every other CMP addressing-mode mechanism. AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (xxx).L,Dn` (Absolute Long's own byte/word wave, bundled into
one Release as CMP's own structural guarantee, mirroring ADD's own
R0079-R0080/SUB's own R0115-R0116 read-direction pattern). The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0136_CPU_Cmp_Absolute_Long/
    ├── R0136_CPU_Cmp_Absolute_Long.md   (this document)
    ├── specs/
    │   ├── cmp_al_dn_semantics.md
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
