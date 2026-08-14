# Release R0086
## CPU Add: Immediate Byte/Word

**Release ID:** R0086
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0086 decodes and executes `ADD.B #imm,Dn` and `ADD.W #imm,Dn` —
Immediate addressing's own byte/word second wave, mirroring R0058's
own establishment pattern for MOVE. Since Immediate addressing has no
write direction at all (confirmed R0085), completing this Release
closes ADD's own **ENTIRE addressing-mode surface** — all ten
mechanisms, at every size they support.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing the same `0xF1FF` MASK shape R0085 already established, with
only the opmode field substitution changing (byte `000`, word `001`,
versus `.L`'s own `010`), applying the same `0x40`-per-opmode-step
arithmetic already confirmed at three prior structurally different
ea-modes (plain indirect R0061, Absolute Short R0077, Absolute Long
R0080).

**No new ADR is introduced** — the 85th consecutive Release reaching
this determination.

The key mechanism-specific fact this Release re-verifies (not assumes)
is reused directly from MOVE's own R0058 finding: a byte-sized
immediate is read via a FULL 16-bit `am_memory_read16` call, then
masked to its own low byte — NOT a direct `am_memory_read8` call,
since Immediate addressing has no effective address at all and real
MC68000 hardware always fetches extension words at full 16-bit width.
The word form needs no such adjustment.

`tests/machine/test_cpu_add.c` is **extended in place** with 24 new
tests, including this Release's own final non-collision proof for
ADD's own addressing-mode surface.

All 24 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`/`.W` sizes)
that read the immediate value via `am_memory_read16` (masking to the
low byte for `.B`), add it to a destination Dn, and advance `pc` by
exactly 4 for both sizes.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_IMM_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_ADD_W_IMM_DN_MASK`/`MATCH` — public constants
- `handle_add_b_imm_dn` and `handle_add_w_imm_dn` — two new private
  handlers
- Two new table rows in `k_opcode_table` (now one hundred and
  seventy-nine entries)
- Host-Side Automated Validation: 24 new tests / 48 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W Dn,#imm` — permanently out of scope, same reasoning as
  R0085's own `.L`-size finding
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

R0060 (frozen) — the ADD.B/W CCR formula. R0058 (frozen, MOVE) — the
byte-size quirk finding, reused directly. R0085 (frozen) — the
Immediate `.L` establishment, the MASK shape, and the "no write
direction" finding, all reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- MOVE's own R0058 doc comment (`include/aminds/am_cpu.h`) and
  `handle_move_b_imm_dn`/`handle_move_w_imm_dn` implementations

---

# 7. Outputs

- Two new table entries correctly decoding `ADD.B #imm,Dn` and
  `ADD.W #imm,Dn`, including correct `pc+=4` advancement at both sizes
- `tests/machine/test_cpu_add.c` extended with 24 new tests / 48 new
  checks (2065 total in this suite)
- **ADD's own addressing-mode surface now 100% COMPLETE** — all ten
  mechanisms, every size each supports

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B_IMM_DN / ADD_W_IMM_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_imm_dn, handle_add_w_imm_dn,
                    2 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_imm_opcode()/add_w_imm_opcode()
                       helpers, 24 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0086 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (2065 checks) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the single fallible operation (the immediate read itself) at each
  size is confirmed to leave `cpu` completely unmodified on failure;
- the byte-size quirk (16-bit read, masked to low byte) is directly
  verified by a dedicated test;
- full isolation is confirmed across all seven A registers at both
  sizes;
- a representative V/C overflow/carry case is confirmed at each size;
- non-collision is confirmed against R0085's own `.L` sibling and one
  different ea-mode sibling, at each size.

---

# 10. Observable Result

Given `ADD.B #20,D1` at `pc=0x10` with `D1` holding `10`, `D1`'s low
byte becomes `30` and `pc` advances by exactly 4. Given
`ADD.W #20,D1` under the same setup, `D1`'s low word becomes `30`,
`pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_add` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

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

As R0001-R0085: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.B/W Dn,#imm`. SUB/CMP/AND/OR/EOR's own `<ea>` support. Every
other non-MOVE instruction family's own addressing-mode support. JMP,
JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With ADD's own entire addressing-mode
surface now 100% complete, the natural next major phase is beginning
SUB/CMP/AND/OR/EOR's own `<ea>` support. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0086_CPU_Add_Immediate_Byte_Word/
    ├── R0086_CPU_Add_Immediate_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_imm_dn_semantics_bw.md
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
