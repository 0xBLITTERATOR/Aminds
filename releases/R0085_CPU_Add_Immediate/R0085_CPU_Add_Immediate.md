# Release R0085
## CPU Add: Immediate

**Release ID:** R0085
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0085 decodes and executes `ADD.L #imm,Dn` — the TENTH and FINAL ADD
addressing-mode mechanism, Immediate addressing (MC68000 mode 111,
register-field sub-selector 100). Unlike every prior addressing mode,
there is no effective address to compute at all: the extension words
themselves ARE the operand's own value, reused directly from MOVE's
own R0057 finding (itself verified there against Musashi's own
`OPER_I_32()`/`m68ki_read_imm_32()`, which never calls any
`m68ki_get_ea_*` function).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing the same `0xF1FF` MASK shape every mode-111 sub-form has used
since R0075. `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`, by direct
extrapolation of the one-per-step sequence already confirmed at every
prior sub-selector (R0075's `0xD0B8`, R0078's `0xD0B9`, R0081's
`0xD0BA`, R0083's `0xD0BB`) — and independently re-confirmed to
continue at MOVE's own fifth analogous step (`0x203B`→`0x203C`).

**No new ADR is introduced** — the 84th consecutive Release reaching
this determination, despite the genuinely new single-fallible-
operation handler shape. Full reasoning in `docs/README.md`.

`am_memory_read32` (R0008) is reused unchanged — a single call at
`cpu->pc + 2` reads the full 32-bit immediate value directly. No
`read_address_register` call at all — this is the first ADD handler
with no register operand of ANY role, not even an index.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0085 joint ownership), with 20 new tests, including ADD's own
largest and final non-collision proof (against all nine already-real
mode-010-through-111 sibling rows).

All 20 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler (`.L` size) that
reads a 32-bit immediate value directly from the two extension words
following the opcode, adds it to a destination Dn — correctly
advancing `pc` by 6 and leaving `cpu` completely unmodified on the
single possible read failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_IMM_DN_MASK`/`MATCH` — public constants,
  reusing the established `0xF1FF` mode-111 MASK shape
- `handle_add_l_imm_dn` — one new private handler, reusing
  `am_memory_read32` unchanged, with only ONE fallible Memory
  operation
- One new table row in `k_opcode_table` (now one hundred and
  seventy-seven entries)
- Host-Side Automated Validation: 20 new tests / 37 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,#imm` — **permanently out of scope**, and not even
  semantically well-formed (an immediate value has no address to
  write back to at all)
- `ADD.B/W #imm,Dn` (byte/word waves) — deferred to the LAST Release
  needed to close ADD's own entire addressing-mode surface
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

R0010 (frozen) — the ADD.L CCR formula. R0057 (frozen, MOVE) — the
"no effective address" finding and the single-fallible-operation
shape, reused directly. R0059/R0063/R0066/R0069/R0072 (frozen) — five
of the nine sibling rows checked in this Release's own non-collision
proof. R0075/R0078/R0081/R0083 (frozen) — the four already-real
mode-111 sub-forms, the remaining four sibling rows, and the
`0xF1FF` MASK shape / low-3-bit substitution pattern reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (uppercase `I` = immediate)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L #imm,Dn`, including
  correct `pc+=6` advancement and a nine-sibling non-collision proof —
  ADD's own largest and final
- `tests/machine/test_cpu_add.c` extended with 20 new tests / 37 new
  checks (2017 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own addressing-mode coverage now complete at `.L` size for ALL
  TEN mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_imm_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_imm_opcode() helper, 20 new
                       test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0085 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (2017 checks, including R0010's/
  R0013's/R0059's-R0084's own 1980 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0085 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the single fallible operation (the immediate read itself) is
  confirmed to leave `cpu` completely unmodified on failure, with no
  separate effective-address-read failure category, since none
  applies;
- full isolation is confirmed across all seven A registers, since this
  addressing mode has no register operand of any role;
- a full four-quadrant V/C boundary matrix is confirmed;
- R0059's own already-frozen `ADD.L (An),Dn`, R0063's own already-
  frozen `ADD.L (An)+,Dn`, R0069's own already-frozen
  `ADD.L (d16,An),Dn`, R0072's own already-frozen
  `ADD.L (d8,An,Xn),Dn`, R0075's own already-frozen
  `ADD.L (xxx).W,Dn`, R0078's own already-frozen `ADD.L (xxx).L,Dn`,
  R0081's own already-frozen `ADD.L (d16,PC),Dn`, R0083's own already-
  frozen `ADD.L (d8,PC,Xn),Dn`, `ADD.L Dn,Dn` (R0010), and ADDA.L's
  own opmode-111 shape are ALL confirmed to still decode to their own
  real effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0084's checks, `test_cpu_add`'s extended 2017-check
suite, and the static allocation check — all passing. Given
`ADD.L #20,D1` at `pc=0x10` with `D1` holding `10`, `D1` becomes `30`
and `pc` advances by exactly 6.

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

As R0001-R0084: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,#imm` — permanently out of scope, and not even semantically
well-formed. `ADD.B/W #imm,Dn` (byte/word waves). SUB/CMP/AND/OR/EOR's
own `<ea>` support. Every other non-MOVE instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.B/W
#imm,Dn` (Immediate's own byte/word wave) — the LAST Release needed
to close ADD's own entire addressing-mode surface, since a byte-sized
immediate is expected to reuse MOVE's own R0058 finding (Musashi's own
`m68ki_read_imm_8` reads a full 16-bit word and masks to the low byte,
unlike every other byte-sized ADD handler's own direct 8-bit read) —
to be re-confirmed fresh, not assumed. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0084:

```
releases/
└── R0085_CPU_Add_Immediate/
    ├── R0085_CPU_Add_Immediate.md   (this document)
    ├── specs/
    │   ├── add_imm_dn_semantics.md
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
