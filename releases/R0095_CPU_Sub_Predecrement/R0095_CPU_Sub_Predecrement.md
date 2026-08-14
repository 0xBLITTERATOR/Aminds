# Release R0095
## CPU Sub: Predecrement

**Release ID:** R0095
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0095 decodes and executes `SUB.L -(An),Dn` — the THIRD of SUB's own
ten addressing-mode mechanisms, mirroring ADD's own R0066
establishment pattern (itself mirroring MOVE's own R0033).
Deliberately scoped to `.L` only, read direction only.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far; `MATCH = 0x90A0`
(from `0x9090`, a `+0x10` step: `mode_value * 8`, mode 4 minus mode 2,
times 8).

**No new ADR is introduced** — the 94th consecutive Release reaching
this determination.

DECREMENT-BEFORE-ACCESS, reused unchanged from ADD's own R0066
finding (itself from MOVE's own R0033): the effective address is
computed by subtracting 4 from `An` FIRST, then that NEW
(already-decremented) value is used as the address for the actual
Memory access — the opposite order from postincrement.

`tests/machine/test_cpu_sub.c` is **extended in place** with 22 new
tests.

All 22 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction) that decrements an address register by 4, reads a 32-bit
value from that new address, subtracts it from a destination Dn.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_PD_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_pd_dn` — one new private handler
- One new table row in `k_opcode_table` (now one hundred and
  ninety-two entries)
- Host-Side Automated Validation: 22 new tests / 46 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.L Dn,-(An)` (the write-direction mirror)
- `SUB.B/W -(An),Dn` (the byte/word wave, including the A7 byte-size
  predecrement exception)
- Every other SUB addressing-mode mechanism beyond Predecrement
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

R0087 (frozen) — the SUB.L CCR formula. R0033 (frozen, MOVE) — the
Predecrement address-computation machinery, reused directly. R0066
(frozen, ADD) — the identical `+0x10` ea-mode MATCH derivation and the
decrement-before-access ordering precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` catch-all row's own allowed-ea legend (`-` confirms
  predecrement as a legal source class)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L -(An),Dn`, including
  correct `pc+=2` advancement, the decrement-before-access ordering,
  and a non-collision proof against SUB.L (An),Dn, SUB.L (An)+,Dn,
  SUB.L Dn,Dn, and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 22 new tests / 46 new
  checks (661 total in this suite)
- SUB's own Predecrement mechanism established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_pd_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_pd_opcode() helper, 22 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0095 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0095 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (661 checks, including R0011's/
  R0014's/R0087's-R0094's own 615 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0095 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the decrement-before-access ordering is confirmed by a dedicated
  test with distinct values at the original and new (decremented)
  addresses;
- on a read failure, the address register is confirmed NOT
  decremented;
- full A7/usp/ssp aliasing is confirmed in both privilege modes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (An),Dn (R0087), SUB.L
  (An)+,Dn (R0091), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111
  shape.

---

# 10. Observable Result

Given `SUB.L -(A0),D1` at `pc=0x10` with `A0=0x104`, `D1=20`, and
Memory[0x100..0x103]=10, `D1` becomes `10`, `A0` becomes `0x100`, and
`pc` advances by exactly 2.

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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0094: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.L Dn,-(An)` (write direction). `SUB.B/W -(An),Dn` (byte/word
wave). Every other SUB addressing-mode mechanism beyond Predecrement.
CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.L Dn,-(An)` (the write-direction mirror, mirroring ADD's own
R0067). The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0095_CPU_Sub_Predecrement/
    ├── R0095_CPU_Sub_Predecrement.md   (this document)
    ├── specs/
    │   ├── sub_pd_dn_semantics.md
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
