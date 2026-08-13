# Release R0052
## CPU Move: Absolute Long Write Byte/Word

**Release ID:** R0052
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0052 decodes and executes `MOVE.B Dn,(xxx).L` and `MOVE.W Dn,(xxx).L`
— R0050's own byte/word second wave for the write direction, mirroring
R0026->R0028/R0046->R0048's own analogous patterns. Completing this
closes the FULL read/write x byte/word/long matrix for Absolute Long
addressing — the SEVENTH addressing-mode mechanism in this project to
reach that state.

The write-address computation is byte-for-byte identical to R0050's
own: a single `am_memory_read32` call, reused unchanged, with only the
source value's own width and narrowing differing by size.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows,
reusing R0050's own exact MASK shape (`0xFFF8`) with only the size
field substituted. `AM_CPU_OPCODE_MOVE_B_DN_AL_MATCH = 0x13C0`,
`AM_CPU_OPCODE_MOVE_W_DN_AL_MATCH = 0x33C0` (from R0050's own
`0x23C0`).

**No new ADR is introduced** — the 47th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

This Release re-confirms, rather than assumes, that this specific
direction/width combination introduces no new machinery — checking the
actual facts (`am_memory_write8`/`write16` already exist; no A7
exception applies since there's no register operand at all) rather
than pattern-matching R0048's own "no new mechanism" conclusion,
reached for Absolute SHORT, a DIFFERENT mechanism.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025 through R0051+R0052 joint ownership), with 42 new tests
including the project's FIRST seven-sibling non-collision proof on the
WRITE side (against R0028/R0032/R0036/R0040/R0044's own byte/word-
WRITE rows, plus R0048's own now-real Absolute Short byte/word write
rows).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word) that
read a 32-bit absolute address in one Memory access, write a narrow
value from a source Dn to that address — correctly advancing `pc` by 6
and leaving `cpu` AND `memory` completely unmodified on either of the
two possible failures, at each size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_B_DN_AL_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_AL_MASK`/`MATCH` — public constants,
  reusing R0050's own `0xFFF8` MASK shape
- `handle_move_b_dn_al`, `handle_move_w_dn_al` — two new private
  handlers, reusing `am_memory_read32`/`write8`/`write16` unchanged
  (no new helper, no new Memory primitive, no register-access call at
  all)
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 42 new tests / 82 new checks added
  to `tests/machine/test_cpu_move.c` (extended, not forked)

### Excluded

- PC-relative addressing (`(d16,PC)`, `(d8,PC,Xn)`), and immediate
  addressing — the remaining mode-111 sub-forms
- JMP, JSR
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0004 (frozen) — `am_memory_read32`/`write8`/`write16`. R0009
(frozen) — the narrow-value-extraction half of the two-sided partial-
width idiom. R0028 (frozen) — `am_memory_write8`, reused unchanged,
and the byte/word-write sibling row this Release's own non-collision
tests check against. R0032/R0036/R0040/R0044 (frozen) — the four
additional sibling rows. R0048 (frozen) — Absolute Short's own byte/
word write rows, the two additional siblings that make this the
project's first seven-sibling proof on the write side. R0050
(frozen) — the single-32-bit-read write-address computation, reused
byte-for-byte unchanged, and the `0xFFF8` MASK shape reused with only
the size field substituted.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Musashi's own opcode-table source (`m68k_in.c`) — the `move 8 al d`
  and `move 16 al d` rows, already fetched during R0051's own Gate 0,
  reused and re-verified here

---

# 7. Outputs

- Two new table entries correctly decoding `MOVE.B Dn,(xxx).L` and
  `MOVE.W Dn,(xxx).L`, including correct `pc+=6` advancement and a
  seven-sibling non-collision proof per size on the write side
- `tests/machine/test_cpu_move.c` extended with 42 new tests / 82 new
  checks (1793 total in this suite)
- All nineteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Absolute Long addressing's own FULL read/write x byte/word/long
  matrix, now complete

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_B_DN_AL / MOVE_W_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_move_b_dn_al, handle_move_w_dn_al, 2 table rows)

tests/machine/
    test_cpu_move.c   (extended: move_b_dn_al_opcode()/move_w_dn_al_opcode()
                        helpers, 42 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
all nineteen other pre-R0052 test files are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0052 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (1793 checks, including R0008's
  through R0051's own 1711 unchanged) passes;
- all nineteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all nineteen other pre-R0052 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- both independent failure points are confirmed (address-word read,
  effective-address write), each leaving `cpu` AND `memory` completely
  unmodified, at each size;
- R0028's own already-frozen `MOVE.B/W Dn,(An)`, R0032's own
  already-frozen `MOVE.B/W Dn,(An)+`, R0036's own already-frozen
  `MOVE.B/W Dn,-(An)`, R0040's own already-frozen
  `MOVE.B/W Dn,(d16,An)`, R0044's own already-frozen
  `MOVE.B/W Dn,(d8,An,Xn)`, and R0048's own already-frozen
  `MOVE.B/W Dn,(xxx).W` are ALL SIX confirmed to still decode to
  their own real effects, unaffected by this Release's own two new
  rows, at each size.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0051's checks, `test_cpu_move`'s extended 1793-check
suite, and the static allocation check — all passing. Given
`MOVE.B D2,$00000100.L` with `D2`'s own low byte `0xAB`, the byte value
`0xAB` is stored at address `0x00000100` and `pc` advances by exactly
6.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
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

As R0001-R0051: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

PC-relative and immediate addressing modes. JMP, JSR. Any other
memory-addressing-mode form of anything. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`/
`am_memory.*`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With Absolute Long addressing now
fully complete (the SEVENTH mechanism to reach that state), and per
the standing sequencing decision, natural candidates: beginning
PC-relative displacement addressing (`(d16,PC)`, mode 111/010),
reusing R0037's own Displacement arithmetic with `pc` substituted for
`An`; or beginning Immediate addressing (mode 111/100), likely the
simplest addressing-mode Release remaining. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0051:

```
releases/
└── R0052_CPU_Move_Absolute_Long_Write_Byte_Word/
    ├── R0052_CPU_Move_Absolute_Long_Write_Byte_Word.md   (this document)
    ├── specs/
    │   ├── move_dn_al_semantics_bw.md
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
