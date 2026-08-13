# Release R0068
## CPU Add: Predecrement Byte/Word

**Release ID:** R0068
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0068 decodes and executes `ADD.B -(An),Dn`, `ADD.W -(An),Dn`, `ADD.B
Dn,-(An)` and `ADD.W Dn,-(An)` — R0066's/R0067's own byte/word second
wave. Mirroring R0065's own analogous wave for postincrement, this
Release re-confirms — not assumes — whether MOVE's own R0035 A7
byte-size PREdecrement exception (decrement by 2, not 1, to keep the
stack pointer word-aligned) transfers to ADD, at BOTH a pure-read
handler and, for the first time, a predecrement read-modify-write
handler. With this Release, ADD's own Predecrement mechanism is fully
complete at all three sizes, both directions.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows,
combining R0061's/R0062's own opmode substitution with R0066's/R0067's
own ea-mode `100`. `AM_CPU_OPCODE_ADD_B_PD_DN_MATCH = 0xD020`,
`ADD_W_PD_DN_MATCH = 0xD060`, `ADD_B_DN_PD_MATCH = 0xD120`,
`ADD_W_DN_PD_MATCH = 0xD160`.

**No new ADR is introduced** — the 64th/65th consecutive Releases
reaching this determination. Full reasoning in `docs/README.md`.

`predecrement_byte_amount` (R0035, file-local to `am_cpu.c`) is
reused unchanged at ADD's own new call sites, for both the pure-read
and the read-modify-write handler — the latter being the FIRST
predecrement read-modify-write handler in this project's history to
need the A7 byte-size exception.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0068 joint ownership), with 92 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the TENTH consecutive Release to leave it
untouched.

All 92 new tests passed on the first full build/test run — R0065's own
already-recorded repeated-N-times lesson was applied proactively from
the start.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers covering the
byte/word Predecrement matrix for ADD: two pure-read handlers (reusing
R0066's own shape, narrowed) and two read-modify-write handlers
(reusing R0067's own shape, narrowed), each correctly deferring the
address-register commit until the relevant Memory operation(s)
succeed, and each correctly applying the A7 byte-size exception where
the register happens to be A7.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_PD_MASK`/`MATCH` — public constants
- `handle_add_b_pd_dn`, `handle_add_w_pd_dn`, `handle_add_b_dn_pd`,
  `handle_add_w_dn_pd` — four new private handlers, reusing
  `read_address_register`, `write_address_register`,
  `predecrement_byte_amount`, `am_memory_read8`/`read16`/`write8`/
  `write16`, and R0013's own byte/word CCR formula, all unchanged
- Four new table rows in `k_opcode_table` (now one hundred and
  forty-six entries)
- Host-Side Automated Validation: 92 new tests / 194 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- Every other addressing mode for ADD (displacement, indexed, absolute
  short/long, PC-relative, immediate)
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

R0013 (frozen) — the ADD.B/W CCR formula. R0025/R0029/R0035 (frozen) —
`read_address_register`, `write_address_register`,
`predecrement_byte_amount`. R0061/R0062 (frozen) — the byte/word
narrow-read/write finding for plain indirect. R0066/R0067 (frozen) —
the predecrement mechanism and ordering convention at `.L` size.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 8/16 er .` / `add 8/16 re .` catch-all rows' own legend
  (including `-` for predecrement at both sizes, both directions)

---

# 7. Outputs

- Four new table entries correctly decoding
  `ADD.B/W -(An),Dn`/`Dn,-(An)`, including correct `pc+=2` advancement
  and correct (A7-aware) auto-modify amount
- `tests/machine/test_cpu_add.c` extended with 92 new tests / 194 new
  checks (991 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Predecrement matrix now 100% COMPLETE at all three sizes,
  both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B/W_PD_DN, ADD_B/W_DN_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_pd_dn, handle_add_w_pd_dn,
                    handle_add_b_dn_pd, handle_add_w_dn_pd,
                    4 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_pd_opcode()/add_w_pd_opcode()/
                       add_b_dn_pd_opcode()/add_w_dn_pd_opcode()
                       helpers, 92 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0068 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (991 checks, including R0010's/
  R0013's/R0059's-R0067's own 797 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0068 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads (read direction) and read-modify-write (write
  direction) are both re-confirmed via dedicated tests at both sizes;
- the address register is confirmed decremented by the correct amount
  for a NORMAL (non-A7) register at both sizes;
- **THE A7 BYTE-SIZE PREDECREMENT EXCEPTION is confirmed for ADD, for
  the first time, in both directions and both privilege modes** (usp/
  ssp decrement by 2, not 1);
- WORD size is confirmed to need no exception, in both directions;
- a full four-quadrant V/C boundary matrix is confirmed per size;
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0065's own byte/word postincrement rows,
  R0066's/R0067's own `.L` predecrement rows, and each other's own new
  sibling rows within this Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0067's checks, `test_cpu_add`'s extended 991-check
suite, and the static allocation check — all passing. Given `ADD.B
D1,-(A7)` in user mode with `usp` holding `0x102` (whose byte content
at `0x100` is `1`) and `D1` holding `4`, Memory at `0x100` becomes `5`,
`usp` becomes `0x100` (a decrement of exactly 2, NOT 1) — the A7
byte-size exception applies identically to ADD as it does to MOVE.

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

As R0001-R0067: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With ADD's own Predecrement mechanism
now fully complete, and Plain Indirect and Postincrement already fully
complete too, the natural candidate is `ADD.L (d16,An),Dn` (R0069+,
Displacement), mirroring MOVE's own R0037-R0040 establishment pattern.
The choice is made by that Release's own Research and Release
Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0067:

```
releases/
└── R0068_CPU_Add_Predecrement_Byte_Word/
    ├── R0068_CPU_Add_Predecrement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_pd_dn_semantics_bw.md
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
