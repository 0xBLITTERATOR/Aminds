# Release R0238
## CPU Arithmetic: ADDQ.L #<data>,(d8,An,Xn), SUBQ.L #<data>,(d8,An,Xn)

**Release ID:** R0238
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0238 decodes and executes ADDQ.L #<data>,(d8,An,Xn) and SUBQ.L
#<data>,(d8,An,Xn) — opening ADDQ's and SUBQ's own fifth `<ea>`
mechanism, Indexed, mirroring EOR's own R0219 establishment pattern
for this identical mechanism exactly. Address Register Indirect
(R0230-R0231), Postincrement (R0232-R0233), Predecrement
(R0234-R0235), and Displacement (R0236-R0237) all closed entirely;
this Release begins the fifth mechanism.

**Indexed's own "brief extension word" is genuinely more complex than
Displacement's own 16-bit-displacement-only extension word** — it
packs an index-register selector (Dn or An), an index size selector
(word sign-extended or long), and only an 8-bit displacement, rather
than Displacement's own single 16-bit field. Despite this greater
internal complexity, the fallible-operation count and `pc`
advancement stay identical to Displacement's own R0236 finding.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
The brief extension word's own three packed fields (index register
select, index size, 8-bit displacement) and the three-term effective
address (`base + index_value + disp8`) were re-derived by direct
inspection of `handle_eor_l_dn_ix`'s own R0219 handler, not assumed
from Displacement's own simpler shape. This is a data-flow/
instruction-semantics matter (documented in
`specs/addq_subq_ix_semantics.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0237: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own two new
opcode values (`0x50B0`, `0x51B0`). Found ZERO existing misdecode
regressions using these shapes.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
read a 16-bit brief extension word, decode its three packed fields
(index register, index size, 8-bit displacement), compute the
effective address as `An + index_value + disp8`, then add/subtract a
3-bit quick-data value (1-8) to/from the 32-bit value at that address
— computing full N/Z/V/C/X exactly as R0236's own Displacement form
does, with NO auto-modify of either the base or index register.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_L_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_L_IX_MASK`/`MATCH` — public constants
- `handle_addq_l_ix`, `handle_subq_l_ix` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 26 new checks in `test_cpu_addq.c`,
  26 new checks in `test_cpu_subq.c`

### Excluded

- ADDQ.B/W, SUBQ.B/W at this mechanism — a natural "second wave" for
  a future Release, mirroring EOR's own R0219→R0220 precedent
- Every other addressing-mode mechanism (Absolute Short, Absolute
  Long)
- PC-relative and Immediate forms — permanently invalid as a
  destination
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0236/R0237 (frozen) — Displacement's own closure, the fourth
mechanism to close before Indexed opens. R0230 (frozen) — the `<ea>`
full CCR formula, reused unchanged. R0219 (frozen) — EOR's own Indexed
establishment pattern, mirrored here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0237's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0219 findings (`handle_eor_l_dn_ix`), consulted directly
  to confirm the brief-extension-word field layout and the three-term
  effective-address computation rather than assumed

---

# 7. Outputs

- Two new table entries correctly decoding ADDQ.L/SUBQ.L
  `#<data>,(d8,An,Xn)`, including correct index-register selection
  (Dn vs An), index-size sign-extension, and 8-bit displacement
  handling
- `tests/machine/test_cpu_addq.c` extended with 26 new checks (337
  total)
- `tests/machine/test_cpu_subq.c` extended with 26 new checks (334
  total)
- All other pre-R0238 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_L_IX / SUBQ_L_IX opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_l_ix, handle_subq_l_ix, 2 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new IX test section, updated main())
    test_cpu_subq.c   (extended: new IX test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0238
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0238 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (337 total) and `test_cpu_subq` (334
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0238 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms an ADDRESS register (not just a data
  register) can be selected as the index register, and computes
  correctly;
- a dedicated test confirms BOTH the base register AND the index
  register are completely unchanged after execution — Indexed has no
  auto-modify at all;
- a dedicated test confirms A7 aliases correctly to usp/ssp when used
  in EITHER role — as the base register AND as the index register —
  in both privilege modes (four combinations total);
- a dedicated test confirms an extension-word read failure leaves
  `cpu` completely unchanged;
- a dedicated regression confirms the Displacement shape (R0236's own
  real opcode) still decodes through its own handler, not misrouted
  through the new Indexed handlers.

### Note: no test-authoring bugs this Release

Every test address was pre-planned into strictly separated ranges
(opcode+extension-word: `0x1A0-0x260`, data: `0x2E0+`) BEFORE any test
was written, continuing R0235's/R0236's/R0237's own proactively-applied
discipline. All checks passed on the first build/test run for both
files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x2E4`, `D2 = 8`, and a memory cell at `0x2F0`
(= `0x2E4 + 8 + 4`) holding `10`, `ADDQ.L #3,(4,A0,D2.L)` writes `13`
back to address `0x2F0`, leaves `A0` and `D2` both unchanged, and
advances `pc` by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addq` and
  `test_cpu_subq` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive cross-file opcode-shape search
  performed before any code was written; found zero collisions)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, all checks passed on the first run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADDQ.B/W, SUBQ.B/W at this mechanism. Every other addressing-mode
mechanism. PC-relative and Immediate forms. No odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0239, ADDQ.B/W/SUBQ.B/W #<data>,(d8,An,Xn)**, the natural "second
wave" for Indexed, mirroring EOR's own R0219→R0220 precedent. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0238_CPU_Addq_Subq_Indexed/
    ├── R0238_CPU_Addq_Subq_Indexed.md
    ├── specs/
    │   ├── addq_subq_ix_semantics.md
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
