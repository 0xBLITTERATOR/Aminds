# Release R0073
## CPU Add: Indexed Write

**Release ID:** R0073
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0073 decodes and executes `ADD.L Dn,(d8,An,Xn)` — R0072's own write-
direction mirror. Like every prior ADD write direction, this is NOT a
plain write — it is a read-modify-write PLUS the brief-extension-word
fetch R0072 already established. With this Release, ADD's own Indexed
mechanism is fully complete at `.L` size, both directions.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining R0060's own opmode (`110`, long `Dn,<ea>`) with R0072's own
ea-mode (`110`, indexed). `AM_CPU_OPCODE_ADD_L_DN_IX_MATCH = 0xD1B0`.

**No new ADR is introduced** — the 71st consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The ordering — the brief extension word read first, then the
destination read-modify-write at the resulting three-term-sum
effective address — combines R0060's own read-modify-write shape with
R0072's own extension-word-first ordering, applied here rather than
re-derived. THREE fallible Memory operations appear in this handler,
mirroring R0070's own Displacement-write finding structurally.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0073 joint ownership), with 23 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the FIFTEENTH consecutive Release to leave it
untouched.

All 23 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a brief
extension word, computes the three-term-sum effective address, reads
the destination's own current 32-bit value there, adds a source Dn to
it, writes the sum back to that same effective address, then advances
`pc` by 4 — leaving `cpu` and Memory completely unmodified if ANY of
the three Memory operations fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DN_IX_MASK`/`MATCH` — public constants
- `handle_add_l_dn_ix` — one new private handler, a read-modify-write
  plus extension-word fetch, reusing `read_address_register`,
  `am_memory_read16`/`read32`/`write32`, and R0010's own CCR formula,
  all unchanged
- One new table row in `k_opcode_table` (now one hundred and
  fifty-four entries)
- Host-Side Automated Validation: 23 new tests / 50 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W (d8,An,Xn),Dn` / `Dn,(d8,An,Xn)` (byte/word waves)
- Every other addressing mode for ADD (absolute short/long,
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
- A scale factor / full-format extension word (68020+ only)

---

# 5. Dependencies

R0010 (frozen) — the ADD.L CCR formula. R0025 (frozen) —
`read_address_register`. R0060 (frozen) — the read-modify-write
handler shape. R0072 (frozen) — the brief-extension-word decode, the
three-term-sum formula, and the `+0x20` ea-mode substitution pattern.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 re .` catch-all row's own legend (`X` = `(d8,An,Xn)`)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L Dn,(d8,An,Xn)`,
  including correct `pc+=4` advancement and correct three-term-sum
  arithmetic
- `tests/machine/test_cpu_add.c` extended with 23 new tests / 50 new
  checks (1366 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Indexed matrix now 100% COMPLETE at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_ix, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_dn_ix_opcode() helper,
                       23 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0073 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1366 checks, including R0010's/
  R0013's/R0059's-R0072's own 1316 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0073 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write-plus-brief-extension-word fact is confirmed
  via dedicated tests, including a poison value proving the base-alone
  address is never written;
- the address register (base AND index) is confirmed unaffected;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-base AND A7-as-index are both confirmed in both privilege
  modes;
- R0072's own already-frozen `ADD.L (d8,An,Xn),Dn`, R0060's own
  already-frozen `ADD.L Dn,(An)` are confirmed to still decode to
  their own real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0072's checks, `test_cpu_add`'s extended 1366-check
suite, and the static allocation check — all passing. Given
`ADD.L D1,(4,A0,D2.L)` with `A0` holding `0x100`, `D2` (the index)
holding `8`, and `D1` holding `5`, whose Memory content at
`0x100+8+4=0x10C` is `7`, that Memory location becomes `12`, `D1`
stays `5`, and `pc` advances by exactly 4.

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

As R0001-R0072: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W indexed byte/word waves. Every other addressing mode for ADD.
SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work. No scale factor / full-format extension word (68020+ only).

---

# 15. Next Release

Not prescribed by this document. With ADD's own first FIVE addressing-
mode mechanisms now fully complete at `.L` size, the natural candidate
is `ADD.B/W (d8,An,Xn),Dn`/`Dn,(d8,An,Xn)` (R0074, the byte/word
indexed waves, mirroring MOVE's own R0043/R0044 pattern). The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0072:

```
releases/
└── R0073_CPU_Add_Indexed_Write/
    ├── R0073_CPU_Add_Indexed_Write.md   (this document)
    ├── specs/
    │   ├── add_dn_ix_semantics.md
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
