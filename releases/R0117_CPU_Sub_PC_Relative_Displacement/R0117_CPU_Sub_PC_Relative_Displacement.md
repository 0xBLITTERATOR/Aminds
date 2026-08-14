# Release R0117
## CPU Sub: PC-Relative Displacement

**Release ID:** R0117
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0117 decodes and executes `SUB.L (d16,PC),Dn` — the EIGHTH of SUB's
own ten addressing-mode mechanisms (PC-relative Displacement),
mirroring ADD's own R0081 establishment pattern (itself mirroring
MOVE's own R0053). Deliberately scoped to `.L` only, its own only
direction (this mechanism has no write direction on real hardware —
see Section 2).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as Absolute Short/Long; only the MATCH's own
low 3 bits change to `010` (vs `000` Absolute Short, `001` Absolute
Long). `MATCH = 0x90BA` (from R0109's own `0x90B8`, setting bits 2-0
to `010`).

**No new ADR is introduced** — the 116th consecutive Release reaching
this determination.

**THE KEY NEW FACT**, reused directly from ADD's own R0081/MOVE's own
R0053 finding: the base value is the address OF THE EXTENSION WORD
ITSELF (`cpu->pc + 2`), not the opcode word's own address. No
`read_address_register` call at all — the base is the program
counter, a genuinely NEW register role for SUB.

**THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION** — independently re-confirmed for SUB (not merely
assumed from ADD/MOVE's own finding) via direct inspection of the
cached Musashi source: the `sub 32 re .` row's own allowed-ea legend
is `A+-DXWL...` — the lowercase `d`/`x`/`I` letters (PC-relative
displacement, PC-relative indexed, Immediate) are absent, confirming
none of these are legal destination classes for SUB, exactly
mirroring ADD's own R0081 finding. Every SUB addressing-mode mechanism
so far (R0087-R0116) established a read-direction Release later
mirrored by a write-direction Release — this mechanism explicitly
BREAKS that pattern, permanently.

`tests/machine/test_cpu_sub.c` is **extended in place** with 20 new
tests, adapting ADD's own R0081 test template for SUB's own
subtraction semantics and non-commutative operand order.

**One test-authoring bug found and fixed during Gate 4**: the
`v_set_c_set_positive_minus_negative_overflow` test initially had D1
and Memory's own operand roles swapped relative to the established
"destination holds the positive value, Memory holds -1" pattern —
caught by 2 failing checks on the first verify run, fixed by matching
R0113's own analogous test precedent exactly.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction, the mechanism's own only direction) that reads a 16-bit
displacement extension word, adds it (sign-extended) to the address of
that extension word itself (`pc+2`), reads a 32-bit value from the
resulting effective address, and subtracts it from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_PCDI_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_pcdi_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  twenty-six entries)
- Host-Side Automated Validation: 20 new tests / 35 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W (d16,PC),Dn` (the byte/word wave)
- Any write-direction form (does not exist on real hardware for this
  mechanism)
- Every other SUB addressing-mode mechanism beyond PC-relative
  Displacement (PC-relative Indexed, Immediate)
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

R0087 (frozen) — SUB's own `.L` CCR formula. R0099 (frozen) — SUB's
own extension-word-read-then-sign-extend-then-add idiom, reapplied
with `pc+2` substituted for a base register. ADD's own R0081 (frozen,
itself reusing MOVE's own R0053) — the PC-relative address-computation
formula and the "no write direction" finding, both independently
re-confirmed here via direct Musashi inspection.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the `sub 32
  er .` row (allowed-ea legend `A+-DXWLdxI`, confirming PC-relative
  displacement as a legal source) and the `sub 32 re .` row (allowed-ea
  legend `A+-DXWL...`, confirming its absence as a legal destination)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (d16,PC),Dn`, including
  correct `pc+=4` advancement, the `pc+2`-as-base address formula, and
  a non-collision proof against SUB.L (An),Dn (R0087), SUB.L
  (d16,An),Dn (R0099), SUB.L (xxx).W,Dn (R0109), SUB.L (xxx).L,Dn
  (R0113), SUB.L Dn,Dn (R0011), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 20 new tests / 35 new
  checks (1890 total in this suite)
- SUB's own PC-relative Displacement mechanism established at `.L`
  size, its own only direction — the EIGHTH of SUB's own ten
  mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_PCDI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_pcdi_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_pcdi_opcode() helper, 20 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0117 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0117 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (1890 checks, including R0011's/
  R0014's/R0087's-R0102's/R0105's-R0116's own 1855 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0117 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the effective address is confirmed to be exactly `pc+2` with a zero
  displacement — not the opcode word's own address and not the address
  after the extension word;
- a negative displacement is confirmed to sign-extend correctly;
- full isolation confirms EVERY A register/usp/ssp is completely
  untouched — no base/index register to read at all;
- both fallible reads (extension word, effective address) are
  confirmed independently;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (An),Dn (R0087), SUB.L
  (d16,An),Dn (R0099), SUB.L (xxx).W,Dn (R0109), SUB.L (xxx).L,Dn
  (R0113), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (16,PC),D1` at `pc=0x10` with `D1=20` and
Memory[0x22..0x25]=8 (since `pc+2=0x12`, `+16=0x22`), `D1` becomes
`12`, and `pc` advances by exactly 4.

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
  Target Not Applicable to this Release; one test-authoring bug found
  and fixed — see Section 2)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0116: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W (d16,PC),Dn` (byte/word wave). Any write-direction form (does
not exist for this mechanism). Every other SUB addressing-mode
mechanism beyond PC-relative Displacement. CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
(d16,PC),Dn` (PC-relative Displacement's own byte/word wave, mirroring
ADD's own R0082). The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0117_CPU_Sub_PC_Relative_Displacement/
    ├── R0117_CPU_Sub_PC_Relative_Displacement.md   (this document)
    ├── specs/
    │   ├── sub_pcdi_dn_semantics.md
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
