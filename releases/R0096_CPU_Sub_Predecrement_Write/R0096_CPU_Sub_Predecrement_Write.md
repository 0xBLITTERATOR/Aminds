# Release R0096
## CPU Sub: Predecrement Write

**Release ID:** R0096
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0096 decodes and executes `SUB.L Dn,-(An)` — R0095's own
write-direction mirror, completing SUB's own Predecrement mechanism
at `.L` size across both directions. Mirrors ADD's own R0067
establishment pattern.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far; `MATCH = 0x91A0`
(from `0x90A0`, the `+0x100` opmode step from read-direction opmode
`010` to write-direction opmode `110`, the same step independently
confirmed at every prior SUB write-direction wave — R0088, R0090,
R0093, R0094).

**No new ADR is introduced** — the 95th consecutive Release reaching
this determination.

READ-MODIFY-WRITE plus DECREMENT-BEFORE-ACCESS, both reused unchanged:
the read-modify-write shape from R0088's own SUB write-direction
finding (re-confirmed fresh via direct Musashi inspection at this
Release, as at every prior SUB write-direction wave), and the
decrement-before-access ordering from R0095's own read-direction
finding (itself from ADD's own R0066/MOVE's own R0033) — the address
register is written back only after the WRITE succeeds, not the read,
mirroring R0093's own postincrement-on-write-success precedent.

`tests/machine/test_cpu_sub.c` is **extended in place** with 21 new
tests.

Two test-authoring bugs were found and fixed during Gate 4 (see
`tests/README.md`) — both caught by the full verify run, neither
survived to the frozen state.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, write
direction) that decrements an address register by 4, reads the OLD
32-bit value at that new address, subtracts a source Dn from it, and
writes the result back to that same new address — only advancing the
address register after the write succeeds.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_PD_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_pd` — one new private handler
- One new table row in `k_opcode_table` (now one hundred and
  ninety-three entries)
- Host-Side Automated Validation: 21 new tests / 46 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.B/W -(An),Dn` (the byte/word read-direction wave, including the
  A7 byte-size predecrement exception)
- `SUB.B/W Dn,-(An)` (the byte/word write-direction wave)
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

R0088 (frozen) — the SUB write-direction read-modify-write shape and
CCR formula. R0095 (frozen) — the decrement-before-access ordering.
R0067 (frozen, ADD) — the identical `+0x100` opmode MATCH derivation
and write-back-only-on-success precedent applied to Predecrement.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) —
  `M68KMAKE_OP(sub, 32, ., pd)`'s own read-modify-write shape,
  independently re-confirmed for this Release

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L Dn,-(An)`, including
  correct `pc+=2` advancement, the decrement-before-access ordering,
  write-back-only-on-success, and a non-collision proof against
  SUB.L Dn,(An), SUB.L Dn,(An)+, and SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 21 new tests / 46 new
  checks (707 total in this suite)
- SUB's own Predecrement mechanism established at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_pd, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_dn_pd_opcode() helper, 21 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0096 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0096 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (707 checks, including R0011's/
  R0014's/R0087's-R0095's own 661 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0096 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the decrement-before-access ordering is confirmed by a dedicated
  test with distinct values at the original and new (decremented)
  addresses;
- write-back-only-on-success is confirmed: on a read failure the
  address register is NOT decremented; on a write failure the address
  register is STILL not decremented and Dn is unchanged;
- full A7/usp/ssp aliasing is confirmed in both privilege modes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L Dn,(An) (R0088), SUB.L
  Dn,(An)+ (R0093), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L D1,-(A0)` at `pc=0x10` with `A0=0x104`, `D1=10`, and
Memory[0x100..0x103]=20, Memory[0x100..0x103] becomes `10`, `A0`
becomes `0x100`, `D1` stays `10`, and `pc` advances by exactly 2.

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

As R0001-R0095: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.B/W -(An),Dn` (byte/word read wave). `SUB.B/W Dn,-(An)` (byte/word
write wave). Every other SUB addressing-mode mechanism beyond
Predecrement. CMP/AND/OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD instruction family's own addressing-mode support.
JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W -(An),Dn` (Predecrement's own byte/word read wave, mirroring
ADD's own R0068, including re-confirming the A7 byte-size predecrement
exception fresh for SUB). The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0096_CPU_Sub_Predecrement_Write/
    ├── R0096_CPU_Sub_Predecrement_Write.md   (this document)
    ├── specs/
    │   ├── sub_dn_pd_semantics.md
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
