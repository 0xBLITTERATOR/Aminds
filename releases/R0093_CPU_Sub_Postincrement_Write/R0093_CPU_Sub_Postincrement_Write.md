# Release R0093
## CPU Sub: Postincrement Write

**Release ID:** R0093
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0093 decodes and executes `SUB.L Dn,(An)+` — R0091's own write-
direction mirror, mirroring ADD's own R0064 establishment pattern. A
read-modify-write (like R0088's own plain-indirect finding) plus a
postincrement side effect.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape; `MATCH = 0x9198` (from `0x9190`, the
identical `+0x08` ea-mode step R0091 already used deriving `0x9098`
from `0x9090`).

**No new ADR is introduced** — the 92nd consecutive Release reaching
this determination.

Ordering reused unchanged from ADD's own R0064 finding: the read-
modify-write happens at the address register's own CURRENT value —
the same address for both the internal read and the final write — and
the address register is incremented by 4 ONLY AFTER the write (the
LAST of the two Memory operations) succeeds. This extends the "cpu
completely untouched on any failure" invariant to the address
register too.

`tests/machine/test_cpu_sub.c` is **extended in place** with 22 new
tests.

All 22 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that reads the value at the address register's own current
value, subtracts a source Dn from it, writes the difference back to
that same address, and THEN increments the address register by 4.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_PI_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_pi` — one new private handler, read-modify-write
  plus postincrement-on-success
- One new table row in `k_opcode_table` (now one hundred and
  eighty-nine entries)
- Host-Side Automated Validation: 22 new tests / 47 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W Dn,(An)+` (the byte/word write-direction wave)
- Every other SUB addressing-mode mechanism beyond Postincrement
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

R0088 (frozen) — the SUB.L read-modify-write shape for plain
indirect, reused. R0091 (frozen) — the `0xF1F8` MASK and Postincrement
read-direction address-computation machinery. R0064 (frozen, ADD) —
the identical `+0x08` ea-mode MATCH derivation and the postincrement-
on-success-only ordering precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 re .` catch-all row's own allowed-ea legend (`+` confirms
  postincrement as a legal destination class too)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,(An)+`, including
  correct `pc+=2` advancement, the read-modify-write-then-increment
  ordering, and a non-collision proof against SUB.L (An)+,Dn, SUB.L
  Dn,(An), and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 22 new tests / 47 new
  checks (544 total in this suite)

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_pi, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_dn_pi_opcode() helper, 22 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0093 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0093 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (544 checks, including R0011's/
  R0014's/R0087's-R0092's own 497 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0093 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the address register is confirmed incremented by exactly 4, AFTER
  the write succeeds;
- on a destination read failure, the address register is confirmed
  NOT incremented;
- the source register is confirmed completely unchanged;
- full A7/usp/ssp aliasing is confirmed in both privilege modes,
  including the increment applying to usp/ssp themselves;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (An)+,Dn (R0091), SUB.L
  Dn,(An) (R0088), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L D1,(A0)+` at `pc=0x10` with `A0=0x100`, `D1=5`, and
Memory[0x100..0x103]=12, Memory becomes `7`, `A0` becomes `0x104`, and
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

As R0001-R0092: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W Dn,(An)+` (byte/word write-direction wave). Every other SUB
addressing-mode mechanism beyond Postincrement. CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W Dn,(An)+` (Postincrement's own byte/word write-direction
wave, closing the mechanism entirely at every size, both directions).
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0093_CPU_Sub_Postincrement_Write/
    ├── R0093_CPU_Sub_Postincrement_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_pi_semantics.md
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
