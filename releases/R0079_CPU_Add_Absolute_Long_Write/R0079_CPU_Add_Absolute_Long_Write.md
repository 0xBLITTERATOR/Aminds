# Release R0079
## CPU Add: Absolute Long Write

**Release ID:** R0079
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0079 decodes and executes `ADD.L Dn,(xxx).L` — R0078's own write-
direction mirror. Like every prior ADD write direction, this is NOT a
plain write — it is a read-modify-write, combining R0060's own shape
with R0078's own single-32-bit-read, no-base-register address formula.
With this Release, ADD's own Absolute Long mechanism is fully complete
at `.L` size, both directions — the SEVENTH ADD addressing-mode
mechanism to reach that state.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
combining R0060's own opmode (`110`, long `Dn,<ea>`) with R0078's own
ea-mode/sub-mode (`111`/`001`, absolute long). `AM_CPU_OPCODE_ADD_L_DN_AL_MATCH
= 0xD1B9`.

**No new ADR is introduced** — the 78th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

**RE-VERIFIED, NOT ASSUMED: THREE fallible Memory operations, the SAME
count R0076's own Absolute-Short-write mechanism used.** Confirmed by
direct inspection of MOVE's own `handle_move_l_dn_al` (R0050) plus
this project's own established read-modify-write shape (R0060) — MOVE's
own write direction has only TWO fallible operations (address word,
then a plain write) because MOVE never reads the destination's own old
value first. ADD's own read-modify-write semantic is what adds the
third operation, a project-specific fact rather than one inherited
from MOVE's own count.

**RE-CONFIRMED, NOT ASSUMED: the MASK shape stays IDENTICAL between
read and write direction, at this SECOND mode-111 sub-form too.**
`AM_CPU_OPCODE_ADD_L_DN_AL_MASK = 0xF1FF` (identical to R0078's own
mask), the same pattern R0076/R0077 already established at Absolute
Short — genuinely different from MOVE's own write-direction shape
(`AM_CPU_OPCODE_MOVE_L_DN_AL_MASK = 0xFFF8`), which needs a different
mask because of MOVE's own two-independent-addressing-field opcode
format.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0079 joint ownership), with 21 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the TWENTY-FIRST consecutive Release to leave it
untouched.

All 21 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 32-bit
absolute address directly with a single `am_memory_read32` call at
`pc+2`, reads the destination's own current 32-bit value there, adds
a source Dn to it, writes the sum back to that same effective address,
then advances `pc` by 6 — leaving `cpu` and Memory completely
unmodified if ANY of the three Memory operations fails.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_L_DN_AL_MASK`/`MATCH` — public constants
- `handle_add_l_dn_al` — one new private handler, a read-modify-write
  plus single-32-bit-address-read, reusing `am_memory_read32`/`write32`
  and R0010's own CCR formula, all unchanged
- One new table row in `k_opcode_table` (now one hundred and
  sixty-six entries)
- Host-Side Automated Validation: 21 new tests / 40 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W (xxx).L,Dn` / `Dn,(xxx).L` (byte/word waves — first
  confirming whether they are even a meaningful distinct wave for
  Absolute Long)
- PC-relative displacement/indexed, Immediate — the remaining three
  mode-111 sub-forms
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short)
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

R0010 (frozen) — the ADD.L CCR formula. R0050 (frozen, MOVE) — the
Absolute-Long-write formula, cross-checked to confirm the
fallible-operation-count difference. R0060 (frozen) — the
read-modify-write handler shape. R0078 (frozen) — the Absolute Long
read-direction mechanism and `0xF1FF` mask shape.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 32 re .` catch-all row's own legend (`L` = absolute long)

---

# 7. Outputs

- One new table entry correctly decoding `ADD.L Dn,(xxx).L`, including
  correct `pc+=6` advancement and correct three-operation ordering
- `tests/machine/test_cpu_add.c` extended with 21 new tests / 40 new
  checks (1735 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Absolute Long matrix now 100% COMPLETE at `.L` size, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_L_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_add_l_dn_al, 1 table row)

tests/machine/
    test_cpu_add.c   (extended: add_l_dn_al_opcode() helper,
                       21 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0079 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1735 checks, including R0010's/
  R0013's/R0059's-R0078's own 1695 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0079 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- the read-modify-write-plus-single-32-bit-read fact is confirmed via
  dedicated tests;
- the source register is confirmed unchanged, no sign-extension occurs
  (confirmed via a directed test), and a zero-address case is
  confirmed;
- no register operand at all is confirmed — every A register,
  including A7 (usp/ssp), is left completely untouched;
- a full four-quadrant V/C boundary matrix is confirmed;
- THREE failure-point tests are confirmed (address word, destination
  read, and the documented three-operation shape re-confirmed rather
  than assumed);
- misdecode regression against R0078's own new read-direction row,
  R0076's own `.W`-sibling write-direction row, R0060's own
  plain-indirect write row, `ADD.L Dn,Dn` (R0010), and ADDA.L's own
  opmode-111 shape.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0078's checks, `test_cpu_add`'s extended 1735-check
suite, and the static allocation check — all passing. Given
`ADD.L D1,(0x00000100).L` with `D1` holding `5` and Memory at `0x100`
holding `7`, that Memory location becomes `12`, `D1` stays `5`, and
`pc` advances by exactly 6.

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

As R0001-R0078: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADD.B/W absolute-long byte/word waves. PC-relative, immediate (the
remaining mode-111 sub-forms). Every other addressing mode for ADD.
SUB/CMP/AND/OR/EOR's own `<ea>` support. Every other non-MOVE
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `ADD.B/W
(xxx).L,Dn`/`Dn,(xxx).L` (R0080, the byte/word absolute-long waves —
first confirming whether this is even a meaningful distinct wave,
since Absolute Long's own addressing field is always 32-bit regardless
of operand size) or, if that question resolves to "not meaningfully
distinct," moving directly to PC-relative displacement (R0080,
read-only). The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0078:

```
releases/
└── R0079_CPU_Add_Absolute_Long_Write/
    ├── R0079_CPU_Add_Absolute_Long_Write.md   (this document)
    ├── specs/
    │   ├── add_dn_al_semantics.md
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
