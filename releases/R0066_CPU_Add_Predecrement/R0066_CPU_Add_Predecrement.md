# Release R0066
## CPU Add: Predecrement

**Release ID:** R0066
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0066 decodes and executes `ADD.L -(An),Dn` — ADD's own THIRD
addressing-mode mechanism, Predecrement, mirroring MOVE's own R0033
establishment pattern (as R0059 did for plain indirect and R0063 did
for postincrement). Deliberately scoped to `.L` size, read direction
only.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining ADD's own opmode `010` (long, `<ea>,Dn`, same as R0059) with
ea-mode `100` (predecrement). `AM_CPU_OPCODE_ADD_L_PD_DN_MATCH =
0xD0A0`.

**No new ADR is introduced** — the 62nd consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

Predecrement's own defining fact — decrement-before-access, computing
the new (decremented) address FIRST and performing the Memory
operation AT that address — is reused unchanged from MOVE's own R0033
finding, re-confirmed via a dedicated test.

**A correction was made during this Release's own Gate 0**: an earlier
draft of `CPU_MILESTONE_STATE.md` incorrectly assumed the address
register is decremented even on a failed read. Direct inspection of
MOVE's own `handle_move_l_pd_dn` before implementation began corrected
this — the address register is untouched on failure, the same
invariant postincrement already follows. See the corrective `chore:`
commit preceding this Release's own feature commit.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0066 joint ownership), with 22 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the EIGHTH consecutive Release to leave it
untouched.

All 22 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that computes the
decremented address FIRST, reads the source value at that new address,
adds it to the destination Dn, and only then commits both the result
and the decremented address register — leaving `cpu` completely
unmodified on a failed read.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_PD_DN_MASK`/`MATCH` — public constants
- `handle_add_l_pd_dn` — one new private handler, reusing
  `read_address_register`, `write_address_register`,
  `am_memory_read32`, and R0010's own CCR formula, all unchanged
- One new table row in `k_opcode_table` (now one hundred and forty-one
  entries)
- Host-Side Automated Validation: 22 new tests / 49 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,-(An)` (the write-direction mirror, R0067+)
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
`read_address_register`, `write_address_register`. R0033/R0034
(frozen, MOVE) — the decrement-before-access ordering and failure
invariant. R0059 (frozen) — the plain-indirect `.L` read match this
Release's own MATCH is derived from.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (`-` = predecrement)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L -(An),Dn`, including
  correct `pc+=2` advancement and correct decrement-then-access
  ordering
- `tests/machine/test_cpu_add.c` extended with 22 new tests / 49 new
  checks (742 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Predecrement mechanism now established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_PD_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_pd_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_pd_opcode() helper,
                       22 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0066 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (742 checks, including R0010's/
  R0013's/R0059's-R0065's own 693 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0066 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the decrement-before-access ordering is confirmed via a dedicated
  distinct-poison-value test;
- the address register is confirmed decremented by exactly 4;
- the failure invariant (address register untouched on a failed read)
  is re-confirmed, not assumed;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-source-address is confirmed in both privilege modes, with
  usp/ssp themselves decrementing;
- misdecode regression against R0059's own already-frozen
  `ADD.L (An),Dn`, R0063's own already-frozen `ADD.L (An)+,Dn`, R0010's
  own already-frozen `ADD.L Dn,Dn`, and ADDA.L's own opmode-111 shape.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0065's checks, `test_cpu_add`'s extended 742-check
suite, and the static allocation check — all passing. Given
`ADD.L -(A0),D1` with `A0` holding `0x104` (whose 32-bit Memory content
at `0x100` is `5`) and `D1` holding `10`, `D1` becomes `15`, `A0`
becomes `0x100`, and `pc` advances by exactly 2.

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

As R0001-R0065: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,-(An)` (write-direction mirror). ADD's own byte/word
predecrement waves. Every other addressing mode for ADD. SUB/CMP/AND/
OR/EOR's own `<ea>` support. Every other non-MOVE instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.L
Dn,-(An)` (R0067, the write-direction mirror, expected to be a
read-modify-write like every ADD write direction so far — verify fresh
via the cached Musashi opcode-table source rather than assuming). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0065:

```
releases/
└── R0066_CPU_Add_Predecrement/
    ├── R0066_CPU_Add_Predecrement.md   (this document)
    ├── specs/
    │   ├── add_pd_dn_semantics.md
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
