# Release R0119
## CPU Sub: PC-Relative Indexed

**Release ID:** R0119
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0119 decodes and executes `SUB.L (d8,PC,Xn),Dn` — the NINTH of SUB's
own ten addressing-mode mechanisms (Program Counter Indirect with
Index), mirroring ADD's own R0083 establishment pattern (itself
mirroring MOVE's own R0055). Deliberately scoped to `.L` only, its own
only direction (this mechanism has no write direction on real
hardware — see Section 2).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0117/R0118; only the MATCH's own low 3
bits change to `011` (vs `010` PC-relative Displacement). `MATCH =
0x90BB` (from R0117's own `0x90BA`, the sub-mode-increments-by-1
arithmetic already confirmed across the MOVE/ADD mnemonic boundaries).

**No new ADR is introduced** — the 118th consecutive Release reaching
this determination.

**THE BASE VALUE**, reused directly from R0117's own finding: the base
is `cpu->pc + 2`, identical to R0117's own PC-relative Displacement
base.

**THE INDEX DECODE**, reused directly from R0105's own Indexed
formula: effective address = `(cpu->pc + 2) + Xn(sign-extended per its
own W/L bit) + sign-extend(8-bit displacement)` — R0105's own
three-term sum, reapplied unchanged, with `cpu->pc + 2` substituted
for `read_address_register(cpu, reg_an)` as the BASE only.
`read_address_register` is NOT called for the base (the base is the
program counter), but IS still called for the INDEX role — the first
SUB mechanism to combine "no register base" with "a real register
index" in one handler.

**THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION** — independently re-confirmed for SUB (not merely
assumed from ADD/MOVE's own finding) via direct inspection of the
cached Musashi source: the `sub 32 re .` row's own allowed-ea legend
is `A+-DXWL...` — the lowercase `d`/`x`/`I` letters are absent,
confirming PC-relative indexed is not a legal destination class for
SUB. This is the SECOND SUB mechanism to permanently break the
"read-direction Release later mirrored by a write-direction Release"
pattern (the first was R0117-R0118's own PC-relative Displacement).

`tests/machine/test_cpu_sub.c` is **extended in place** with 18 new
tests, adapting ADD's own R0083 test template for SUB's own
subtraction semantics and non-commutative operand order, combined with
R0105's own A7-as-index dedicated tests.

**Zero test-authoring bugs — all 18 new tests passed on the first full
build/test run.**

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction, the mechanism's own only direction) that reads a 16-bit
brief extension word, decodes an index register (type, number, W/L
size bit) and an 8-bit signed displacement from its own sub-fields,
sums the program counter's own `pc+2` base with the (sign-extended per
its own size bit) index value and the displacement, reads a 32-bit
value from the resulting effective address, and subtracts it from a
destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_pcix_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  twenty-nine entries)
- Host-Side Automated Validation: 18 new tests / 36 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (d8,PC,Xn),Dn` (the byte/word wave)
- Any write-direction form (does not exist on real hardware for this
  mechanism)
- `SUB.#imm,Dn` (Immediate — the TENTH and final SUB mechanism)
- CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD instruction family's own addressing-
  mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0087 (frozen) — SUB's own `.L` CCR formula. R0105 (frozen) — SUB's
own brief extension-word index-decode idiom. R0117 (frozen) — SUB's
own PC-relative base formula and the independently re-confirmed "no
write direction" finding for the PC-relative family. ADD's own R0083
(frozen, itself reusing MOVE's own R0055) — the identical
data-flow-level composition of index-decode and PC-relative-base
machinery.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` row (allowed-ea legend `A+-DXWLdxI`, confirming
  PC-relative indexed as a legal source) and the `sub 32 re .` row
  (allowed-ea legend `A+-DXWL...`, confirming its absence as a legal
  destination)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (d8,PC,Xn),Dn`,
  including correct `pc+=4` advancement, the `pc+2`-as-base address
  formula combined with index-register decoding, and a non-collision
  proof against SUB.L (d16,PC),Dn (R0117), SUB.L (d8,An,Xn),Dn
  (R0105), SUB.L (An),Dn (R0087), SUB.L Dn,Dn (R0011), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 18 new tests / 36 new
  checks (1992 total in this suite)
- SUB's own PC-relative Indexed mechanism established at `.L` size,
  its own only direction — the NINTH of SUB's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_pcix_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_pcix_opcode() helper, 18 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0119 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0119 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1992 checks, including R0011's/
  R0014's/R0087's-R0118's own 1956 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0119 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the index register can be either a Dn or An, and is correctly
  sign-extended per its own W/L bit;
- A7 used as the index register correctly aliases to usp/ssp per
  privilege mode;
- full isolation confirms only the destination and index registers are
  touched — every other D register, every A register (as a base), and
  usp/ssp are untouched;
- both fallible reads (extension word, effective address) are
  confirmed independently;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (d16,PC),Dn (R0117), SUB.L
  (d8,An,Xn),Dn (R0105), SUB.L (An),Dn (R0087), SUB.L Dn,Dn (R0011),
  and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (4,PC,D2.L),D1` at `pc=0x10` with `D2=8`, `D1=20`, and
Memory[0x1E..0x21]=8 (since `pc+2=0x12`, `+D2(8)+4=0x1E`), `D1`
becomes `12`, and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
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
  Target Not Applicable to this Release; zero test-authoring bugs)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0118: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (d8,PC,Xn),Dn` (byte/word wave). Any write-direction form
(does not exist for this mechanism). `SUB.#imm,Dn` (Immediate). CMP/
AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
(d8,PC,Xn),Dn` (PC-relative Indexed's own byte/word wave, mirroring
ADD's own R0084). The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0119_CPU_Sub_PC_Relative_Indexed/
    ├── R0119_CPU_Sub_PC_Relative_Indexed.md   (this document)
    ├── specs/
    │   ├── sub_pcix_dn_semantics.md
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
