# Release R0011
## CPU Arithmetic: SUB.L Dn,Dn

**Release ID:** R0011
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0011 decodes and executes SUB.L Dn,Dn — the "second wave" R0010's own
Release Document (Section 15) named: mirroring ADD.L's newly-proven
V/C/X computation mechanism against subtraction's inverted overflow/
borrow logic. The formulas are genuinely different, not a copy with
signs flipped (see Section 2), and this Release also resolves a
question R0010 deliberately left open: whether ADD.L and SUB.L should
share an overflow/carry helper.

It continues the Roadmap's CPU Architecture milestone's Arithmetic
family, building on R0010.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
The CCR computation is instruction semantics
(`specs/sub_semantics.md`), not an architectural-boundary change per
Manifest §7.5. **No new ADR is introduced** — the 6th consecutive
Release reaching this determination, each reasoned fresh. See
`docs/README.md`.

**A web-search result was caught and discarded during planning**: an
initial search claimed SUB does not affect the X flag — this is wrong
(it is CMP's behavior, not SUB's), confirmed via a direct-source
cross-check. Documented in `specs/sub_semantics.md` so a future
Release adding CMP doesn't assume SUB and CMP share this behavior.

**Resolving R0010's open question**: no shared overflow/carry helper
between ADD.L and SUB.L. ADD.L's carry needs 64-bit widening; SUB.L's
borrow is a plain unsigned comparison. ADD.L's overflow formula uses
`~(a^b)`; SUB.L's uses `(a^b)` with no negation. A shared helper would
need a branch parameter and would be the project's first branching
helper — not clearly better than two independent ~4-line blocks. See
`docs/README.md`.

`tests/machine/test_cpu_sub.c` is a **new file** (new mnemonic), same
as `test_cpu_add.c` was for R0010.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that correctly
subtracts one data register from another — computing N/Z from the
full 32-bit result, V from signed overflow (subtraction's formula, not
addition's), C from unsigned borrow, and X identically to C — while
correctly excluding SUBA.L.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_SUB_L_DN_DN_MASK`/`MATCH` — public constants
- `handle_sub_l_dn_dn` — one new private handler
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: `tests/machine/test_cpu_sub.c`, a
  new file with 47 checks

### Excluded

- SUB.B, SUB.W — a natural "second wave" for a future Release
- SUBA.L, SUBA.W (a different mnemonic entirely, no CCR effect)
- Any memory-addressing-mode form of SUB — Dn-direct only, both sides
- SUBX — uses X as an *input*, not just an output
- CMP — structurally similar to SUB but does NOT affect X (see
  Section 2); a genuinely different instruction, not implemented here
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0010 (frozen) — the dispatch table (ADR-0007), the
`AM_CPU_SR_X`/V/C computation precedent ADD.L established, and the
open "shared helper?" question this Release answers.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0010's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — encoding facts; SUB's
  CCR effects freshly verified this session via web search, with one
  incorrect claim (X unaffected) caught and discarded via a
  direct-source cross-check

---

# 7. Outputs

- One new table entry correctly decoding SUB.L Dn,Dn, including real
  V/C/X computation (genuinely different formulas from ADD.L's) and
  the SUBA.L exclusion
- `tests/machine/test_cpu_sub.c`: new file, 47 checks (422 total
  across all eleven suites)
- All ten pre-R0011 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add SUB_L_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_sub_l_dn_dn, 1 table row)

tests/machine/
    test_cpu_sub.c   (new file, 47 checks)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all ten pre-R0011 test files are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0011 is considered complete when:

- `aminds_machine` and all eleven test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_sub` (47 checks) passes;
- all ten prior test suites continue to pass unchanged;
- `git diff --stat` on all ten pre-R0011 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the V/C boundary matrix in `specs/sub_semantics.md` is independently
  re-verified by hand (or script) before the test suite is trusted,
  same discipline as R0006/R0010.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0010's checks, `test_cpu_sub`'s 47-check suite, and
the static allocation check — all passing (422 total). Given
`D1 = 3` and `D0 = 5`, `SUB.L D0,D1` sets `D1 = 0xFFFFFFFE` (-2),
`V=0` (no signed overflow: 3-5=-2 is correct), `C=1` (a borrow
occurred: 3 is unsigned-less-than 5) — the first time Aminds
demonstrates that two sibling instructions sharing the newly-proven
V/C/X mechanism compute genuinely different, independently-verified
formulas rather than reusing one.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_sub` (see Section 9)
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

As R0001-R0010: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

SUB.B/W. SUBA.L/SUBA.W. SUBX. CMP. No memory-addressing forms of SUB.
No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Candidates: ADD.B/W and SUB.B/W
(extending both arithmetic mnemonics' own byte/word forms, mirroring
MOVE.L→MOVE.B/W's precedent); CMP.L Dn,Dn (structurally close to SUB
but with the real, distinct "X unaffected" behavior this Release's
research surfaced); or the deferred Raspberry Pi 4 Platform Bring-Up
once the ordered hardware arrives. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0010:

```
releases/
└── R0011_CPU_Sub_Long/
    ├── R0011_CPU_Sub_Long.md   (this document)
    ├── specs/
    │   ├── sub_semantics.md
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
