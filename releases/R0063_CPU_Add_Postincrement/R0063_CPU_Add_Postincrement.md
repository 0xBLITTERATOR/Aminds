# Release R0063
## CPU Add: Postincrement

**Release ID:** R0063
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0063 decodes and executes `ADD.L (An)+,Dn` — the SECOND ADD
addressing-mode mechanism, Postincrement, mirroring MOVE's own R0029
establishment pattern, now that ADD's own plain Address Register
Indirect matrix is fully complete (R0059-R0062).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing ADD's own `0xF1F8` MASK shape with the effective-address mode
field changed from `010` to `011`. `AM_CPU_OPCODE_ADD_L_PI_DN_MATCH =
0xD098` (from `0xD090`, the identical `+0x08` step MOVE's own R0029
already used).

**No new ADR is introduced** — the 58th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

`read_address_register`/`write_address_register` (R0025/R0029) are
reused byte-for-byte unchanged: the value is read from the current
address, and only on a successful read is the address register
incremented by 4 — confirming `write_address_register` is genuinely
reusable across a mnemonic boundary, the same confirmation
`read_address_register` already received at R0059.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0063 joint ownership), with 22 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the fifth consecutive Release to leave it
untouched.

All 22 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
value from the CURRENT address held in an address register, adds it
to a destination Dn, THEN increments the address register by 4 —
correctly advancing `pc` by 2 and leaving `cpu` completely unmodified
(including the address register) on the single possible read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_PI_DN_MASK`/`MATCH` — public constants, reusing
  ADD's own `0xF1F8` MASK shape
- `handle_add_l_pi_dn` — one new private handler, reusing
  `read_address_register`, `write_address_register`, and R0010's own
  CCR formula, all unchanged
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 22 new tests / 49 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(An)+` (write direction)
- `ADD.B/W (An)+,Dn` / `Dn,(An)+` (byte/word waves, including the A7
  byte-size exception, not yet re-confirmed for ADD)
- Every other addressing mode for ADD (predecrement, displacement,
  indexed, absolute short/long, PC-relative displacement/indexed,
  immediate)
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

R0010 (frozen) — the ADD.L CCR formula, reused unchanged. R0025/R0029
(frozen) — `read_address_register`, `write_address_register`, reused
unchanged at ADD's own new call site. R0059 (frozen) — the `0xF1F8`
MASK shape and opmode-based derivation pattern.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (`+` = postincrement)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (An)+,Dn`, including
  correct `pc+=2` advancement and correct post-read increment
- `tests/machine/test_cpu_add.c` extended with 22 new tests / 49 new
  checks (453 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Confirmation that `write_address_register` is genuinely reusable
  across a mnemonic boundary

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_PI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_pi_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_pi_opcode() helper,
                       22 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0063 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (453 checks, including R0010's/
  R0013's/R0059's/R0060's/R0061's/R0062's own 404 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0063 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-before-increment ordering is confirmed via a dedicated
  test with distinct pre/post values;
- the address register is confirmed NOT incremented on a failed read;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-base is confirmed in both privilege modes, with usp/ssp
  themselves incrementing;
- R0059's own already-frozen `ADD.L (An),Dn` and R0010's own already-
  frozen `ADD.L Dn,Dn` are confirmed to still decode to their own real
  effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0062's checks, `test_cpu_add`'s extended 453-check
suite, and the static allocation check — all passing. Given
`ADD.L (A0)+,D1` with `A0` holding `0x100` (whose 32-bit Memory
content is `7`) and `D1` holding `5`, `D1` becomes `12`, `A0` becomes
`0x104`, and `pc` advances by exactly 2.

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

As R0001-R0062: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.L Dn,(An)+ (write direction). ADD.B/W postincrement byte/word
waves. Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's own
`<ea>` support. Every other non-MOVE instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.L
Dn,(An)+` (R0064, the write-direction mirror, mirroring R0029->R0030's
own pattern, expected to be a read-modify-write with a postincrement
side effect, reusing R0060's own read-modify-write shape). The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0062:

```
releases/
└── R0063_CPU_Add_Postincrement/
    ├── R0063_CPU_Add_Postincrement.md   (this document)
    ├── specs/
    │   ├── add_pi_dn_semantics.md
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
