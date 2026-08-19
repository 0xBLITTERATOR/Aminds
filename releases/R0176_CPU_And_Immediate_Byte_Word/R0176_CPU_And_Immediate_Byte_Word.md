# Release R0176
## CPU And: Immediate, Byte/Word

**Release ID:** R0176
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0176 decodes and executes `AND.B #imm,Dn` and `AND.W #imm,Dn` —
Immediate's own byte/word second wave for the (only) read direction,
mirroring ADD's own R0086 establishment pattern at the identical
mechanism. Since Immediate addressing has no write direction at all
(confirmed R0175), completing this Release closes AND's own ENTIRE
addressing-mode surface — all ten mechanisms, at every size they
support. This is the FOURTH of the CPU Architecture milestone's own
multi-mnemonic `<ea>` surfaces to close entirely, after MOVE's own
(R0025-R0058), ADD's own (R0059-R0086), and SUB's own (R0087-R0122).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0175 — only the opmode field substitution
changes (byte=`000`, word=`001`, vs `.L`'s own `010`). `MATCH =
0xC03C` (byte, from R0175's own `0xC0BC`, subtracting `0x80`) and
`MATCH = 0xC07C` (word, subtracting `0x40`) — cross-checked against
ADD's own actual `AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C` /
`AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`, the identical
opmode-substitution step at the ADD mnemonic boundary.

**No new ADR is introduced** — the thirty-third consecutive Release in
AND's own fresh sub-streak (53rd overall since R0123's own ADR-0008),
despite the genuinely new byte-read-width fact. Full reasoning in
`docs/README.md`.

*** THE KEY FACT, re-verified fresh against ADD's own R0086 doc
comment and Musashi's own `m68ki_read_imm_8` (not assumed to carry
over merely because both are Immediate mechanisms): a byte-sized
immediate is read as a FULL 16-bit extension word via
`am_memory_read16`, then masked to its own low 8 bits — NOT a direct
`am_memory_read8` call, since Immediate addressing has no effective
address at all and real MC68000 hardware always fetches extension
words at full 16-bit width, never as a standalone byte. This is a
genuine departure from every OTHER byte-sized AND handler in this
project, all of which call `am_memory_read8` directly at a computed
effective address.

The WORD form needs no such adjustment: `am_memory_read16` reads the
full 16-bit value directly, exactly as R0175's own `.L` form reads its
own 32-bit value directly. PC advancement: `pc += 4` for BOTH sizes
(opcode word + one 16-bit immediate extension word) — genuinely
different from R0175's own `.L`-size `pc += 6` (two extension words).

`tests/machine/test_cpu_and.c` is **extended in place** with 35 new
tests (18 byte, 17 word), including the project's FINAL non-collision
proof for AND's own addressing-mode surface.

All 35 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
immediate extension word (masked to the low byte for the byte form),
AND it with a destination Dn's own low byte/word — correctly advancing
`pc` by 4 at both sizes and leaving `cpu` completely unmodified on the
single possible read failure at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_IMM_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_AND_W_IMM_DN_MASK`/`MATCH` — public constants
- `handle_and_b_imm_dn`, `handle_and_w_imm_dn` — two new private
  handlers, reusing `am_memory_read16` for both sizes (masked for
  byte), no `read_address_register` call at all
- Two new table rows in `k_opcode_table` (now three hundred and
  thirteen entries)
- Host-Side Automated Validation: 35 new tests / 66 new checks added
  to `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.L/B/W Dn,#imm` — **permanently out of scope**: an immediate
  value has no address to write back to at all
- Every other addressing mode for AND (all ten mechanisms now complete
  at every size)
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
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

R0019 (frozen) — the AND.B/W CCR formula. R0058 (frozen, MOVE) / R0086
(frozen, ADD) — the byte-size 16-bit-read-then-mask quirk, reused
directly. R0175 (frozen, AND) — the `.L`-size Immediate finding
(no effective address, no write direction).

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_IMM_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_IMM_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_add_b_imm_dn`/
  `handle_add_w_imm_dn` — the byte/word Immediate template, confirmed
  by direct inspection this Release
- The cached Musashi opcode-table source (`m68k_in.c`)

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B #imm,Dn` and
  `AND.W #imm,Dn`, including the byte-size 16-bit-read-then-mask quirk
  and correct `pc+=4` advancement at both sizes
- `tests/machine/test_cpu_and.c` extended with 35 new tests / 66 new
  checks (1989 total in this suite)
- *** AND's OWN ADDRESSING-MODE SURFACE IS 100% COMPLETE — all ten
  mechanisms, every size each supports. The FOURTH of the CPU
  Architecture milestone's own multi-mnemonic `<ea>` surfaces to close
  entirely. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_IMM_DN / AND_W_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_imm_dn, handle_and_w_imm_dn, 2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_imm_opcode()/and_w_imm_opcode()
                       helpers, 35 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0176 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0176 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (1989 checks, including R0016's/
  R0019's/R0144-R0175's own 1923 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0176 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the byte-size 16-bit-read-then-mask quirk is explicitly proven (a
  16-bit extension word with a non-zero high byte is used, confirming
  the high byte is NOT part of the operand);
- full isolation confirms every A register is completely untouched at
  both sizes — no register operand of any role whatsoever;
- the immediate read failure is confirmed as the ONLY failure category
  at both sizes;
- misdecode regression against R0175's own `.L` row, each other's own
  new sibling row, R0146's own byte/word plain-indirect row,
  `AND.B/W Dn,Dn` (R0019), and MULU.W's own opmode-011 shape is
  confirmed.

---

# 10. Observable Result

Given `AND.B #0x0F,D1` at `pc=0x10` with `D1=0xFF`, `D1`'s own low byte
becomes `0x0F` and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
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

As R0001-R0175: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.L/B/W Dn,#imm` — permanently out of scope. Every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With AND's own addressing-mode
surface now 100% complete, the natural candidate is OR's own `<ea>`
phase — write-direction pre-confirmed read-modify-write (verified via
Musashi at R0124's own Gate 0), expected to closely mirror AND's own
sequence mechanism-by-mechanism. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0176_CPU_And_Immediate_Byte_Word/
    ├── R0176_CPU_And_Immediate_Byte_Word.md   (this document)
    ├── specs/
    │   ├── and_imm_dn_semantics_bw.md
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
