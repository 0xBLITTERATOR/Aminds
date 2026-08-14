# Release R0084
## CPU Add: PC-Relative Indexed Byte/Word

**Release ID:** R0084
**Status:** FROZEN (2026-08-14 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0084 decodes and executes `ADD.B (d8,PC,Xn),Dn` and
`ADD.W (d8,PC,Xn),Dn` — R0083's own byte/word second wave. Mirrors
R0072's/R0082's own analogous byte/word waves for Indexed and
PC-relative Displacement. With this Release, ADD's own PC-Relative
Indexed mechanism is fully complete — all three sizes, its own ONLY
direction (this mechanism permanently has no write direction,
confirmed at R0083). This is the NINTH ADD addressing-mode mechanism
to reach full completion.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows
(not four — there is no write-direction pair to add, same structural
consequence R0082 already established for PC-relative Displacement's
own byte/word wave), combining R0061's own opmode substitution with
R0083's own ea-mode `111`/sub-mode `011`.
`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B`,
`ADD_W_PCIX_DN_MATCH = 0xD07B`.

**No new ADR is introduced** — the 83rd consecutive Release reaching
this determination. Full reasoning in `docs/README.md`.

No new helper is introduced — the byte/word handlers narrow the width
of the already-proven `.L` PC-Relative Indexed shape (R0083), reusing
the identical `pc+2` base and R0072's own index-decode machinery
unchanged.

`tests/machine/test_cpu_add.c` is **extended in place** (R0010+R0013+
R0059-R0084 joint ownership), with 25 new tests. `tests/machine/test_cpu_move.c`
remains unmodified — the TWENTY-SIXTH consecutive Release to leave it
untouched.

All 25 new tests passed on the first full build/test run — every new
test's own target address was deliberately chosen well clear of the
opcode/extension-word region, proactively applying R0083's own
just-caught lesson rather than discovering it again.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers covering the
byte/word PC-Relative Indexed matrix for ADD: two pure-read handlers
(reusing R0083's own shape, narrowed) — there is no write-direction
pair, since this mechanism has none at any size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADD_B_PCIX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_PCIX_DN_MASK`/`MATCH` — public constants
- `handle_add_b_pcix_dn`, `handle_add_w_pcix_dn` — two new private
  handlers, reusing `am_memory_read8`/`read16`, `read_address_register`
  for the index role, and R0013's own byte/word CCR formula, all
  unchanged
- Two new table rows in `k_opcode_table` (now one hundred and
  seventy-six entries)
- Host-Side Automated Validation: 25 new tests / 46 new checks added
  to `tests/machine/test_cpu_add.c` (extended, not forked)

### Excluded

- `ADD.B/W Dn,(d8,PC,Xn)` — **permanently out of scope**, same reason
  as R0083's own `.L`-size write direction (real hardware forbids
  PC-relative destinations)
- Immediate addressing (mode 111/100) — the FINAL remaining ADD
  addressing-mode sub-form
- Every other addressing mode for ADD (already complete: plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short, absolute long, PC-relative displacement)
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

R0013 (frozen) — the ADD.B/W CCR formula. R0061 (frozen) — the
byte/word narrow-read finding for plain indirect. R0083 (frozen) —
the PC-Relative Indexed mechanism, `pc+2` base formula, and R0072's
own index-decode machinery at `.L` size.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — the general
  `add 8/16 er .` catch-all rows' own legend (lowercase `x` for
  PC-relative indexed at both sizes)

---

# 7. Outputs

- Two new table entries correctly decoding `ADD.B/W (d8,PC,Xn),Dn`,
  including correct `pc+=4` advancement
- `tests/machine/test_cpu_add.c` extended with 25 new tests / 46 new
  checks (1980 total in this suite)
- All other prior test files (including `test_cpu_move.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- ADD's own PC-Relative Indexed matrix now 100% COMPLETE at all three
  sizes, its own only direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADD_B/W_PCIX_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_add_b_pcix_dn, handle_add_w_pcix_dn,
                    2 table rows)

tests/machine/
    test_cpu_add.c   (extended: add_b_pcix_opcode()/add_w_pcix_opcode()
                       helpers, 25 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
`tests/machine/test_cpu_move.c` are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0084 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_add` (1980 checks, including R0010's/
  R0013's/R0059's-R0083's own 1934 unchanged) passes;
- all other prior test suites (including `test_cpu_move`) continue to
  pass unchanged;
- `git diff --stat` on all other pre-R0084 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h`/`.c`
  is empty;
- narrow reads are re-confirmed via dedicated tests at both sizes;
- every A register is confirmed completely untouched — there is no
  base register at all;
- misdecode regression against R0061's own byte/word plain-indirect
  row, R0083's own `.L` PC-relative-indexed row, and each other's own
  new sibling row within this Release.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0083's checks, `test_cpu_add`'s extended 1980-check
suite, and the static allocation check — all passing. Given `ADD.B
(0x20,PC,D0.L),D1` at `pc=0x10` with `D0` holding `0`, `D1` holding
`10`, and the byte value `20` stored at address `0x32`
(`pc+2+D0+0x20`), `D1`'s own low byte becomes `30` and `pc` advances
by exactly 4.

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

As R0001-R0083: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`ADD.B/W Dn,(d8,PC,Xn)` — permanently out of scope. Immediate
addressing (the final remaining ADD addressing-mode sub-form). Every
other addressing mode for ADD. SUB/CMP/AND/OR/EOR's own `<ea>`
support. Every other non-MOVE instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With ADD's own PC-Relative Indexed
mechanism now fully complete, the natural — and final — candidate is
beginning Immediate addressing (mode 111/100, sub-mode `100`), the
TENTH and LAST ADD addressing-mode mechanism. Closing it will complete
ADD's own ENTIRE addressing-mode surface. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0083:

```
releases/
└── R0084_CPU_Add_PC_Relative_Indexed_Byte_Word/
    ├── R0084_CPU_Add_PC_Relative_Indexed_Byte_Word.md   (this document)
    ├── specs/
    │   ├── add_pcix_dn_semantics_bw.md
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
