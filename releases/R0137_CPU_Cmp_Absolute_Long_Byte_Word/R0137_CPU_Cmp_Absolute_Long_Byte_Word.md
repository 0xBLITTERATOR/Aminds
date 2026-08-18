# Release R0137
## CPU Cmp: Absolute Long, Byte/Word

**Release ID:** R0137
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0137 decodes and executes `CMP.B (xxx).L,Dn` and `CMP.W (xxx).L,Dn`
— Absolute Long's own byte/word wave, bundled into one Release as
CMP's own structural guarantee. This closes CMP's own Absolute Long
mechanism, the SEVENTH of CMP's own ten mechanisms to reach 100%
completion.

---

# 2. Architectural Rationale

Same opmode-weight step used at every prior CMP mechanism's own
byte/word wave: from `.L`'s own opmode `010` (`MATCH = 0xB0B9`,
R0136), byte is opmode `000` (`MATCH = 0xB039`, step `-0x80`) and word
is opmode `001` (`MATCH = 0xB079`, step `-0x40`). `MASK = 0xF1FF`
unchanged (the register field `001` still selects Absolute Long
regardless of the opmode field), reused directly from ADD's own
R0079-R0080 finding.

**No new ADR is introduced** — the 14th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

Reuses R0136's own Absolute Long full-32-bit address-computation
machinery verbatim (no sign-extension), narrowed to byte/word reads
exactly as R0125/R0127/R0129/R0131/R0133/R0135 narrowed their own `.L`
predecessors. CCR reuses CMP.B/W (An),Dn's own R0125 formula (N/Z/V/C
from the narrow-width result; X never touched). `pc` advances by 6 at
both sizes (same as R0136's own `.L` finding).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 29 new
tests (51 new checks). The word-size effective-address-failure test
was deliberately built using a byte-boundary-crossing address
(`0x3FF`, spanning into `0x400`) rather than reusing R0136's own `.L`
address, learning from R0135's own test-authoring lesson about
reusing a poison address without checking it fits the new width.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; CMP's
own only direction) that each fetch a 32-bit extension word (the
effective address directly), read a narrow value from Memory, compute
destination-minus-source purely to set N/Z/V/C at the narrow width,
and store the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_AL_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_AL_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_al_dn`, `handle_cmp_w_al_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  fifty-five entries)
- Host-Side Automated Validation: 29 new tests / 51 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- Every other CMP addressing-mode mechanism beyond Absolute Long
  (already established at `.L` via R0136; byte/word closes it here)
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

R0136 (frozen, CMP.L (xxx).L,Dn) — the Absolute Long
address-computation machinery, reused directly. R0125 (frozen,
CMP.B/W (An),Dn) — the narrow-width CCR formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_CMP_L_AL_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_cmp_l_al_dn` —
  reused directly as the byte/word narrowing template

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B (xxx).L,Dn` and
  `CMP.W (xxx).L,Dn`, including correct `pc+=6` advancement, correct
  (absence of) sign-extension, and non-collision proofs against
  CMP.L (xxx).L,Dn (R0136), CMP.B/W (xxx).W,Dn (R0135), and each other
- `tests/machine/test_cpu_cmp.c` extended with 29 new tests / 51 new
  checks (844 total in this suite)
- CMP's own Absolute Long mechanism 100% complete — the SEVENTH of ten

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B_AL_DN, CMP_W_AL_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_al_dn, handle_cmp_w_al_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_al_opcode(), cmp_w_al_opcode() helpers,
                       29 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0137 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0137 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (844 checks, including R0012's-R0136's
  own 793 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0137 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the absence of sign-extension is confirmed independently at each
  size;
- BOTH fallible reads (32-bit address word, effective address) are
  confirmed independently at both sizes, using width-correct boundary
  addresses;
- non-collision is confirmed against CMP.L (xxx).L,Dn (R0136), CMP.B/W
  (xxx).W,Dn (R0135), and, for `.W`, the sibling `.B` shape.

---

# 10. Observable Result

Given `CMP.B (0x100).L,D1` at `pc=0x10` with `D1=8` and Memory[0x100]=4,
`D1` remains `8` (unchanged), `Z` is clear (8 ≠ 4), `N` is clear, and
`pc` advances by exactly 6.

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

As R0001-R0136: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). Every other CMP
addressing-mode mechanism beyond Absolute Long (now 100% complete).
AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is CMP's own
EIGHTH mechanism, PC-relative Displacement (`CMP.L (d16,PC),Dn`-style
addressing applied to CMP's own forward comparison role), CMP's own
only direction (matching ADD's/SUB's own single-direction PC-relative
forms). The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0137_CPU_Cmp_Absolute_Long_Byte_Word/
    ├── R0137_CPU_Cmp_Absolute_Long_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_al_dn_semantics_bw.md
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
