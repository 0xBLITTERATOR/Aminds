# Release R0075
## CPU Add: Absolute Short

**Release ID:** R0075
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0075 decodes and executes `ADD.L (xxx).W,Dn` — the SIXTH ADD
addressing-mode mechanism, Absolute Short, mirroring MOVE's own R0045
establishment pattern. Deliberately scoped to `.L` size, read direction
only. This is the FIRST ADD mechanism living in MC68000 addressing
mode 111 (the "extended" mode), which uses a genuinely different
MASK-derivation rule than every prior ADD mechanism (modes 010
through 110).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
Unlike every prior ADD addressing-mode row, whose own low 3 bits (the
An/Xn register field) were always wildcarded, mode 111's own low 3
bits are a FIXED SUB-MODE SELECTOR (`000` = absolute short, `001` =
absolute long, `010`/`011` = PC-relative forms, `100` = immediate) —
re-verified fresh via direct inspection of MOVE's own R0045 finding
rather than assumed to transfer merely because both are ADD/MOVE.
`AM_CPU_OPCODE_ADD_L_AW_DN_MASK = 0xF1FF` (not `0xF1F8`), `MATCH =
0xD0B8` (opmode `010`, long `<ea>,Dn`, same as R0059, combined with
ea-mode `111` and sub-mode `000`).

**No new ADR is introduced** — the 74th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

The effective-address computation — the 16-bit extension word,
sign-extended to 32 bits, IS the address directly, with no base
register read at all — is reused unchanged from MOVE's own R0045
finding.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0075 joint ownership), with 22 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the SEVENTEENTH consecutive Release to leave it
untouched.

All 22 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 16-bit
extension word at `pc+2`, sign-extends it to a 32-bit absolute
address (no register read at all), reads the 32-bit value there, adds
it to a destination Dn, and advances `pc` by 4 — leaving `cpu`
completely unmodified if EITHER Memory read fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_AW_DN_MASK`/`MATCH` — public constants
- `handle_add_l_aw_dn` — one new private handler, reusing
  `am_memory_read16`/`read32` and R0010's own CCR formula, all
  unchanged. No `read_address_register` call at all — the first ADD
  addressing-mode handler with zero register reads for its own
  address computation.
- One new table row in `k_opcode_table` (now one hundred and
  fifty-nine entries)
- Host-Side Automated Validation: 22 new tests / 43 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.L Dn,(xxx).W` (the write-direction mirror, next Release)
- `ADD.B/W (xxx).W,Dn` / `Dn,(xxx).W` (byte/word waves)
- Absolute Long, PC-relative displacement/indexed, Immediate — the
  remaining four mode-111 sub-forms
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed)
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

R0010 (frozen) — the ADD.L CCR formula. R0045 (frozen, MOVE) — the
sign-extended-extension-word-IS-the-address formula and the
two-fallible-read shape re-applied with no base register.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 er .` catch-all row's own legend (`W` = absolute short)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L (xxx).W,Dn`, including
  correct `pc+=4` advancement and correct sign-extended
  absolute-address arithmetic
- `tests/machine/test_cpu_add.c` extended with 22 new tests / 43 new
  checks (1528 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Absolute Short mechanism now established at `.L` size,
  read direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_AW_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_aw_dn, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_aw_opcode() helper,
                       22 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0075 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1528 checks, including R0010's/
  R0013's/R0059's-R0074's own 1485 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0075 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- sign-extension of the extension word into a high 32-bit address is
  confirmed via a directed failure test, and a zero-address case is
  confirmed;
- no register operand at all is confirmed — every D and A register
  other than the destination is left completely untouched, including
  A7 (usp/ssp);
- a full four-quadrant V/C boundary matrix is confirmed;
- TWO distinct failure points are confirmed via dedicated tests (the
  extension-word read, and the effective-address read after the
  extension word already succeeded — `pc` NOT advanced in either
  case);
- misdecode regression against ALL FIVE of ADD's own already-frozen
  ea-mode siblings (`ADD.L (An),Dn` R0059, `ADD.L (An)+,Dn` R0063,
  `ADD.L -(An),Dn` R0066, `ADD.L (d16,An),Dn` R0069,
  `ADD.L (d8,An,Xn),Dn` R0072), `ADD.L Dn,Dn` (R0010), and ADDA.L's
  own opmode-111 shape.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0074's checks, `test_cpu_add`'s extended 1528-check
suite, and the static allocation check — all passing. Given
`ADD.L (0x100).W,D1` (extension word `0x0100`) with `D1` holding `10`
and Memory at `0x100` holding `20`, `D1` becomes `30` and `pc` advances
by exactly 4.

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

As R0001-R0074: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.L Dn,(xxx).W` (write-direction mirror). ADD's own byte/word
absolute-short waves. Absolute long, PC-relative, immediate (the
remaining mode-111 sub-forms). Every other addressing mode for ADD.
SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`. No interrupts, DMA, bus arbitration, or
cycle timing. No historical Amiga memory map. No Machine Bus. No
Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.L
Dn,(xxx).W` (R0076, the write-direction mirror, expected to be a
read-modify-write like every ADD write direction so far — verify fresh
via the cached Musashi opcode-table source rather than assuming). The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0074:

```
releases/
└── R0075_CPU_Add_Absolute_Short/
    ├── R0075_CPU_Add_Absolute_Short.md   (this document)
    ├── specs/
    │   ├── add_aw_dn_semantics.md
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
