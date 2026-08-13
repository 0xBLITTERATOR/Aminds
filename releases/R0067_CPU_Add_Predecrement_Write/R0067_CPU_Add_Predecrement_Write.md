# Release R0067
## CPU Add: Predecrement Write

**Release ID:** R0067
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0067 decodes and executes `ADD.L Dn,-(An)` — R0066's own write-
direction mirror. Like R0060's own plain-indirect finding and R0064's
own postincrement-write finding, this is NOT a plain write — it is a
read-modify-write PLUS a decrement-before-access side effect. With
this Release, ADD's own Predecrement mechanism is fully complete at
`.L` size, both directions.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining R0060's own opmode (`110`, long `Dn,<ea>`) with R0066's own
ea-mode (`100`, predecrement). `AM_CPU_OPCODE_ADD_L_DN_PD_MATCH =
0xD1A0`.

**No new ADR is introduced** — the 63rd consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The ordering — the new (decremented) address computed first, both the
internal read and the final write happening at that address, and the
address register only committed after the write succeeds — combines
R0060's own read-modify-write shape with R0066's own decrement-before-
access ordering, applied here rather than re-derived.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0067 joint ownership), with 23 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the NINTH consecutive Release to leave it
untouched.

All 23 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that computes the
decremented address first, reads the destination's own current value
at that address, adds a source Dn to it, writes the sum back to the
SAME (new) address, then commits the decremented address register —
leaving `cpu` and Memory completely unmodified on a failed read.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DN_PD_MASK`/`MATCH` — public constants
- `handle_add_l_dn_pd` — one new private handler, a read-modify-write
  plus decrement-before-access, reusing `read_address_register`,
  `write_address_register`, `am_memory_read32`/`write32`, and R0010's
  own CCR formula, all unchanged
- One new table row in `k_opcode_table` (now one hundred and
  forty-two entries)
- Host-Side Automated Validation: 23 new tests / 55 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W -(An),Dn` / `Dn,-(An)` (byte/word waves, including the A7
  PREdecrement exception, not yet re-confirmed for ADD)
- Every other addressing mode for ADD (displacement, indexed, absolute
  short/long, PC-relative, immediate)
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
the read-modify-write handler shape. R0066 (frozen) — the decrement-
before-access ordering and the `+0x10` ea-mode substitution pattern.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 re .` catch-all row's own legend (`-` = predecrement)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L Dn,-(An)`, including
  correct `pc+=2` advancement and correct decrement-then-commit
  ordering
- `tests/machine/test_cpu_add.c` extended with 23 new tests / 55 new
  checks (797 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Predecrement matrix now 100% COMPLETE at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_pd, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_dn_pd_opcode() helper,
                       23 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0067 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (797 checks, including R0010's/
  R0013's/R0059's-R0066's own 742 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0067 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write-plus-decrement fact is confirmed via dedicated
  tests, including a poison value proving the original address is
  never written;
- the address register is confirmed decremented by exactly 4 AFTER
  the write;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-destination-address is confirmed in both privilege modes, with
  usp/ssp themselves decrementing;
- R0066's own already-frozen `ADD.L -(An),Dn`, R0060's own already-
  frozen `ADD.L Dn,(An)`, and R0064's own already-frozen
  `ADD.L Dn,(An)+` are confirmed to still decode to their own real
  effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0066's checks, `test_cpu_add`'s extended 797-check
suite, and the static allocation check — all passing. Given
`ADD.L D1,-(A0)` with `A0` holding `0x104` (whose 32-bit Memory
content at `0x100` is `7`) and `D1` holding `5`, that Memory location
becomes `12`, `A0` becomes `0x100`, `D1` stays `5`, and `pc` advances
by exactly 2.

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

As R0001-R0066: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W predecrement byte/word waves. Every other addressing mode for
ADD. SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.B/W
-(An),Dn` (R0068, the byte/word predecrement read wave, mirroring
R0035's own pattern, re-confirming MOVE's own A7 PREdecrement
exception for ADD). The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0066:

```
releases/
└── R0067_CPU_Add_Predecrement_Write/
    ├── R0067_CPU_Add_Predecrement_Write.md   (this document)
    ├── specs/
    │   ├── add_dn_pd_semantics.md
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
