# Release R0072
## CPU Add: Indexed

**Release ID:** R0072
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0072 decodes and executes `ADD.L (d8,An,Xn),Dn` — ADD's own FIFTH
addressing-mode mechanism, Indexed, mirroring MOVE's own R0041
establishment pattern. Deliberately scoped to `.L` size, read direction
only. This mechanism introduces its own brief-extension-word
sub-format, structurally different from Displacement's own simple
16-bit signed field.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining ADD's own opmode `010` (long, `<ea>,Dn`, same as R0059) with
ea-mode `110` (indexed). `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH = 0xD0B0`.

**No new ADR is introduced** — the 70th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The brief-extension-word decode (index register type/number/size, 8-bit
displacement) and the resulting three-term effective-address sum are
reused unchanged from MOVE's own R0041 finding, re-verified fresh
against the cached Musashi source rather than assumed to transfer
merely because both are "extension-word mechanisms."

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0072 joint ownership), with 26 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the FOURTEENTH consecutive Release to leave it
untouched.

All 26 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that decodes a brief
extension word's own four sub-fields, computes the effective address
as `An + Xn(sign-extended per its own size bit) + sign-extend(disp8)`,
reads the 32-bit value there, adds it to a destination Dn, and
advances `pc` by 4 — leaving `cpu` completely unmodified if EITHER
Memory read fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_IX_DN_MASK`/`MATCH` — public constants
- `handle_add_l_ix_dn` — one new private handler, reusing
  `read_address_register` (for both the base and, when selected, the
  index register), `am_memory_read16`/`read32`, and R0010's own CCR
  formula, all unchanged
- One new table row in `k_opcode_table` (now one hundred and
  fifty-three entries)
- Host-Side Automated Validation: 26 new tests / 52 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(d8,An,Xn)` (the write-direction mirror, R0073+)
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
- A scale factor / full-format extension word (68020+ only; the plain
  MC68000 supports only the brief format)

---

# 5. Dependencies

R0010 (frozen) — the ADD.L CCR formula. R0025 (frozen) —
`read_address_register`. R0041 (frozen, MOVE) — the brief-extension-
word decode and three-term-sum formula.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (`X` = `(d8,An,Xn)`)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (d8,An,Xn),Dn`,
  including correct `pc+=4` advancement and correct three-term
  effective-address arithmetic
- `tests/machine/test_cpu_add.c` extended with 26 new tests / 52 new
  checks (1316 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Indexed mechanism now established at `.L` size, read
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_IX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_ix_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_ix_opcode() and
                       ix_extension_word() helpers, 26 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0072 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1316 checks, including R0010's/
  R0013's/R0059's-R0071's own 1264 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0072 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- data and address registers are both confirmed usable as the index,
  at both word and long size (with a direct same-register-value
  contrast test proving the size bit is honored);
- no auto-modify side effect is confirmed for BOTH the base and the
  index register;
- a full four-quadrant V/C boundary matrix is confirmed;
- A7-as-base AND A7-as-index are both confirmed in both privilege
  modes;
- TWO failure-point tests are confirmed (extension word, effective
  address);
- misdecode regression against R0059's own already-frozen
  `ADD.L (An),Dn`, R0069's own already-frozen `ADD.L (d16,An),Dn`,
  R0010's own already-frozen `ADD.L Dn,Dn`, and ADDA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0071's checks, `test_cpu_add`'s extended 1316-check
suite, and the static allocation check — all passing. Given
`ADD.L (4,A0,D1.L),D2` with `A0` holding `0x100`, `D1` (the index)
holding `8`, and `D2` holding `10`, whose Memory content at
`0x100+8+4=0x10C` is `20`, `D2` becomes `30` and `pc` advances by
exactly 4.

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

As R0001-R0071: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,(d8,An,Xn)` (write-direction mirror). ADD's own byte/word
indexed waves. Every other addressing mode for ADD. SUB/CMP/AND/OR/
EOR's own `<ea>` support. Every other non-MOVE instruction family's
own addressing-mode support. JMP, JSR. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work. No scale factor / full-format extension word
(68020+ only).

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.L
Dn,(d8,An,Xn)` (R0073, the write-direction mirror, expected to be a
read-modify-write like every ADD write direction so far — verify fresh
via the cached Musashi opcode-table source rather than assuming). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0071:

```
releases/
└── R0072_CPU_Add_Indexed/
    ├── R0072_CPU_Add_Indexed.md   (this document)
    ├── specs/
    │   ├── add_ix_dn_semantics.md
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
