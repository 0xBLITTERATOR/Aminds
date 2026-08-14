# Release R0091
## CPU Sub: Postincrement

**Release ID:** R0091
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0091 decodes and executes `SUB.L (An)+,Dn` — the SECOND of SUB's own
ten addressing-mode mechanisms, mirroring ADD's own R0063
establishment pattern (itself mirroring MOVE's own R0029).
Deliberately scoped to `.L` size, read direction only.

---

# 2. Architectural Rationale

Reuses MOVE's own `read_address_register`/`write_address_register`
pair completely unchanged: the value is read from the CURRENT
address, THEN (only on a successful read) the address register is
incremented by 4 — the identical ordering `handle_add_l_pi_dn`
(R0063) already established, now confirmed to hold across a SECOND
mnemonic boundary (MOVE→ADD at R0063, ADD→SUB here).

**No new ADR is introduced** — the 90th consecutive Release reaching
this determination.

Same `0xF1F8` MASK shape as every SUB row so far; `MATCH = 0x9098`
(from `0x9090`, the identical `+0x08` ea-mode step ADD's own R0063
used deriving `0xD098` from `0xD090`).

`tests/machine/test_cpu_sub.c` is **extended in place** with 21 new
tests.

All 21 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size, read
direction) that reads a 32-bit value from the CURRENT address held in
an address register, subtracts it from a destination Dn, and THEN
increments the address register by 4.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_PI_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_pi_dn` — one new private handler
- One new table row in `k_opcode_table` (now one hundred and
  eighty-six entries)
- Host-Side Automated Validation: 21 new tests / 48 new checks added
  to `tests/machine/test_cpu_sub.c` (extended, not forked)

### Excluded

- `SUB.L Dn,(An)+` — does not exist on real hardware (Postincrement
  is never a legal destination in the register-to-effective-address
  direction the way plain indirect is; to be re-confirmed, not
  assumed, whenever SUB's own Postincrement write direction is
  considered)
- `SUB.B/W (An)+,Dn` (the byte/word wave, including the A7 byte-size
  exception)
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

R0087 (frozen) — the SUB.L CCR formula reused for a Memory-sourced
operand. R0029 (frozen, MOVE) — the Postincrement address-computation
machinery, reused directly. R0063 (frozen, ADD) — the identical
`+0x08` ea-mode MATCH derivation and the read-before-increment
ordering precedent.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `sub 32 er .` catch-all row's own allowed-ea legend (`+` confirms
  postincrement as a legal source class)

---

# 7. Outputs

- One new table entry correctly decoding `SUB.L (An)+,Dn`, including
  correct `pc+=2` advancement, the read-before-increment ordering, and
  a non-collision proof against SUB.L (An),Dn, SUB.L Dn,Dn, and
  SUBA.L
- `tests/machine/test_cpu_sub.c` extended with 21 new tests / 48 new
  checks (422 total in this suite)
- SUB's own Postincrement mechanism established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_pi_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (extended: sub_l_pi_opcode() helper, 21 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
every other pre-R0091 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0091 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (422 checks, including R0011's/
  R0014's/R0087's-R0090's own 374 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0091 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the address register is confirmed incremented by exactly 4, AFTER
  the read;
- the read-before-increment ordering is confirmed by a dedicated test
  (different values at the pre- and post-increment addresses);
- on a read failure, the address register is confirmed NOT
  incremented;
- full A7/usp/ssp aliasing is confirmed in both privilege modes,
  including the increment applying to usp/ssp themselves;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed;
- non-collision is confirmed against SUB.L (An),Dn (R0087), SUB.L
  Dn,Dn (R0011), and SUBA.L's own opmode-111 shape.

---

# 10. Observable Result

Given `SUB.L (A0)+,D1` at `pc=0x10` with `A0=0x100`, `D1=12`, and
Memory[0x100..0x103]=5, `D1` becomes `7`, `A0` becomes `0x104`, and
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

As R0001-R0090: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`SUB.L Dn,(An)+` (does not exist on real hardware). `SUB.B/W
(An)+,Dn` (byte/word wave). Every other SUB addressing-mode mechanism
beyond Postincrement. CMP/AND/OR/EOR's own `<ea>` support. Every
other non-MOVE/non-ADD instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
`SUB.B/W (An)+,Dn` (Postincrement's own byte/word wave, mirroring
ADD's own R0065, including the A7 byte-size exception to be
re-confirmed there fresh). The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0091_CPU_Sub_Postincrement/
    ├── R0091_CPU_Sub_Postincrement.md   (this document)
    ├── specs/
    │   ├── sub_pi_dn_semantics.md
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
