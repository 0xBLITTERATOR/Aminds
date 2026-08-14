# Release R0121
## CPU Sub: Immediate

**Release ID:** R0121
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0121 decodes and executes `SUB.L #imm,Dn` — the TENTH AND FINAL of
SUB's own ten addressing-mode mechanisms (Immediate), mirroring ADD's
own R0085 establishment pattern (itself mirroring MOVE's own R0057).
Deliberately scoped to `.L` only, its own only direction (this
mechanism has no write direction on real hardware — see Section 2).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0119/R0120; only the MATCH's own low 3
bits change to `100` (vs `011` PC-relative Indexed). `MATCH = 0x90BC`
(from R0119's own `0x90BB`, continuing the sub-mode-increments-by-1
arithmetic already confirmed across FIVE successive steps at the
MOVE/ADD mnemonic boundaries, now a SIXTH at SUB's own).

**No new ADR is introduced** — the 120th consecutive Release reaching
this determination.

**THE KEY NEW FACT**, reused directly from ADD's own R0085/MOVE's own
R0057 finding: immediate operands are NOT fetched via any
effective-address computation at all — the extension word(s)
themselves ARE the operand's own value. This is the FIRST SUB
addressing-mode handler with only ONE fallible Memory operation total
(the value read itself), rather than the extension-word-read-then-
effective-address-read shape every prior SUB mode-111 sub-form has
required.

**THIS MECHANISM HAS NO WRITE DIRECTION, BY CONSTRUCTION** — for a
GENUINELY DIFFERENT REASON than either PC-relative mechanism
(R0117/R0119), independently re-confirmed for SUB via direct
inspection of the cached Musashi source: the `sub 32 re .` row's own
allowed-ea legend (`A+-DXWL...`) has no uppercase `I` letter — an
immediate value has no address at all to write back to; "SUB.L
Dn,#imm" is not merely forbidden by hardware convention, it is not
even semantically well-formed.

`tests/machine/test_cpu_sub.c` is **extended in place** with 20 new
tests, adapting ADD's own R0085 test template for SUB's own
subtraction semantics and non-commutative operand order — the largest
non-collision proof in SUB's own history, checking against all nine
prior mechanisms plus Dn,Dn and SUBA.

**Zero test-authoring bugs — all 20 new tests passed on the first full
build/test run.**

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction, the mechanism's own only direction) that reads a 32-bit
immediate value directly from the two extension words following the
opcode, and subtracts it from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_IMM_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_imm_dn` — one new private handler
- One new table row in `k_opcode_table` (now two hundred and
  thirty-two entries)
- Host-Side Automated Validation: 20 new tests / 36 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W #imm,Dn` (the byte/word wave — closes SUB's own entire
  addressing-mode surface once done)
- Any write-direction form (does not exist on real hardware for this
  mechanism)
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

R0087 (frozen) — SUB's own `.L` CCR formula. R0113 (frozen) — SUB's
own single-32-bit-read big-endian byte order. ADD's own R0085 (frozen,
itself reusing MOVE's own R0057) — the immediate-is-the-value-not-an-
address finding and the "no write direction" reasoning, both
independently re-confirmed here via direct Musashi inspection.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` row (allowed-ea legend `A+-DXWLdxI`, confirming
  immediate as a legal source) and the `sub 32 re .` row (allowed-ea
  legend `A+-DXWL...`, confirming its absence as a legal destination)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L #imm,Dn`, including
  correct `pc+=6` advancement and a non-collision proof against all
  nine prior SUB addressing-mode mechanisms plus SUB.L Dn,Dn (R0011)
  and SUBA.L — the largest such proof SUB's own addressing-mode
  surface will ever require
- `tests/machine/test_cpu_sub.c` extended with 20 new tests / 36 new
  checks (2079 total in this suite)
- SUB's own Immediate mechanism established at `.L` size, its own only
  direction — the TENTH of SUB's own ten addressing-mode mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_imm_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (sub_l_imm_opcode() helper, 20 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`CMakeLists.txt`, and every other pre-R0121 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0121 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (2079 checks, including R0011's/
  R0014's/R0087's-R0120's own 2043 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0121 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- ONLY ONE fallible operation is confirmed (no "effective address read
  failure" test category applies);
- full isolation confirms EVERY A register/usp/ssp is completely
  untouched — no register operand of any role whatsoever;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- determinism and N-times-repeated reproducibility are both confirmed;
- non-collision is confirmed against all nine prior SUB addressing-mode
  mechanisms, SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L #8,D1` at `pc=0x10` with `D1=20`, `D1` becomes `12`, and
`pc` advances by exactly 6.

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

As R0001-R0120: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W #imm,Dn` (byte/word wave). Any write-direction form (does not
exist for this mechanism). CMP/AND/OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `SUB.B/W
#imm,Dn` (Immediate's own byte/word wave, mirroring ADD's own R0086)
— completing SUB's own ENTIRE addressing-mode surface. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0121_CPU_Sub_Immediate/
    ├── R0121_CPU_Sub_Immediate.md   (this document)
    ├── specs/
    │   ├── sub_imm_dn_semantics.md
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
