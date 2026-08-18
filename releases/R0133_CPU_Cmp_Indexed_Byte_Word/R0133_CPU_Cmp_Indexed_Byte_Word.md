# Release R0133
## CPU Cmp: Indexed, Byte/Word

**Release ID:** R0133
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0133 decodes and executes `CMP.B (d8,An,Xn),Dn` and
`CMP.W (d8,An,Xn),Dn` — Indexed's own byte/word wave, bundled into one
Release as CMP's own structural guarantee (CMP never has a write
direction at any mechanism, so byte+word always bundle, unlike ADD/SUB
where bundling was a per-mechanism judgment call). This closes CMP's
own Indexed mechanism, the FIFTH of CMP's own ten mechanisms to reach
100% completion.

---

# 2. Architectural Rationale

Same opmode-weight step used at every prior CMP mechanism's own
byte/word wave (R0125, R0127, R0129, R0131): from `.L`'s own opmode
`010` (`MATCH = 0xB0B0`, R0132), byte is opmode `000`
(`MATCH = 0xB030`, step `-0x80`) and word is opmode `001`
(`MATCH = 0xB070`, step `-0x40`). `MASK = 0xF1F8` unchanged.

**No new ADR is introduced** — the 10th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

Reuses R0132's own Indexed address-computation machinery (brief
extension-word index decode, `read_address_register` for both base and
index roles) verbatim, narrowed to byte/word reads exactly as R0125/
R0127/R0129/R0131 narrowed their own `.L` predecessors. CCR reuses
CMP.B/W (An),Dn's own R0125 formula (N/Z/V/C from the narrow-width
result; X never touched).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 34 new
tests (58 new checks), including one dedicated cross-size misdecode
check per size against the sibling opcode shape (`.L` and the other of
`.B`/`.W`). All 34 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; CMP's
own only direction) that each fetch a brief extension word, decode an
index register and 8-bit displacement, compute the effective address,
read a narrow value from Memory, compute destination-minus-source
purely to set N/Z/V/C at the narrow width, and store the comparison
result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_IX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_IX_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_ix_dn`, `handle_cmp_w_ix_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  forty-nine entries)
- Host-Side Automated Validation: 34 new tests / 58 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- Every other CMP addressing-mode mechanism beyond Indexed (already
  established at `.L` via R0132; byte/word closes it here)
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

R0132 (frozen, CMP.L (d8,An,Xn),Dn) — the Indexed address-computation
machinery, reused directly. R0125 (frozen, CMP.B/W (An),Dn) — the
narrow-width CCR formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — re-confirming
  CMP's own permanent no-write-direction structural fact holds at
  every size

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B (d8,An,Xn),Dn` and
  `CMP.W (d8,An,Xn),Dn`, including correct `pc+=4` advancement, correct
  index decoding, and non-collision proofs against CMP.L (d8,An,Xn),Dn
  (R0132), CMP.B/W (An),Dn (R0125), CMP.B/W Dn,Dn (R0015), and each
  other
- `tests/machine/test_cpu_cmp.c` extended with 34 new tests / 58 new
  checks (679 total in this suite)
- CMP's own Indexed mechanism 100% complete — the FIFTH of CMP's own
  ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B_IX_DN, CMP_W_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_ix_dn, handle_cmp_w_ix_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_ix_opcode(), cmp_w_ix_opcode() helpers,
                       34 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0133 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0133 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (679 checks, including R0012's-R0132's
  own 621 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0133 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- A7 aliasing confirmed at the index role (base not applicable) at
  each size;
- non-collision is confirmed against CMP.L (d8,An,Xn),Dn (R0132),
  CMP.B/W (An),Dn (R0125), CMP.B/W Dn,Dn (R0015), and, for `.W`, the
  sibling `.B` shape.

---

# 10. Observable Result

Given `CMP.B (0,A0,D0.L),D1` at `pc=0x10` with `A0=0x100`, `D0=0`,
`D1=8`, and Memory[0x100]=4, `D1` remains `8` (unchanged), `Z` is
clear (8 ≠ 4), `N` is clear, and `pc` advances by exactly 4.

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

As R0001-R0132: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). Every other CMP
addressing-mode mechanism beyond Indexed (now 100% complete). AND/OR/
EOR's own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is CMP's own
SIXTH mechanism, Absolute Short (`CMP.W (xxx).W,Dn`-style addressing
applied to CMP's own forward comparison role), mirroring ADD's/SUB's
own establishment pattern at that mechanism. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0133_CPU_Cmp_Indexed_Byte_Word/
    ├── R0133_CPU_Cmp_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_ix_dn_semantics_bw.md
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
