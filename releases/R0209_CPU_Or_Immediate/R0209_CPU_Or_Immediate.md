# Release R0209
## CPU Or: Immediate

**Release ID:** R0209
**Status:** FROZEN (2026-08-20 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0209 decodes and executes `OR.L #imm,Dn` — the TENTH AND FINAL OR
addressing-mode mechanism, Immediate, MC68000 mode 111 with
register-field sub-selector `100`. Mirrors MOVE's own R0057/ADD's own
R0085/AND's own R0175 establishment pattern. Establishes the mechanism
first (and, per real MC68000 hardware, ONLY — see below) at `.L` size,
read direction. With this Release, OR's own addressing-mode coverage
is complete at `.L` size for ALL TEN mechanisms — only the byte/word
Immediate wave remains before OR's own addressing-mode surface is
100% closed.

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0207-R0208; `MATCH = 0x80BC` (from
R0207's own `0x80BB`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
boundaries), cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_IMM_DN_MATCH = 0xC0BC` and ADD's own actual
`AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`.

**No new ADR is introduced.**

*** THE KEY FACT, reused directly from MOVE's own R0057/ADD's own
R0085/AND's own R0175 finding: immediate operands are NOT fetched via
any effective-address computation at all — the extension word(s)
themselves ARE the operand's own value, not an address to
dereference. This is the FIRST OR addressing-mode handler with only
ONE fallible Memory operation total (the value read itself). A single
`am_memory_read32` call at `cpu->pc + 2` reads the full 32-bit
immediate value directly, reusing R0201's own already-verified
big-endian byte order.

**RE-VERIFIED FRESH (not assumed): THIS MECHANISM HAS NO WRITE
DIRECTION, FOR A GENUINELY DIFFERENT REASON THAN EITHER PC-RELATIVE
MECHANISM (R0205/R0207)** — confirmed via direct inspection of AND's
own R0175 finding and Musashi's own opcode table: an immediate value
has no address at all to write back to — the concept of
"OR.L Dn,#imm" is not merely forbidden by hardware convention (the way
PC-relative destinations are), it is not even semantically well-formed
(there is nothing to be an lvalue).

`tests/machine/test_cpu_or.c` is **extended in place** with 21 new
tests, including OR's own FIRST TEN-sibling non-collision proof — the
final and largest non-collision proof OR's own addressing-mode
surface will ever require.

All 21 new tests passed on the first full build/test run — zero
test-authoring bugs. Every "poisoned register" literal was re-derived
fresh for OR's own `|` semantics (`0x00000000` where AND's own
equivalent test used `0xFFFFFFFF`), continuing the discipline
established at R0200.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 32-bit
immediate value directly from the two extension words following the
opcode, ORs it with a destination Dn — correctly advancing `pc` by 6
and leaving `cpu` completely unmodified on the single possible read
failure.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_IMM_DN_MASK`/`MATCH` — public constants
- `handle_or_l_imm_dn` — one new private handler, a single
  `am_memory_read32` call, no effective-address computation, no
  `read_address_register` call at all
- One new table row in `k_opcode_table` (now three hundred and
  sixty-two entries)
- Host-Side Automated Validation: 21 new tests / 36 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked), including
  a ten-sibling non-collision proof

### Excluded

- `OR.L Dn,#imm` — **permanently out of scope**: an immediate value
  has no address to write back to at all, not even by
  hardware-convention prohibition
- `OR.B/W #imm,Dn` (the byte/word Immediate wave)
- Every other addressing mode for OR (all nine other mechanisms now
  complete)
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0016 (frozen) — the OR.L CCR formula, further specialized by R0177's
own AND-Register-Indirect formula. R0057 (frozen, MOVE) / R0085
(frozen, ADD) / R0175 (frozen, AND) — the "no effective address,
extension words ARE the value" pattern and the "no write direction,
for a different reason" finding, both reused directly.
R0177/R0189/R0193/R0197/R0201/R0205/R0207 (frozen, OR) — the seven
sibling rows this Release's own non-collision tests check against,
plus `Dn,Dn` (R0016) and DIVU.W's own opmode-011 shape.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_IMM_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_imm_dn` — the
  Immediate template, confirmed by direct inspection this Release
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `or 32 er .` catch-all row and the absence of any `i`-shaped
  destination row for OR

---

# 7. Outputs

- One new table entry correctly decoding `OR.L #imm,Dn`, including
  correct `pc+=6` advancement and a ten-sibling non-collision proof
- `tests/machine/test_cpu_or.c` extended with 21 new tests / 36 new
  checks (1990 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- *** OR's own addressing-mode coverage is complete at `.L` size for
  ALL TEN mechanisms — only the byte/word Immediate wave remains
  before OR's own addressing-mode surface is 100% closed. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_imm_dn, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_imm_opcode() helper, 21 new test
                      functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0209 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0209 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (1990 checks, including R0016's/
  R0019's/R0177-R0208's own 1954 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0209 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the immediate read failure is confirmed as the ONLY failure
  category (no "effective address read failure" category exists);
- full isolation confirms every A register is completely untouched —
  no register operand of any role whatsoever, not even an index;
- R0177's/R0189's/R0193's/R0197's/R0201's/R0205's/R0207's own
  already-frozen rows, `OR.L Dn,Dn` (R0016), and DIVU.W's own
  opmode-011 shape are ALL confirmed to still decode to their own real
  effects, unaffected by this Release's own new row.

---

# 10. Observable Result

Given `OR.L #0x00FF0000,D1` at `pc=0x10` with `D1=0xFF000000`, `D1`
becomes `0xFFFF0000` and `pc` advances by exactly 6.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0208: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L Dn,#imm` — permanently out of scope. `OR.B/W #imm,Dn`
(byte/word wave). EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Immediate now established at
`.L` size, its own only direction, the natural candidate is
Immediate's own byte/word wave, `OR.B/W #imm,Dn`, mirroring ADD's own
R0086/SUB's own R0122/AND's own R0176 establishment pattern — expected
to close OR's own ENTIRE addressing-mode surface, the SECOND of the
CPU Architecture milestone's own multi-mnemonic `<ea>` surfaces within
the CMP/AND/OR/EOR phase to close entirely, after AND's own. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0209_CPU_Or_Immediate/
    ├── R0209_CPU_Or_Immediate.md   (this document)
    ├── specs/
    │   ├── or_imm_dn_semantics.md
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
