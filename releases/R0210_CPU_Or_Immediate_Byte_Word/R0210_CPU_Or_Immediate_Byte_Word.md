# Release R0210
## CPU Or: Immediate, Byte/Word

**Release ID:** R0210
**Status:** FROZEN (2026-08-20 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0210 decodes and executes `OR.B #imm,Dn` and `OR.W #imm,Dn` —
Immediate's own byte/word second wave for the (only) read direction,
mirroring ADD's own R0086/AND's own R0176 establishment pattern at the
identical mechanism. Since Immediate addressing has no write direction
at all (confirmed R0209), completing this Release closes OR's own
ENTIRE addressing-mode surface — all ten mechanisms, at every size
they support. This is the FIFTH of the CPU Architecture milestone's
own multi-mnemonic `<ea>` surfaces to close entirely, after MOVE's own
(R0025-R0058), ADD's own (R0059-R0086), SUB's own (R0087-R0122), and
AND's own (R0144-R0176).

---

# 2. Architectural Rationale

Same `0xF1FF` MASK shape as R0209 — only the opmode field substitution
changes (byte=`000`, word=`001`, vs `.L`'s own `010`). `MATCH =
0x803C` (byte, from R0209's own `0x80BC`, subtracting `0x80`) and
`MATCH = 0x807C` (word, subtracting `0x40`) — cross-checked against
AND's own actual `AM_CPU_OPCODE_AND_B_IMM_DN_MATCH = 0xC03C` /
`AM_CPU_OPCODE_AND_W_IMM_DN_MATCH = 0xC07C` and ADD's own actual
`AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C` /
`AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`, the identical
opmode-substitution step at both mnemonic boundaries.

**No new ADR is introduced.**

*** THE KEY FACT, re-verified fresh against AND's own R0176 finding
and Musashi's own `m68ki_read_imm_8` (not assumed to carry over merely
because both are Immediate mechanisms): a byte-sized immediate is read
as a FULL 16-bit extension word via `am_memory_read16`, then masked to
its own low 8 bits — NOT a direct `am_memory_read8` call, since
Immediate addressing has no effective address at all and real MC68000
hardware always fetches extension words at full 16-bit width, never as
a standalone byte. This is a genuine departure from every OTHER
byte-sized OR handler in this project, all of which call
`am_memory_read8` directly at a computed effective address.

The WORD form needs no such adjustment: `am_memory_read16` reads the
full 16-bit value directly, exactly as R0209's own `.L` form reads its
own 32-bit value directly. PC advancement: `pc += 4` for BOTH sizes
(opcode word + one 16-bit immediate extension word) — genuinely
different from R0209's own `.L`-size `pc += 6` (two extension words).

`tests/machine/test_cpu_or.c` is **extended in place** with 36 new
tests (18 byte, 18 word), including the project's FINAL non-collision
proof for OR's own addressing-mode surface.

All 36 new tests passed on the first full build/test run — zero
test-authoring bugs. Every "poisoned register" literal was re-derived
fresh for OR's own `|` semantics, continuing the discipline
established at R0200.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
immediate extension word (masked to the low byte for the byte form),
OR it with a destination Dn's own low byte/word — correctly advancing
`pc` by 4 at both sizes and leaving `cpu` completely unmodified on the
single possible read failure at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_B_IMM_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_OR_W_IMM_DN_MASK`/`MATCH` — public constants
- `handle_or_b_imm_dn`, `handle_or_w_imm_dn` — two new private
  handlers, reusing `am_memory_read16` for both sizes (masked for
  byte), no `read_address_register` call at all
- Two new table rows in `k_opcode_table` (now three hundred and
  sixty-four entries)
- Host-Side Automated Validation: 36 new tests / 66 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.L/B/W Dn,#imm` — **permanently out of scope**: an immediate
  value has no address to write back to at all
- Every other addressing mode for OR (all ten mechanisms now complete
  at every size)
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

R0019 (frozen) — the OR.B/W CCR formula. R0058 (frozen, MOVE) / R0086
(frozen, ADD) / R0176 (frozen, AND) — the byte-size 16-bit-read-then-
mask quirk, reused directly. R0209 (frozen, OR) — the `.L`-size
Immediate finding (no effective address, no write direction).

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_B_IMM_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_AND_W_IMM_DN_MASK`/`MATCH`, and
  `src/machine/am_cpu.c`'s own `handle_and_b_imm_dn`/
  `handle_and_w_imm_dn` — the byte/word Immediate template, confirmed
  by direct inspection this Release
- The cached Musashi opcode-table source (`m68k_in.c`)

---

# 7. Outputs

- Two new table entries correctly decoding `OR.B #imm,Dn` and
  `OR.W #imm,Dn`, including the byte-size 16-bit-read-then-mask quirk
  and correct `pc+=4` advancement at both sizes
- `tests/machine/test_cpu_or.c` extended with 36 new tests / 66 new
  checks (2056 total in this suite)
- *** OR's OWN ADDRESSING-MODE SURFACE IS 100% COMPLETE — all ten
  mechanisms, every size each supports. The FIFTH of the CPU
  Architecture milestone's own multi-mnemonic `<ea>` surfaces to close
  entirely. ***

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_B_IMM_DN / OR_W_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_b_imm_dn, handle_or_w_imm_dn, 2 table rows)

tests/machine/
    test_cpu_or.c   (or_b_imm_opcode()/or_w_imm_opcode()
                      helpers, 36 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0210 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0210 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (2056 checks, including R0016's/
  R0019's/R0177-R0209's own 1990 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0210 test file shows zero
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
- misdecode regression against R0209's own `.L` row, each other's own
  new sibling row, R0179's own byte/word plain-indirect row,
  `OR.B/W Dn,Dn` (R0019), and DIVU.W's own opmode-011 shape is
  confirmed.

---

# 10. Observable Result

Given `OR.B #0x0F,D1` at `pc=0x10` with `D1=0x00`, `D1`'s own low byte
becomes `0x0F` and `pc` advances by exactly 4.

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

As R0001-R0209: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L/B/W Dn,#imm` — permanently out of scope. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With OR's own addressing-mode surface
now 100% complete, the natural candidate is EOR's own `<ea>` phase —
EOR's own role-reversal quirk (Dn is source, `<ea>` is destination —
opposite of ADD/SUB/AND/OR/CMP's own shared forward-role convention)
still needs fresh Gate 0 research before EOR's own `<ea>` work can
even be planned, let alone begun. The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0210_CPU_Or_Immediate_Byte_Word/
    ├── R0210_CPU_Or_Immediate_Byte_Word.md   (this document)
    ├── specs/
    │   ├── or_imm_dn_semantics_bw.md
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
