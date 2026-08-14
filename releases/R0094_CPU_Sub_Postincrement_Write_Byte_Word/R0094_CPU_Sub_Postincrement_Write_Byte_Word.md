# Release R0094
## CPU Sub: Postincrement Write Byte/Word

**Release ID:** R0094
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0094 decodes and executes `SUB.B Dn,(An)+` and `SUB.W Dn,(An)+` —
R0093's own byte/word second wave for the WRITE (read-modify-write-
plus-postincrement) direction, mirroring ADD's own R0065 write-
direction half and MOVE's own R0031/R0032 establishment pattern for
the A7 exception on the postincrement side effect.

**WITH THIS PAIR, SUB's own Postincrement mechanism is 100% COMPLETE
at all three sizes, both directions** — the SECOND SUB addressing-mode
mechanism (after plain Address Register Indirect) to reach that
state.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0093's own `0xF1F8` MASK shape, with only the opmode field's
own top nibble changing (`100`=byte, `101`=word, versus `110`=long,
R0093).

**No new ADR is introduced** — the 93rd consecutive Release reaching
this determination.

Re-confirmed via the cached Musashi source that both forms are
genuine read-modify-write at their own narrow width. The A7 byte-size
postincrement exception is re-confirmed for SUB's own write direction
too: `SUB.B Dn,(An)+` with `An=A7` advances A7 by 2, not 1, reusing
`postincrement_byte_amount` (R0031) unchanged.

`tests/machine/test_cpu_sub.c` is **extended in place** with 35 new
tests.

All 35 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`/`.W` sizes,
write direction) that read the narrow value at the address register's
own current value, subtract a source Dn from it, write the difference
back to that same address, and THEN increment the address register
(by 1 for byte at non-A7 registers, by 2 for byte at A7, by 2 for
word at any register).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_B_DN_PI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUB_W_DN_PI_MASK`/`MATCH` — public constants
- `handle_sub_b_dn_pi` and `handle_sub_w_dn_pi` — two new private
  handlers, narrow read-modify-write plus postincrement-on-success
- Two new table rows in `k_opcode_table` (now one hundred and
  ninety-one entries)
- Host-Side Automated Validation: 35 new tests / 71 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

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

R0014 (frozen) — the SUB.B/W CCR formula. R0093 (frozen) — the `.L`
write-direction read-modify-write-plus-postincrement shape and
`0xF1F8` MASK. R0031 (frozen, MOVE) — the `postincrement_byte_amount`
helper, reused directly. R0065 (frozen, ADD) — the identical
`0x40`-per-opmode-step MATCH derivation and the A7-exception-on-write
precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 8/16 re .` catch-all rows' own allowed-ea legend (`+` confirms
  postincrement as a legal destination class too)

---

# 7. Outputs

- Two new table entries correctly decoding `SUB.B Dn,(An)+` and
  `SUB.W Dn,(An)+`, including correct `pc+=2` advancement, the
  read-modify-write-then-increment ordering, the A7 byte-size
  exception, and a non-collision proof against SUB.L Dn,(An)+, SUB.B/W
  Dn,(An), and (word only) SUB.B Dn,(An)+ itself
- `tests/machine/test_cpu_sub.c` extended with 35 new tests / 71 new
  checks (615 total in this suite)
- **SUB's own Postincrement mechanism now 100% complete** — all three
  sizes, both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_B_DN_PI / SUB_W_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_b_dn_pi, handle_sub_w_dn_pi,
                    2 table rows)

tests/machine/
    test_cpu_sub.c   (extended: sub_b_dn_pi_opcode()/sub_w_dn_pi_opcode()
                       helpers, 35 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0094 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0094 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (615 checks, including R0011's/
  R0014's/R0087's-R0093's own 544 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0094 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write fact is directly confirmed at each size;
- the A7 byte-size exception (increment by 2, not 1) is confirmed by
  dedicated tests in both privilege modes (byte only);
- a non-A7 register is confirmed to increment by exactly 1 for a byte
  operand, by exactly 2 for a word operand;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed at each size;
- non-collision is confirmed against SUB.L Dn,(An)+ (R0093), SUB.B/W
  Dn,(An) (R0090), and (at word size) SUB.B Dn,(An)+'s own new row.

---

# 10. Observable Result

Given `SUB.B D1,(A0)+` at `pc=0x10` with `A0=0x100`, `D1=5`, and
Memory[0x100]=12, Memory becomes `7`, `A0` becomes `0x101`, and `pc`
advances by exactly 2. `SUB.W D1,(A0)+` behaves identically at word
width, incrementing `A0` by 2.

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

As R0001-R0093: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other SUB addressing-mode mechanism beyond Postincrement.
CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE/non-ADD
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With SUB's own Postincrement
mechanism now fully complete, the natural candidate is
`SUB.L -(An),Dn` (Predecrement, mirroring ADD's own R0066) — the
THIRD of SUB's own ten addressing-mode mechanisms. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0094_CPU_Sub_Postincrement_Write_Byte_Word/
    ├── R0094_CPU_Sub_Postincrement_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── sub_dn_pi_semantics_bw.md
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
