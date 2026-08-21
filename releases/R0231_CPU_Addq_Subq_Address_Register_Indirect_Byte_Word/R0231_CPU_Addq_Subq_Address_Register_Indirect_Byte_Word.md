# Release R0231
## CPU Arithmetic: ADDQ.B/W #<data>,(An), SUBQ.B/W #<data>,(An)

**Release ID:** R0231
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0231 decodes and executes ADDQ.B/W #<data>,(An) and SUBQ.B/W
#<data>,(An) — the natural "second wave" for Address Register
Indirect, ADDQ's/SUBQ's own `<ea>` phase first mechanism (R0230),
mirroring EOR's own R0211→R0212 precedent for this identical
mechanism exactly. This CLOSES Address Register Indirect entirely for
both mnemonics, at all three sizes.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Combines R0230's own `<ea>` read-modify-write shape with R0226's/
R0228's own Dn-direct byte/word partial-width CCR idiom — a data-flow/
instruction-semantics matter (documented in
`specs/addq_subq_ai_semantics_bw.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229/R0230: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own four
new opcode values (`0x5010`, `0x5050`, `0x5110`, `0x5150`). Found
**ZERO** existing misdecode-regression tests using these shapes — no
cross-file correction needed this time, unlike R0227's/R0228's own
experience.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
add/subtract a 3-bit quick-data value (1-8) to/from a byte/word value
at the memory address an address register holds — preserving the
destination's stale surrounding bits, computing full N/Z/V/C/X at the
narrow width itself — while correctly resolving A7's own usp/ssp
aliasing and correctly excluding the `.L` `<ea>` shape (R0230's own
real opcode).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_B_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_AI_MASK`/`MATCH` — public constants
- `handle_addq_b_ai`, `handle_addq_w_ai`, `handle_subq_b_ai`,
  `handle_subq_w_ai` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 24 new checks in `test_cpu_addq.c`,
  25 new checks in `test_cpu_subq.c`

### Excluded

- Every other addressing-mode mechanism (Postincrement, Predecrement,
  Displacement, Indexed, Absolute Short, Absolute Long) — Address
  Register Indirect only, now CLOSED entirely at all three sizes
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

R0230 (frozen) — the `<ea>` Address Register Indirect mechanism this
Release's own byte/word wave extends. R0226/R0228 (frozen) — ADD.B/W's/
SUB.B/W's own partial-width CCR idiom, reused unchanged.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0230's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Four new table entries correctly decoding ADDQ.B/W and SUBQ.B/W
  `#<data>,(An)`, including narrow-width CCR computation and correct
  A7 aliasing
- `tests/machine/test_cpu_addq.c` extended with 24 new checks (178
  total)
- `tests/machine/test_cpu_subq.c` extended with 25 new checks (175
  total)
- All other pre-R0231 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_B_AI / ADDQ_W_AI / SUBQ_B_AI / SUBQ_W_AI
                    opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_b_ai, handle_addq_w_ai,
                    handle_subq_b_ai, handle_subq_w_ai, 4 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new AI byte/word test section, updated main())
    test_cpu_subq.c   (extended: new AI byte/word test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0231
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0231 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (178 total) and `test_cpu_subq` (175
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0231 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- the "V and C never both set" finding is re-confirmed at byte width,
  for both mnemonics;
- a dedicated regression confirms the `.L` `<ea>` shape (R0230's own
  real opcode) still decodes through its own handler, not misrouted
  through the new byte/word handlers.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0` pointing at a memory cell holding `0xEF`,
`ADDQ.B #3,(A0)` writes `0xF2` back to that single byte, leaving every
surrounding byte untouched.

**This closes Address Register Indirect entirely for both ADDQ and
SUBQ, at all three sizes (R0230-R0231).**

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
  performed before any code was written; found zero collisions this
  time)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for both files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other addressing-mode mechanism. PC-relative and Immediate
forms. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0232, ADDQ.L/SUBQ.L #<data>,(An)+** — Postincrement, the next
mechanism EOR's own R0213 opened, mirroring that precedent. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0231_CPU_Addq_Subq_Address_Register_Indirect_Byte_Word/
    ├── R0231_CPU_Addq_Subq_Address_Register_Indirect_Byte_Word.md
    ├── specs/
    │   ├── addq_subq_ai_semantics_bw.md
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
