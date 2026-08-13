# Release R0074
## CPU Add: Indexed Byte/Word

**Release ID:** R0074
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0074 decodes and executes `ADD.B (d8,An,Xn),Dn`, `ADD.W (d8,An,Xn),Dn`,
`ADD.B Dn,(d8,An,Xn)` and `ADD.W Dn,(d8,An,Xn)` — R0072's/R0073's own
byte/word second wave. Mirroring R0061's/R0065's/R0068's/R0071's own
analogous waves for the prior four mechanisms, this Release confirms
— explicitly, not by silent omission — that Indexed's own lack of any
auto-modify side effect means NEITHER A7 byte-size exception
(postincrement or predecrement) applies here, for either the base or
index register. With this Release, ADD's own Indexed mechanism is
fully complete at all three sizes, both directions, closing ADD's own
addressing-mode surface HALFWAY (five of ten total mechanisms) at
every size each supports.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows,
combining R0061's/R0062's own opmode substitution with R0072's/R0073's
own ea-mode `110`. `AM_CPU_OPCODE_ADD_B_IX_DN_MATCH = 0xD030`,
`ADD_W_IX_DN_MATCH = 0xD070`, `ADD_B_DN_IX_MATCH = 0xD130`,
`ADD_W_DN_IX_MATCH = 0xD170`.

**No new ADR is introduced** — the 72nd/73rd consecutive Releases
reaching this determination. Full reasoning in `docs/README.md`.

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` Indexed shape (R0072/R0073), with no
auto-modify arithmetic to reconsider for either register role.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0074 joint ownership), with 60 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the SIXTEENTH consecutive Release to leave it
untouched.

All 60 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers covering the
byte/word Indexed matrix for ADD: two pure-read handlers (reusing
R0072's own shape, narrowed) and two read-modify-write handlers
(reusing R0073's own shape, narrowed), each with no auto-modify side
effect at any size, for either the base or index register.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_IX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_IX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_IX_MASK`/`MATCH` — public constants
- `handle_add_b_ix_dn`, `handle_add_w_ix_dn`, `handle_add_b_dn_ix`,
  `handle_add_w_dn_ix` — four new private handlers, reusing
  `read_address_register`, `am_memory_read8`/`read16`/`write8`/
  `write16`, and R0013's own byte/word CCR formula, all unchanged
- Four new table rows in `k_opcode_table` (now one hundred and
  fifty-eight entries)
- Host-Side Automated Validation: 60 new tests / 119 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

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
- A scale factor / full-format extension word (68020+ only)

---

# 5. Dependencies

R0013 (frozen) — the ADD.B/W CCR formula. R0025 (frozen) —
`read_address_register`. R0061/R0062 (frozen) — the byte/word
narrow-read/write finding for plain indirect. R0072/R0073 (frozen) —
the Indexed mechanism and brief-extension-word ordering at `.L` size.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 8/16 er .` / `add 8/16 re .` catch-all rows' own legend
  (including `X` for `(d8,An,Xn)` at both sizes, both directions)

---

# 7. Outputs

- Four new table entries correctly decoding
  `ADD.B/W (d8,An,Xn),Dn`/`Dn,(d8,An,Xn)`, including correct `pc+=4`
  advancement
- `tests/machine/test_cpu_add.c` extended with 60 new tests / 119 new
  checks (1485 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Indexed matrix now 100% COMPLETE at all three sizes, both
  directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B/W_IX_DN, ADD_B/W_DN_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_ix_dn, handle_add_w_ix_dn,
                    handle_add_b_dn_ix, handle_add_w_dn_ix,
                    4 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_ix_opcode()/add_w_ix_opcode()/
                       add_b_dn_ix_opcode()/add_w_dn_ix_opcode()
                       helpers, 60 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0074 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1485 checks, including R0010's/
  R0013's/R0059's-R0073's own 1366 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0074 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads (read direction) and read-modify-write (write
  direction) are both re-confirmed via dedicated tests at both sizes;
- no auto-modify side effect is confirmed for BOTH the base and index
  registers, at every size;
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0072's/R0073's own `.L` indexed rows, and each
  other's own new sibling rows within this Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0073's checks, `test_cpu_add`'s extended 1485-check
suite, and the static allocation check — all passing. Given `ADD.B
(4,A7,D0.L),D1` in user mode with `usp` holding `0x100`, `D0` (the
index) holding `0`, and `D1` holding `4`, whose Memory content at
`0x100+0+4=0x104` is `1`, `D1`'s own low byte becomes `5` and `usp`
remains exactly `0x100` — no exception, unlike the mirror postincrement
/predecrement cases.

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

As R0001-R0073: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work. No scale factor / full-format extension word (68020+ only).

---

# 15. Next Release

Not prescribed by this document. With ADD's own addressing-mode
surface now HALFWAY complete, the natural candidate is `ADD.L
(xxx).W,Dn` (R0075+, Absolute Short), mirroring MOVE's own R0045
establishment pattern — the first ADD mechanism living in mode-111's
own "extended" addressing space, which uses a DIFFERENT sub-selector
scheme (the register field selects the sub-form, not a size) from the
simple `mode_value * 8` rule that has governed every mechanism (modes
2-6) confirmed so far. The choice is made by that Release's own
Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0073:

```
releases/
└── R0074_CPU_Add_Indexed_Byte_Word/
    ├── R0074_CPU_Add_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_ix_dn_semantics_bw.md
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
