# Release R0024
## CPU Program Control: DBcc (16 conditions)

**Release ID:** R0024
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0024 decodes and executes the sixteen DBcc (Test Condition,
Decrement and Branch) mnemonics — DBT, DBRA, DBHI, DBLS, DBCC, DBCS,
DBNE, DBEQ, DBVC, DBVS, DBPL, DBMI, DBGE, DBLT, DBGT, and DBLE — the
last of the three condition-code-consuming Program Control families
(after Bcc, R0021, and Scc, R0023). DBcc combines two mechanisms
already proven separately: Bcc's own unconditional extension-word read
(R0021) and a masked-preserve register decrement (the same
partial-width idiom EXT.W/MOVE.W established).

It continues the Roadmap's CPU Architecture milestone's Program
Control family, completing it: with this Release, BRA, all fourteen
Bcc conditions, BSR, RTS, all sixteen Scc conditions, and all sixteen
DBcc conditions are complete.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: sixteen more table
rows, one per condition — using `MASK = 0xFFF8` directly, R0023's own
**corrected** mask shape (fix the entire condition field for each row,
wildcard only the 3-bit register field), not re-derived from scratch
and not the `0xF0F8` shape R0023 briefly and incorrectly considered.
This is a direct, load-bearing lesson carried from one Release into
the very next one. **No new ADR is introduced** — the 19th consecutive
Release reaching this determination.

The branch/decrement computation - genuinely identical across all
sixteen conditions - is factored into one private helper,
`resolve_dbcc`, the same "extract a shared non-branching helper once
N≥2 callers exist" idiom `set_nz_flags`, `resolve_conditional_branch`,
and `resolve_scc` all already established. Each of the sixteen
dispatch-table-facing handlers supplies only its own one-line
condition test, per ADR-0007.

**A planned, R0023-anticipated correction, made now**: R0023's own
`test_cpu_scc.c` proactively created a regression-opcode constant,
`OPCODE_DBT_SHAPE` (`0x50C8`), asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`
— correct at the time, since DBcc did not exist yet. It is now DBT's
own real opcode. Following the established pattern: the test is
updated in place, same name, same constant, new assertion proving the
real effect (DBT always falls through without decrementing, since its
own condition — T — is always true).

`tests/machine/test_cpu_dbcc.c` is a **new file** covering all sixteen
mnemonics (mirroring R0021's and R0023's own bundling), with the same
exhaustive 16-combination-per-condition truth-table rigor, plus a
dedicated classic-loop test (`DBRA`, branching back to itself,
terminating after exactly counter+1 iterations — the single strongest
demonstration that the decrement/branch mechanism is genuinely
correct across repeated real execution, not just single-instruction
snapshots).

One test-authoring mistake was caught and corrected during this
Release's own Gate 4 (not a production bug): an initial misdecode-
regression test reused `ST`'s own opcode (`0x50C0`, already real since
R0023) as if it were still unimplemented, asserting
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` — wrong, since ST has been a real,
working opcode since R0023. Corrected to assert ST's own real effect
instead, proving no cross-contamination in *either* direction between
Scc's own `11000` marker and DBcc's own `11001` marker.

---

# 3. Engineering Goal

Extend the opcode dispatch table with sixteen handlers that always
read a 16-bit extension word (regardless of the eventual outcome),
evaluate their own fixed condition, and either leave the specified
Dn's low word untouched and advance `pc` past the extension word
(condition true), or decrement that low word by one and either branch
(displacement-computed target, if the new low word is not `0xFFFF`)
or fall through (if it is) — touching no other register and no CCR bit
at all.

---

# 4. Scope

### Included

- Sixteen `AM_CPU_OPCODE_DB<cc>_MASK`/`MATCH` constant pairs — public
  constants
- `resolve_dbcc` — one new private shared helper
- Sixteen new private handlers (`handle_dbt` through `handle_dble`)
- Sixteen new table rows in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_dbcc.c`, a
  new file with 27 `CHECK` call sites, including sixteen exhaustive
  16-combination truth tables (256 individual assertions) and a
  classic self-referential DBRA loop test
- The R0023-anticipated correction to `tests/machine/test_cpu_scc.c`
  (`OPCODE_DBT_SHAPE`, net +1 check)

### Excluded

- The full-EA (non-Dn-direct) forms of anything - Dn-direct only,
  this project's own consistent posture since R0008
- JMP, JSR (full effective-address modes, a different mechanism)
- RTE, RTD
- Any memory-addressing-mode form of anything
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0021 (frozen) — the sixteen condition values and their boolean
formulas, and the unconditional-extension-word-read discipline. R0023
(frozen) — the corrected `MASK` shape for "one row per condition"
families, reused directly this time without re-deriving from scratch.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Ground-truth-verified via the Musashi 68000 core's own opcode table
  (`dbcc 16 . . 0101....11001...`) and its own reference
  implementation (confirming the unconditional decrement, the
  `!= 0xffff` branch-taken test, and the always-first extension-word
  read), the same higher-rigor cross-check technique R0016 and R0023
  both used

---

# 7. Outputs

- Sixteen new table entries correctly decoding DBT through DBLE,
  including the masked-preserve decrement, the unconditional
  extension-word read, and the Scc non-hazard exclusion
- `tests/machine/test_cpu_dbcc.c`: new file, 27 `CHECK` call sites
  (1238 total across all twenty suites), including 256 individually-
  verified N/Z/V/C-per-condition combinations
- `tests/machine/test_cpu_scc.c` corrected in place (net +1 check)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- Completion of the Program Control family's condition-code-consuming
  mnemonics: Bcc, Scc, and DBcc all now fully implemented

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add sixteen DBcc opcode constant pairs)

src/machine/
    am_cpu.c      (add resolve_dbcc, 16 handlers, 16 table rows)

tests/machine/
    test_cpu_dbcc.c   (new file, 27 CHECK call sites)
    test_cpu_scc.c    (corrected: OPCODE_DBT_SHAPE's comment and
                        test_scc_does_not_misdecode_dbt_shaped_opcode's
                        body, now asserting DBT's real effect)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all eighteen other pre-R0024 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0024 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_dbcc` passes, including all sixteen
  exhaustive truth tables (256 individual N/Z/V/C combinations
  verified) and the classic DBRA loop test (exactly 3 iterations for
  a counter starting at 2, matching the documented counter+1 rule);
- every check in `test_cpu_scc` (corrected suite) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0024 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the `MASK` value is confirmed to match R0023's own corrected shape
  by direct comparison, not merely by the tests passing.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0023's checks, `test_cpu_dbcc`'s suite (including 256
individually-verified condition-formula combinations and a 3-iteration
DBRA loop trace), the corrected `test_cpu_scc` suite, and the static
allocation check — all passing (1238 total `CHECK` call sites). Given
`DBRA D0` with `D0 = 2`, branching back to its own address, three
executions are required before the loop exits: `D0` becomes `1`, then
`0`, then `0xFFFF` (at which point `pc` finally advances past the loop
instead of branching back) — exactly the documented "counter+1
iterations" behavior.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_dbcc` and `test_cpu_scc`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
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
  Target Not Applicable to this Release, per Section 11) — caught and
  corrected a test-authoring mistake (reusing an already-real opcode
  as a misdecode-regression target) before freeze
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0023: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

The full-EA forms of anything. JMP, JSR. RTE, RTD. Any memory-
addressing-mode form of anything. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts,
DMA, bus arbitration, or cycle timing. No historical Amiga memory map.
No Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. With BRA, Bcc, BSR, RTS, Scc, and
DBcc all complete, the Program Control family's PC-relative and
condition-code mechanisms are fully saturated. The natural next step
is memory-addressing modes: a genuinely larger architectural step
(full effective-address computation, likely needing a new ADR), and
the prerequisite for JMP/JSR and every non-Dn,Dn instruction form
across the entire remaining instruction set. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0023:

```
releases/
└── R0024_CPU_Program_Control_Dbcc/
    ├── R0024_CPU_Program_Control_Dbcc.md   (this document)
    ├── specs/
    │   ├── dbcc_semantics.md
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
