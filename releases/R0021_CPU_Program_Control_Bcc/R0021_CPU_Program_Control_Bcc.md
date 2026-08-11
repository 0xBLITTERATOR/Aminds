# Release R0021
## CPU Program Control: Bcc (14 conditional branches)

**Release ID:** R0021
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0021 decodes and executes the fourteen real Bcc conditional branches
— BHI, BLS, BCC, BCS, BNE, BEQ, BVC, BVS, BPL, BMI, BGE, BLT, BGT, and
BLE — the "second wave" R0020 itself named, reusing BRA's own
PC-relative mechanism and adding the one thing BRA never needed:
reading the CCR and deciding whether to branch at all.

It continues the Roadmap's CPU Architecture milestone's Program
Control family, building on R0020.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: fourteen more table
rows, each a fully-pinned `MASK 0xFF00` matching one condition's own
top byte (`0x62`-`0x6F`). **No new ADR is introduced** — the 16th
consecutive Release reaching this determination. The branch/no-branch
pc computation - genuinely identical across all fourteen conditions,
and largely identical to R0020's own `handle_bra` - is factored into
one private helper, `resolve_conditional_branch`, the same
"extract a shared non-branching helper once N≥2 callers exist" idiom
`set_nz_flags` established (R0005), applied here for the first time to
something other than a CCR-computation helper. Each of the fourteen
dispatch-table-facing handlers still supplies only its own one-line
condition test - no handler branches on the opcode's own condition
field at runtime, preserving ADR-0007's "no shared/branching handlers"
invariant at the dispatch level.

**A conscious choice was made NOT to modify R0020's own frozen
`handle_bra`** to also call `resolve_conditional_branch` (which could
technically absorb BRA's own case as "always condition_true"). A few
duplicated lines in the new helper were preferred over retroactively
touching an already-frozen Release's handler - consistent with this
project's general caution around modifying prior frozen work only
when a real defect or genuine collision demands it (see Section 2's
own precedent discussion below).

**A planned, R0020-anticipated correction, made now**: R0020's own
`test_cpu_bra.c` proactively created two regression-opcode constants,
`OPCODE_BCC_LOWEST_SHAPE` (`0x6200`) and `OPCODE_BCC_HIGHEST_SHAPE`
(`0x6F00`), asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED` — correct at
the time, since no conditional Bcc existed yet. Both are now BHI's and
BLE's own real opcodes respectively. Following the established pattern
(R0013/R0014/R0015/R0018): both tests are **updated in place**, same
names, same constants, new assertions proving the real effect. This is
a same-family, same-Release-author planned correction (BRA and Bcc are
both mine, in this same milestone), the cleanest version of this
pattern yet - not a surprise discovered mid-Release, but the exact
prediction R0020's own comments named.

`tests/machine/test_cpu_bcc.c` is a **new file** covering all fourteen
mnemonics (one file for the whole condition family, mirroring R0016's
own AND+OR bundling), with each condition's own boolean formula given
**exhaustive** truth-table coverage (all sixteen N/Z/V/C combinations,
independently re-derived rather than copied from `am_cpu.c`'s own
boolean expressions) - the CPU Architecture milestone's own stated
priority, "correctness always has priority over execution speed,"
applied literally to the single highest-risk fact this Release
introduces: fourteen distinct boolean formulas, any one of which being
wrong would silently corrupt every future conditional code path built
on it.

---

# 3. Engineering Goal

Extend the opcode dispatch table with fourteen handlers that read the
CCR, evaluate their own fixed condition, and either branch (reusing
BRA's own base+displacement computation) or advance `pc` past the
full instruction (including any extension word) — touching no data or
address register and no CCR bit at all, while always attempting any
required extension-word read regardless of whether the branch will be
taken, matching real hardware's own unconditional instruction fetch.

---

# 4. Scope

### Included

- Fourteen `AM_CPU_OPCODE_B??_MASK`/`MATCH` constant pairs — public
  constants
- `resolve_conditional_branch` — one new private shared helper
- Fourteen new private handlers (`handle_bhi` through `handle_ble`)
- Fourteen new table rows in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_bcc.c`, a
  new file with 25 checks, including a full 16-combination truth
  table per condition (224 of those 25... — see Section 7 for the
  precise count)
- The R0020-anticipated correction to `tests/machine/test_cpu_bra.c`
  (net zero check-count change: 2 removed, 2 added, in each of the
  two corrected tests)

### Excluded

- BSR (still deferred — needs its own new mechanism: a handler-
  initiated Memory *write* and real stack-pointer use)
- DBcc, Scc (related mnemonics sharing condition-code evaluation but
  with their own distinct encodings and effects)
- JMP, JSR, RTS, RTE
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

R0020 (frozen) — the dispatch table (ADR-0007), the PC-relative
branch mechanism (base = opcode address + 2, byte-vs-word-extension
displacement rule), and the two proactively-created regression-opcode
constants this Release corrects.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0020's frozen state as the concrete mechanism this Release reuses
  - no new web search needed for the branch-target computation itself
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cross-checked directly (two independent sources) for all fourteen
  condition field values and their exact boolean formulas

---

# 7. Outputs

- Fourteen new table entries correctly decoding BHI through BLE,
  including CCR condition evaluation, the not-taken pc-advance rule,
  and the unconditional extension-word-fetch behavior
- `tests/machine/test_cpu_bcc.c`: new file, 25 `CHECK` call sites
  (this project's own running-total convention, `grep -c "CHECK("`).
  One of those 25 call sites lives inside `run_truth_table`'s shared
  loop body and executes once per N/Z/V/C combination per condition -
  224 individual pass/fail assertions (14 conditions × 16
  combinations), all visible in the printed test log even though the
  running "checks" total only counts the call site once
- All fifteen other prior test files requiring zero source edits
- `tests/machine/test_cpu_bra.c` corrected in place (net check-count
  unchanged)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add fourteen Bcc opcode constant pairs)

src/machine/
    am_cpu.c      (add resolve_conditional_branch, 14 handlers, 14 table rows)

tests/machine/
    test_cpu_bcc.c   (new file: mechanism tests via BEQ + 14 exhaustive
                       truth tables)
    test_cpu_bra.c   (corrected in place: OPCODE_BCC_LOWEST_SHAPE's and
                       OPCODE_BCC_HIGHEST_SHAPE's comments and their
                       two tests' bodies, now asserting the real
                       BHI/BLE effects)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all fifteen other pre-R0021 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0021 is considered complete when:

- `aminds_machine` and all seventeen test executables build
  successfully under the same warnings-as-errors configuration
  established in R0001;
- every check in `test_cpu_bcc` passes, including all fourteen
  exhaustive truth tables (224 individual N/Z/V/C combinations
  verified, zero exceptions);
- every check in `test_cpu_bra` (28 checks, including the two
  corrected tests) passes;
- all fifteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all fifteen other pre-R0021 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- each of the fourteen condition formulas is independently re-derived
  in the test file (not copy-pasted from `am_cpu.c`'s own boolean
  expressions) and verified against all sixteen N/Z/V/C combinations;
- the extension-word-read-happens-regardless-of-outcome behavior is
  confirmed by two dedicated tests (failure when the branch would be
  taken, and failure when it would not be).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0020's checks, `test_cpu_bcc`'s suite (including 224
individually-printed and verified N/Z/V/C combinations across the
fourteen truth tables), the corrected `test_cpu_bra` suite, and the
static allocation check — all passing (1125 total `CHECK` call sites
across all seventeen suites, 1100 pre-existing + 25 new). Given `BEQ`
with `Z` set and displacement byte `0x10` at `pc = 0x00000010`, `pc`
becomes `0x00000022` (branch taken). Given the same opcode with `Z`
clear, `pc` becomes `0x00000012` (branch not taken, `pc` simply
advances past the one-word instruction).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_bcc` and `test_cpu_bra`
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
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0020: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

BSR (needs its own new mechanism). DBcc, Scc, JMP, JSR, RTS, RTE. Any
memory-addressing-mode form of anything. No odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. With BRA and all fourteen
conditional Bcc variants complete, the natural next Program Control
candidate is BSR (with RTS) - its own new mechanism (handler-initiated
Memory writes, and the project's first real use of the stack pointer/
A7). DBcc and Scc are also plausible, sharing this Release's own
condition-evaluation logic but with distinct decrement-and-branch or
set-byte effects. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0020:

```
releases/
└── R0021_CPU_Program_Control_Bcc/
    ├── R0021_CPU_Program_Control_Bcc.md   (this document)
    ├── specs/
    │   ├── bcc_semantics.md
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
