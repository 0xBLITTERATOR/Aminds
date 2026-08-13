# Release R0069
## CPU Add: Displacement

**Release ID:** R0069
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0069 decodes and executes `ADD.L (d16,An),Dn` — the FOURTH ADD
addressing-mode mechanism, Displacement, mirroring MOVE's own R0037
establishment pattern. Deliberately scoped to `.L` size, read direction
only. This is the FIRST ADD mechanism with an extension word: `pc` now
advances by 4 instead of 2, and two sequential fallible Memory
operations are relevant even for the read direction.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining ADD's own opmode `010` (long, `<ea>,Dn`, same as R0059) with
ea-mode `101` (displacement). `AM_CPU_OPCODE_ADD_L_DI_DN_MATCH =
0xD0A8`.

**No new ADR is introduced** — the 66th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The effective-address computation — reading a 16-bit signed
displacement extension word at `pc+2`, sign-extending it, and adding
it to the base address register's own value — is reused unchanged
from MOVE's own R0037 finding.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0069 joint ownership), with 27 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the ELEVENTH consecutive Release to leave it
untouched.

All 27 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 16-bit
signed displacement extension word, computes the effective address by
adding it (sign-extended) to a base address register, reads the
32-bit value at that address, adds it to a destination Dn, and
advances `pc` by 4 — leaving `cpu` completely unmodified if EITHER
Memory read fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DI_DN_MASK`/`MATCH` — public constants
- `handle_add_l_di_dn` — one new private handler, reusing
  `read_address_register`, `am_memory_read16`/`read32`, and R0010's
  own CCR formula, all unchanged
- One new table row in `k_opcode_table` (now one hundred and
  forty-seven entries)
- Host-Side Automated Validation: 27 new tests / 56 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(d16,An)` (the write-direction mirror, R0070+)
- `ADD.B/W (d16,An),Dn` / `Dn,(d16,An)` (byte/word waves)
- Every other addressing mode for ADD (indexed, absolute short/long,
  PC-relative, immediate)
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

R0010 (frozen) — the ADD.L CCR formula. R0025 (frozen) —
`read_address_register`. R0037 (frozen, MOVE) — the extension-word-
plus-effective-address formula and the two-fallible-read shape.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (`D` = `(d16,An)`)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (d16,An),Dn`,
  including correct `pc+=4` advancement and correct sign-extended
  displacement arithmetic
- `tests/machine/test_cpu_add.c` extended with 27 new tests / 56 new
  checks (1047 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Displacement mechanism now established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_di_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_di_opcode() helper,
                       27 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0069 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1047 checks, including R0010's/
  R0013's/R0059's-R0068's own 991 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0069 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- positive and negative (sign-extended) displacement are both
  confirmed, including a zero-displacement equivalence test;
- the address register is confirmed to have NO auto-modify side
  effect;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-base is confirmed in both privilege modes, read-only (usp/ssp
  never modified);
- TWO distinct failure points are confirmed via dedicated tests (the
  extension-word read, and the effective-address read after the
  extension word already succeeded — `pc` NOT advanced in either
  case);
- misdecode regression against R0059's own already-frozen
  `ADD.L (An),Dn`, R0063's own already-frozen `ADD.L (An)+,Dn`,
  R0066's own already-frozen `ADD.L -(An),Dn`, R0010's own
  already-frozen `ADD.L Dn,Dn`, and ADDA.L's own opmode-111 shape.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0068's checks, `test_cpu_add`'s extended 1047-check
suite, and the static allocation check — all passing. Given
`ADD.L (8,A0),D1` with `A0` holding `0x100` (whose 32-bit Memory
content at `0x108` is `20`) and `D1` holding `10`, `D1` becomes `30`
and `pc` advances by exactly 4.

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

As R0001-R0068: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,(d16,An)` (write-direction mirror). ADD's own byte/word
displacement waves. Every other addressing mode for ADD. SUB/CMP/AND/
OR/EOR's own `<ea>` support. Every other non-MOVE instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.L
Dn,(d16,An)` (R0070, the write-direction mirror, expected to be a
read-modify-write like every ADD write direction so far — verify fresh
via the cached Musashi opcode-table source rather than assuming). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0068:

```
releases/
└── R0069_CPU_Add_Displacement/
    ├── R0069_CPU_Add_Displacement.md   (this document)
    ├── specs/
    │   ├── add_di_dn_semantics.md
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
