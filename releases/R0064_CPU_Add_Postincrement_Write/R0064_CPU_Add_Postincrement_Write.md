# Release R0064
## CPU Add: Postincrement Write

**Release ID:** R0064
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0064 decodes and executes `ADD.L Dn,(An)+` — R0063's own write-
direction mirror. Like R0060's own plain-indirect finding, this is
NOT a plain write — it is a read-modify-write PLUS a postincrement
side effect deferred until the write succeeds. With this Release,
ADD's own Postincrement mechanism is fully complete at `.L` size,
both directions.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining R0060's own opmode (`110`, long `Dn,<ea>`) with R0063's own
ea-mode (`011`, postincrement). `AM_CPU_OPCODE_ADD_L_DN_PI_MATCH =
0xD198`.

**No new ADR is introduced** — the 59th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The ordering — read-modify-write at the current address, increment
only after the write succeeds — follows this project's own
established convention (from MOVE's R0029/R0030, re-confirmed at
R0063), applied here rather than re-derived.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0064 joint ownership), with 23 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the sixth consecutive Release to leave it
untouched.

All 23 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads the
destination's own current 32-bit value, adds a source Dn to it,
writes the sum back to that same address, THEN increments the address
register by 4 — correctly advancing `pc` by 2 and leaving both `cpu`
(including the address register) completely unmodified on a
destination read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DN_PI_MASK`/`MATCH` — public constants
- `handle_add_l_dn_pi` — one new private handler, a read-modify-write
  plus postincrement, reusing `read_address_register`,
  `write_address_register`, `am_memory_read32`/`write32`, and R0010's
  own CCR formula, all unchanged
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 23 new tests / 51 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W (An)+,Dn` / `Dn,(An)+` (byte/word waves, including the A7
  byte-size exception, not yet re-confirmed for ADD)
- Every other addressing mode for ADD
- SUB/CMP/AND/OR/EOR's own `<ea>` support
- Every other non-MOVE instruction family's own addressing-mode
  support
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

R0010 (frozen) — the ADD.L CCR formula. R0025/R0029 (frozen) —
`read_address_register`, `write_address_register`. R0060 (frozen) —
the read-modify-write handler shape. R0063 (frozen) — the
postincrement-on-success ordering and the `+0x08` ea-mode
substitution pattern.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  `add 32 re .` catch-all row's own legend (`+` = postincrement)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L Dn,(An)+`, including
  correct `pc+=2` advancement and correct post-write increment
- `tests/machine/test_cpu_add.c` extended with 23 new tests / 51 new
  checks (504 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Postincrement matrix now 100% COMPLETE at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DN_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_pi, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_dn_pi_opcode() helper,
                       23 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0064 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (504 checks, including R0010's/
  R0013's/R0059's-R0063's own 453 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0064 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write-plus-postincrement fact is confirmed via
  dedicated tests;
- the address register is confirmed incremented by exactly 4 AFTER
  the write;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-destination-address is confirmed in both privilege modes, with
  usp/ssp themselves incrementing;
- R0063's own already-frozen `ADD.L (An)+,Dn` and R0060's own already-
  frozen `ADD.L Dn,(An)` are confirmed to still decode to their own
  real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0063's checks, `test_cpu_add`'s extended 504-check
suite, and the static allocation check — all passing. Given
`ADD.L D1,(A0)+` with `A0` holding `0x100` (whose 32-bit Memory
content is `7`) and `D1` holding `5`, that Memory location becomes
`12`, `A0` becomes `0x104`, `D1` stays `5`, and `pc` advances by
exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_add` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0063: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W postincrement byte/word waves. Every other addressing mode
for ADD. SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other
non-MOVE instruction family's own addressing-mode support. JMP, JSR.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.B/W
(An)+,Dn` (R0065, the byte/word read wave, mirroring R0031's own
pattern, re-confirming MOVE's own A7 byte-size postincrement exception
for ADD). The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0063:

```
releases/
└── R0064_CPU_Add_Postincrement_Write/
    ├── R0064_CPU_Add_Postincrement_Write.md   (this document)
    ├── specs/
    │   ├── add_dn_pi_semantics.md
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
