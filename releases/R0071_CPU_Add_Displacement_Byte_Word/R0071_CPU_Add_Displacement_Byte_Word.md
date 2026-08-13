# Release R0071
## CPU Add: Displacement Byte/Word

**Release ID:** R0071
**Status:** FROZEN (2026-08-13 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0071 decodes and executes `ADD.B (d16,An),Dn`, `ADD.W (d16,An),Dn`,
`ADD.B Dn,(d16,An)` and `ADD.W Dn,(d16,An)` — R0069's/R0070's own
byte/word second wave. Mirroring R0065's/R0068's own analogous waves
for postincrement/predecrement, this Release confirms — explicitly,
not by silent omission — that Displacement's own lack of any
auto-modify side effect means NEITHER A7 byte-size exception
(postincrement or predecrement) applies here. With this Release, ADD's
own Displacement mechanism is fully complete at all three sizes, both
directions.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows,
combining R0061's/R0062's own opmode substitution with R0069's/R0070's
own ea-mode `101`. `AM_CPU_OPCODE_ADD_B_DI_DN_MATCH = 0xD028`,
`ADD_W_DI_DN_MATCH = 0xD068`, `ADD_B_DN_DI_MATCH = 0xD128`,
`ADD_W_DN_DI_MATCH = 0xD168`.

**No new ADR is introduced** — the 68th/69th consecutive Releases
reaching this determination. Full reasoning in `docs/README.md`.

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` Displacement shape (R0069/R0070), with no
auto-modify arithmetic to reconsider.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0071 joint ownership), with 84 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the THIRTEENTH consecutive Release to leave it
untouched.

All 84 new tests passed on the first full build/test run.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers covering the
byte/word Displacement matrix for ADD: two pure-read handlers (reusing
R0069's own shape, narrowed) and two read-modify-write handlers
(reusing R0070's own shape, narrowed), each with no auto-modify side
effect at any size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_DI_MASK`/`MATCH` — public constants
- `handle_add_b_di_dn`, `handle_add_w_di_dn`, `handle_add_b_dn_di`,
  `handle_add_w_dn_di` — four new private handlers, reusing
  `read_address_register`, `am_memory_read8`/`read16`/`write8`/
  `write16`, and R0013's own byte/word CCR formula, all unchanged
- Four new table rows in `k_opcode_table` (now one hundred and
  fifty-two entries)
- Host-Side Automated Validation: 84 new tests / 163 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- Every other addressing mode for ADD (indexed, absolute short/long,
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

---

# 5. Dependencies

R0013 (frozen) — the ADD.B/W CCR formula. R0025 (frozen) —
`read_address_register`. R0061/R0062 (frozen) — the byte/word
narrow-read/write finding for plain indirect. R0069/R0070 (frozen) —
the Displacement mechanism and extension-word ordering at `.L` size.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 8/16 er .` / `add 8/16 re .` catch-all rows' own legend
  (including `D` for `(d16,An)` at both sizes, both directions)

---

# 7. Outputs

- Four new table entries correctly decoding
  `ADD.B/W (d16,An),Dn`/`Dn,(d16,An)`, including correct `pc+=4`
  advancement
- `tests/machine/test_cpu_add.c` extended with 84 new tests / 163 new
  checks (1264 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own Displacement matrix now 100% COMPLETE at all three sizes,
  both directions

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B/W_DI_DN, ADD_B/W_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_di_dn, handle_add_w_di_dn,
                    handle_add_b_dn_di, handle_add_w_dn_di,
                    4 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_di_opcode()/add_w_di_opcode()/
                       add_b_dn_di_opcode()/add_w_dn_di_opcode()
                       helpers, 84 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0071 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1264 checks, including R0010's/
  R0013's/R0059's-R0070's own 1101 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0071 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads (read direction) and read-modify-write (write
  direction) are both re-confirmed via dedicated tests at both sizes;
- no auto-modify side effect is confirmed for the address register,
  including A7, at every size;
- a full four-quadrant V/C boundary matrix is confirmed per size;
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0069's/R0070's own `.L` displacement rows, and
  each other's own new sibling rows within this Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0070's checks, `test_cpu_add`'s extended 1264-check
suite, and the static allocation check — all passing. Given `ADD.B
D1,(4,A7)` in user mode with `usp` holding `0x100` (whose byte content
at `0x104` is `1`) and `D1` holding `4`, Memory at `0x104` becomes `5`
and `usp` remains exactly `0x100` — no exception, unlike the mirror
postincrement/predecrement cases.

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

As R0001-R0070: all acceptance criteria satisfied, validation evidence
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

Not prescribed by this document. With ADD's own first FOUR addressing-
mode mechanisms now fully complete, the natural candidate is `ADD.L
(d8,An,Xn),Dn` (R0072+, Indexed), mirroring MOVE's own R0041
establishment pattern — expected to introduce its own brief-extension-
word sub-format (index register type/number/size, 8-bit displacement),
a genuinely different extension-word shape from Displacement's own
simple 16-bit field. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0070:

```
releases/
└── R0071_CPU_Add_Displacement_Byte_Word/
    ├── R0071_CPU_Add_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_di_dn_semantics_bw.md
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
