# Release R0132
## CPU Cmp: Indexed

**Release ID:** R0132
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0132 decodes and executes `CMP.L (d8,An,Xn),Dn` — CMP's own FIFTH
addressing-mode mechanism, Indexed, mirroring ADD's own R0072/SUB's
own R0105 establishment pattern. Deliberately scoped to `.L` only,
CMP's own only direction.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as R0124/R0126/R0128/R0130; only the ea-mode
field changes, from `101` (Displacement, R0130) to `110` (Indexed).
`MATCH = 0xB0B0` (from `0xB0A8`, the established `+0x08` ea-mode step
ADD's own R0069→R0072/SUB's own R0099→R0105 both used).

**No new ADR is introduced** — the 9th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**Brief extension-word index-decode formula reused UNCHANGED** from
MOVE's own R0041/ADD's own R0072/SUB's own R0105 finding: bit 15 of
the extension word selects index type (0=Dn, 1=An), bits 14-12 select
the index register number, bit 11 selects index size (0=word
sign-extended, 1=long), bits 7-0 are a signed 8-bit displacement.
Effective address = base + index(sign-extended per its own size bit) +
displacement. `read_address_register` is reused for BOTH the base role
AND, when the index type bit selects it, the index role.

TWO fallible Memory operations (extension word, effective address) —
same shape as R0130's own Displacement finding. CCR reuses CMP.L
(An),Dn's own R0124 formula unchanged. A7 aliasing NOT APPLICABLE to
the base (no auto-modify) but APPLICABLE to the INDEX role (reused
from R0105's own finding — re-confirmed independently via two
dedicated tests, not assumed symmetric with the base).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 22 new
tests, including the index-register-selection tests (data register
word/long-sized, address register) and both A7-aliasing roles tested
independently. All 22 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, CMP's own
only direction) that fetches a brief extension word, decodes an index
register and an 8-bit displacement from its own sub-fields, sums the
base address register's own value with the index value and the
displacement, reads a 32-bit value from the resulting effective
address, computes destination-minus-source purely to set N/Z/V/C, and
stores the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_L_IX_DN_MASK`/`MATCH` — public constants
- `handle_cmp_l_ix_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  forty-seven entries)
- Host-Side Automated Validation: 22 new tests / 39 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- `CMP.B/W (d8,An,Xn),Dn` (the byte/word wave)
- Every other CMP addressing-mode mechanism beyond Indexed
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

R0124 (frozen, CMP) — the CCR formula and CMP's own permanent no-write-
direction structural fact. R0041 (frozen, MOVE)/R0105 (frozen, SUB) —
the Indexed brief-extension-word address-computation machinery, reused
directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `cmp 32 er .` catch-all row, allowed-ea legend confirming `(d8,An,Xn)`
  as a legal source class

---

# 7. Outputs

- One new table entry correctly decoding `CMP.L (d8,An,Xn),Dn`,
  including correct `pc+=4` advancement, correct index decoding (data
  register word/long-sized, address register), and a non-collision
  proof against CMP.L (An),Dn/(d16,An),Dn (R0124/R0130), CMP.L Dn,Dn
  (R0012), and CMPA.L
- `tests/machine/test_cpu_cmp.c` extended with 22 new tests / 39 new
  checks (621 total in this suite)
- CMP's own Indexed mechanism established at `.L` size, its own only
  direction — the FIFTH of CMP's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_L_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_l_ix_dn, 1 table row)

tests/machine/
    test_cpu_cmp.c   (ix_extension_word() helper, cmp_l_ix_opcode()
                       helper, 22 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0132 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0132 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (621 checks, including R0012's/R0015's/
  R0124's-R0131's own 582 unchanged) passes;
- all other prior test suites continue to pass unchanged (8577 total
  checks across twenty suites);
- `git diff --stat` on every other pre-R0132 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- word-sized and long-sized data-register indices, and address-register
  indices, are all confirmed to decode correctly;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently;
- A7 aliasing confirmed independently at BOTH roles (base and index);
- non-collision is confirmed against CMP.L (An),Dn/(d16,An),Dn
  (R0124/R0130), CMP.L Dn,Dn (R0012), and CMPA.L's own opmode-111
  shape.

---

# 10. Observable Result

Given `CMP.L (0,A0,D0.L),D2` at `pc=0x10` with `A0=0x100`, `D0=0`,
`D2=20`, and Memory[0x100..0x103]=8, `D2` remains `20` (unchanged),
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

As R0001-R0131: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). `CMP.B/W
(d8,An,Xn),Dn`. Every other CMP addressing-mode mechanism. AND/OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB instruction
family's own addressing-mode support. JMP, JSR. No odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`CMP.B/W (d8,An,Xn),Dn` (Indexed's own byte/word wave, bundled into
one Release as CMP's own structural guarantee, mirroring ADD's own
R0074/SUB's own R0107 read-direction pattern). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0132_CPU_Cmp_Indexed/
    ├── R0132_CPU_Cmp_Indexed.md   (this document)
    ├── specs/
    │   ├── cmp_ix_dn_semantics.md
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
