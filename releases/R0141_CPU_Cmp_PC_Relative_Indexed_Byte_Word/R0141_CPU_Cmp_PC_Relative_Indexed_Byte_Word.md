# Release R0141
## CPU Cmp: PC-relative Indexed, Byte/Word

**Release ID:** R0141
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0141 decodes and executes `CMP.B (d8,PC,Xn),Dn` and
`CMP.W (d8,PC,Xn),Dn` — PC-relative Indexed's own byte/word wave,
bundled into one Release as CMP's own structural guarantee. This
closes CMP's own PC-relative Indexed mechanism, the NINTH of CMP's own
ten mechanisms to reach 100% completion. Only Immediate remains before
CMP's own entire addressing-mode surface reaches 100%.

---

# 2. Architectural Rationale

Same opmode-weight step used at every prior CMP mechanism's own
byte/word wave: from `.L`'s own opmode `010` (`MATCH = 0xB0BB`,
R0140), byte is opmode `000` (`MATCH = 0xB03B`, step `-0x80`) and word
is opmode `001` (`MATCH = 0xB07B`, step `-0x40`). `MASK = 0xF1FF`
unchanged (the register field `011` still selects PC-relative Indexed
regardless of the opmode field), reused directly from ADD's own R0084
finding.

**No new ADR is introduced** — the 18th consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

Reuses R0140's own `pc+2`-base index-decode address-computation
machinery verbatim, narrowed to byte/word reads exactly as R0125/
R0127/R0129/R0131/R0133/R0135/R0137/R0139 narrowed their own `.L`
predecessors. CCR reuses CMP.B/W (An),Dn's own R0125 formula (N/Z/V/C
from the narrow-width result; X never touched).

`tests/machine/test_cpu_cmp.c` is **extended in place** with 32 new
tests (56 new checks). During test authoring, an address-overlap issue
was caught and fixed BEFORE the first build/test run (see
`tests/README.md` for the full account) — the misdecode-regression
tests initially used a zero displacement that made the comparison
operand's own address coincide with the extension word's own address,
risking a silent corruption of the decoded index fields; fixed by
using a non-zero displacement before ever running the suite. All 32
tests passed on the actual first build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; CMP's
own only direction at this mechanism) that each fetch a brief
extension word, decode an index register and 8-bit displacement, sum
`pc+2` with the index value and displacement to compute the effective
address, read a narrow value from Memory, compute
destination-minus-source purely to set N/Z/V/C at the narrow width,
and store the comparison result nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_PCIX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_pcix_dn`, `handle_cmp_w_pcix_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  sixty-one entries)
- Host-Side Automated Validation: 32 new tests / 56 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism,
  and PC-relative has none on real hardware at all)
- Every other CMP addressing-mode mechanism beyond PC-relative Indexed
  (already established at `.L` via R0140; byte/word closes it here)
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

R0140 (frozen, CMP.L (d8,PC,Xn),Dn) — the PC-relative Indexed
address-computation machinery, reused directly. R0125 (frozen,
CMP.B/W (An),Dn) — the narrow-width CCR formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_CMP_L_PCIX_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_cmp_l_pcix_dn` —
  reused directly as the byte/word narrowing template

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B (d8,PC,Xn),Dn` and
  `CMP.W (d8,PC,Xn),Dn`, including correct `pc+=4` advancement, correct
  index decoding, and non-collision proofs against
  CMP.L (d8,PC,Xn),Dn (R0140), CMP.B/W (An),Dn (R0125), and each other
- `tests/machine/test_cpu_cmp.c` extended with 32 new tests / 56 new
  checks (1016 total in this suite)
- CMP's own PC-relative Indexed mechanism 100% complete — the NINTH of
  ten

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B_PCIX_DN, CMP_W_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_pcix_dn, handle_cmp_w_pcix_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_pcix_opcode(), cmp_w_pcix_opcode()
                       helpers, 32 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0141 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0141 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (1016 checks, including R0012's-R0140's
  own 960 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0141 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- address-register-as-index and 8-bit-displacement sign-extension are
  confirmed correctly at both sizes;
- BOTH fallible reads (extension word, effective address) are
  confirmed independently at both sizes;
- A7 aliasing confirmed at the index role in both privilege modes
  (split across sizes: user mode at byte, supervisor mode at word);
- non-collision is confirmed against CMP.L (d8,PC,Xn),Dn (R0140),
  CMP.B/W (An),Dn (R0125), and, for `.W`, the sibling `.B` shape.

---

# 10. Observable Result

Given `CMP.B (16,PC,A3),D1` at `pc=0x10` with `A3=0x10`, `D1=8`, and
Memory[0x22]=4 (0x22 = pc+2+A3+16), `D1` remains `8` (unchanged), `Z`
is clear (8 ≠ 4), `N` is clear, and `pc` advances by exactly 4.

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
  Target Not Applicable to this Release; see `tests/README.md` for the
  address-overlap issue caught and fixed before the first run)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0140: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP, and PC-relative has
none on real hardware at all). Every other CMP addressing-mode
mechanism beyond PC-relative Indexed (now 100% complete). CMP's own
final mechanism, Immediate. AND/OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD/non-SUB instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is CMP's own
TENTH and FINAL mechanism, Immediate (`CMP.L #imm,Dn`-style addressing
applied to CMP's own forward comparison role), mirroring ADD's/SUB's
own single-direction Immediate pattern. Once complete, CMP's own
entire addressing-mode surface reaches 100% completion. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0141_CPU_Cmp_PC_Relative_Indexed_Byte_Word/
    ├── R0141_CPU_Cmp_PC_Relative_Indexed_Byte_Word.md   (this
    │                                                     document)
    ├── specs/
    │   ├── cmp_pcix_dn_semantics_bw.md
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
