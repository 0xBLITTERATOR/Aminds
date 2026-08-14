# Release R0098
## CPU Sub: Predecrement Write Byte/Word

**Release ID:** R0098
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0098 decodes and executes `SUB.B Dn,-(An)` and `SUB.W Dn,-(An)` —
Predecrement's own byte/word second wave for the WRITE direction,
closing SUB's own Predecrement mechanism entirely at every size, both
directions — the THIRD SUB addressing-mode mechanism to reach full
completion, mirroring ADD's own R0068 write-direction counterpart.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as every SUB row so far — opmode field's own
top nibble changes: `100`=byte, `101`=word (vs `110`=long, R0096),
ea-mode stays `100` (predecrement). `MATCH = 0x9120` (byte, from
R0097's own `0x9020`) and `MATCH = 0x9160` (word, from R0097's own
`0x9060`) — the established `+0x100` opmode step R0096 already used.

**No new ADR is introduced** — the 97th consecutive Release reaching
this determination.

READ-MODIFY-WRITE at narrow width, combining R0096's own `.L`-size
write-direction ordering (decrement-before-access,
write-back-only-on-success) with R0090's own byte/word write-direction
finding for plain indirect (genuine narrow read/write, not a wider
operation masked down) — re-confirmed fresh via Musashi's own
`M68KMAKE_OP(sub, 8/16, ., pd)`.

*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR THE
WRITE DIRECTION FOR THE FIRST TIME ***: previously only confirmed for
SUB's own READ direction at R0097 — `SUB.B Dn,-(A7)` decrements A7 by
2, not 1, mirroring R0094's own postincrement write-direction
re-confirmation exactly.

`tests/machine/test_cpu_sub.c` is **extended in place** with 42 new
tests.

All 42 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte and word
sizes, write direction) that decrement an address register (by 1 for
byte, unless An is A7 in which case by 2; by 2 for word always),
genuinely narrow read-modify-write at that new address, subtracting a
source Dn from the old Memory value and writing the result back — only
advancing the address register after the write succeeds.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUB_W_DN_PD_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_pd`, `handle_sub_w_dn_pd` — two new private handlers
- Two new table rows in `k_opcode_table` (now one hundred and
  ninety-seven entries)
- Host-Side Automated Validation: 42 new tests / 82 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- Every other SUB addressing-mode mechanism beyond Predecrement
  (Displacement, Indexed, Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, Immediate)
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

R0096 (frozen) — the `.L`-size write-direction ordering. R0097
(frozen) — the byte/word MATCH derivation and the A7 byte-size
predecrement exception (read direction). R0090 (frozen) — the
byte/word write-direction narrow read-modify-write shape for plain
indirect. R0094 (frozen) — the A7 byte-size exception re-confirmation
precedent for a write direction.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 re .` catch-all rows' own allowed-ea legend (`-` confirms
  predecrement as a legal destination class at these sizes too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,-(An)` and
  `SUB.W Dn,-(An)`, including correct `pc+=2` advancement, the
  decrement-before-access ordering, write-back-only-on-success, the A7
  byte-size predecrement exception (byte only, write direction), and a
  non-collision proof against SUB's own read-direction predecrement
  rows, plain-indirect/postincrement write rows, the `.L` predecrement
  write row, and SUBA
- `tests/machine/test_cpu_sub.c` extended with 42 new tests / 82 new
  checks (870 total in this suite)
- **SUB's own Predecrement mechanism is now 100% COMPLETE at all three
  sizes, both directions — the THIRD of SUB's own ten mechanisms to
  reach that state**, mirroring ADD's own R0066-R0068 three-Release
  milestone

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_PD, SUB_W_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_pd, handle_sub_w_dn_pd, 2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_dn_pd_opcode()/sub_w_dn_pd_opcode()
                       helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0098 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0098 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (870 checks, including R0011's/
  R0014's/R0087's-R0097's own 788 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0098 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the decrement-before-access ordering and write-back-only-on-success
  are confirmed at both sizes via dedicated tests;
- the A7 byte-size predecrement exception is confirmed at byte size
  for the WRITE direction (both privilege modes) and confirmed NOT
  needed at word size;
- on a read failure, the address register is confirmed NOT decremented
  at either size;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed per size;
- non-collision is confirmed against SUB's own predecrement-read
  (R0097), plain-indirect-write (R0090), postincrement-write (R0094),
  `.L`-predecrement-write (R0096), and SUBA.L's own opmode-111 shape,
  at each size.

---

# 10. Observable Result

Given `SUB.B D1,-(A0)` at `pc=0x10` with `A0=0x101`, `D1=5`, and
Memory[0x100]=12, Memory[0x100] becomes `7`, `A0` becomes `0x100`, and
`pc` advances by exactly 2. Given `SUB.B D1,-(A7)` in user mode with
`usp=0x102`, `usp` becomes `0x100` (decremented by 2, not 1).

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

As R0001-R0097: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond Predecrement
(Displacement, Indexed, Absolute Short, Absolute Long, PC-relative
Displacement, PC-relative Indexed, Immediate). CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE/non-ADD instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With Predecrement now 100% complete
(R0087-R0098 have closed three of SUB's own ten mechanisms), the
natural candidate is `SUB.L (d16,An),Dn` (Displacement, the FOURTH SUB
mechanism, mirroring ADD's own R0069 establishment pattern). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0098_CPU_Sub_Predecrement_Write_Byte_Word/
    ├── R0098_CPU_Sub_Predecrement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_pd_semantics_bw.md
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
