# Release R0080
## CPU Add: Absolute Long Byte/Word

**Release ID:** R0080
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0080 decodes and executes `ADD.B (xxx).L,Dn`, `ADD.W (xxx).L,Dn`,
`ADD.B Dn,(xxx).L` and `ADD.W Dn,(xxx).L` — R0078's/R0079's own
byte/word second wave. Mirrors R0077's own analogous wave for Absolute
Short. With this Release, ADD's own Absolute Long mechanism is fully
complete at all three sizes, both directions — the SEVENTH ADD
addressing-mode mechanism to reach that state at every size it
supports.

---

# 2. Architectural Rationale

Gate 0 first resolved an open question flagged in `CPU_MILESTONE_STATE.md`
at R0079's own freeze: is byte/word Absolute Long a genuinely distinct
mechanism, or redundant with Absolute Short given both ultimately just
address a Dn-sized operand? Direct inspection of the cached Musashi
opcode-table source resolved this before any code was written: the
general `add 8/16 er .` / `add 8/16 re .` catch-all rows' own
allowed-ea legend (`A+-DXWLdxI` / `A+-DXWL...`) lists `L` (absolute
long) alongside `W` (absolute short) as separate, independently legal
source/destination classes at both narrow sizes — confirming this is
a real, distinct MC68000 mechanism, not a redundant encoding.

The dispatch mechanism (ADR-0007) is untouched: four more table rows,
combining R0061's/R0062's own opmode substitution with R0078's/R0079's
own ea-mode `111`/sub-mode `001`. `AM_CPU_OPCODE_ADD_B_AL_DN_MATCH =
0xD039`, `ADD_W_AL_DN_MATCH = 0xD079`, `ADD_B_DN_AL_MATCH = 0xD139`,
`ADD_W_DN_AL_MATCH = 0xD179`.

**No new ADR is introduced** — the 79th consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` Absolute Long shape (R0078's own read
direction, R0079's own write direction), with no register read to
reconsider at any size, in either direction.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0080 joint ownership), with 49 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the TWENTY-SECOND consecutive Release to leave it
untouched.

All 49 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers covering the
byte/word Absolute Long matrix for ADD: two pure-read handlers
(reusing R0078's own shape, narrowed) and two read-modify-write
handlers (reusing R0079's own shape, narrowed), each with no register
read at any size, in either direction.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_AL_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_AL_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_AL_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_AL_MASK`/`MATCH` — public constants
- `handle_add_b_al_dn`, `handle_add_w_al_dn`, `handle_add_b_dn_al`,
  `handle_add_w_dn_al` — four new private handlers, reusing
  `am_memory_read32`/`read8`/`read16`/`write8`/`write16` and R0013's
  own byte/word CCR formula, all unchanged
- Four new table rows in `k_opcode_table` (now one hundred and
  seventy entries)
- Host-Side Automated Validation: 49 new tests / 86 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- PC-relative displacement/indexed, Immediate — the remaining three
  mode-111 sub-forms
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long)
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

R0013 (frozen) — the ADD.B/W CCR formula. R0061/R0062 (frozen) — the
byte/word narrow-read/write finding for plain indirect. R0078/R0079
(frozen) — the Absolute Long mechanism and single-32-bit-read address
formula at `.L` size.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 8/16 er .` / `add 8/16 re .` catch-all rows' own legend
  (including `L` for absolute long at both sizes, both directions —
  the key Gate-0 finding resolving this Release's own open question)

---

# 7. Outputs

- Four new table entries correctly decoding `ADD.B/W (xxx).L,Dn`/
  `Dn,(xxx).L`, including correct `pc+=6` advancement
- `tests/machine/test_cpu_add.c` extended with 49 new tests / 86 new
  checks (1821 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Absolute Long matrix now 100% COMPLETE at all three
  sizes, both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B/W_AL_DN, ADD_B/W_DN_AL opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_al_dn, handle_add_w_al_dn,
                    handle_add_b_dn_al, handle_add_w_dn_al,
                    4 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_al_opcode()/add_w_al_opcode()/
                       add_b_dn_al_opcode()/add_w_dn_al_opcode()
                       helpers, 49 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0080 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1821 checks, including R0010's/
  R0013's/R0059's-R0079's own 1735 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0080 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads (read direction) and read-modify-write (write
  direction) are both re-confirmed via dedicated tests at both sizes;
- no register operand at all, no A7 involvement whatsoever, is
  confirmed explicitly at every size, in both directions;
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0075's own `.W` sibling, R0078's/R0079's own
  `.L` absolute-long rows, and each other's own new sibling rows
  within this Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0079's checks, `test_cpu_add`'s extended 1821-check
suite, and the static allocation check — all passing. Given `ADD.B
(0x00000100).L,D1` with `D1` holding `4` and Memory at `0x100` holding
`1`, `D1`'s own low byte becomes `5` and `pc` advances by exactly 6.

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

As R0001-R0079: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

PC-relative, immediate (the remaining mode-111 sub-forms). Every other
addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>` support.
Every other non-MOVE instruction family's own addressing-mode support.
JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With ADD's own Absolute Long
mechanism now fully complete, the natural candidate is `ADD.L
(d16,PC),Dn` (R0081, PC-relative Displacement, sub-mode `010`,
read-only per real hardware). The choice is made by that Release's
own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0079:

```
releases/
└── R0080_CPU_Add_Absolute_Long_Byte_Word/
    ├── R0080_CPU_Add_Absolute_Long_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_al_dn_semantics_bw.md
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
