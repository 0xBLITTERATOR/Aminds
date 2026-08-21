# Release R0230
## CPU Arithmetic: ADDQ.L #<data>,(An), SUBQ.L #<data>,(An)

**Release ID:** R0230
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0230 decodes and executes ADDQ.L #<data>,(An) and SUBQ.L #<data>,(An)
— opening ADDQ's and SUBQ's own `<ea>` memory-destination phase, the
only ADDQ/SUBQ surface left unstarted after R0229's own Dn-direct/
An-direct completion. Francesco explicitly directed continuing deeper
into ADDQ/SUBQ rather than pivoting to a fresh instruction family.

Mirrors EOR's own R0211 establishment pattern for this identical
mechanism (Address Register Indirect): opens at `.L` size, both
mnemonics bundled together (the same "one shared mechanism, differing
only by operator" rationale R0016/R0019's own AND+OR bundling and
R0229's own ADDQ+SUBQ-to-An bundling already established).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
**Genuinely DIFFERENT CCR shape from R0229's own An-direct form**,
confirmed via direct Musashi inspection: the `<ea>` memory-destination
form computes FULL CCR (N/Z/V/C/X), reusing `handle_add_l_dn_dn`'s/
`handle_sub_l_dn_dn`'s own R0010/R0011 formulas exactly — the
"flag-untouched" behavior established at R0229 is specific to the
An-DIRECT destination-register form, not a general ADDQ/SUBQ quality.
This is a data-flow/instruction-semantics matter (documented in
`specs/addq_subq_ai_semantics.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for every existing
"ADDQ/SUBQ `<ea>` Address Register Indirect"-shaped misdecode
regression. Found ONE such test per file (`OPCODE_ADDQ_L_AI_SHAPE`/
`OPCODE_SUBQ_L_AI_SHAPE`, both previously asserting
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`) and updated both in place as part
of this same Release.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked — the same mnemonics those files
already own.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
add/subtract a 3-bit quick-data value (1-8) to/from a 32-bit value at
the memory address an address register holds — computing full N/Z/V/C/X
exactly as the Dn-direct forms do — while correctly resolving A7's own
usp/ssp aliasing and correctly excluding the Dn-direct and An-direct
shapes (both already real, from R0225-R0229).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_L_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_L_AI_MASK`/`MATCH` — public constants
- `handle_addq_l_ai`, `handle_subq_l_ai` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 34 new checks in `test_cpu_addq.c`
  (including 1 planned correction), 34 new checks in `test_cpu_subq.c`
  (including 1 planned correction)

### Excluded

- ADDQ.B/W, SUBQ.B/W at this mechanism — a natural "second wave" for
  a future Release, mirroring every prior EOR/ADDQ/SUBQ byte/word
  sequencing
- Every other addressing-mode mechanism (Postincrement, Predecrement,
  Displacement, Indexed, Absolute Short, Absolute Long) — Address
  Register Indirect only, this Release's own isolated mechanism
- PC-relative and Immediate forms — permanently invalid as a
  destination, the same fact established at EOR's own R0211 opening
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0225-R0229 (frozen) — the dispatch table (ADR-0007), and every
existing ADDQ/SUBQ constant/handler this Release's own doc comments
cross-reference. R0025/R0029 (frozen) — `read_address_register`/
`write_address_register`, reused unchanged. R0211 (frozen) — EOR's
own Address Register Indirect establishment pattern, mirrored here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0229's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Cached Musashi source (`m68k_in.c`) — `M68KMAKE_OP(addq, 32, ., .)`
  and the `subq` equivalent, consulted directly to confirm the
  `<ea>` memory-destination form computes full CCR (genuinely
  different from R0229's own An-direct finding)

---

# 7. Outputs

- Two new table entries correctly decoding ADDQ.L/SUBQ.L
  `#<data>,(An)`, including full CCR computation and correct A7
  aliasing
- `tests/machine/test_cpu_addq.c` extended with 34 new checks (154
  total), including 1 planned correction
- `tests/machine/test_cpu_subq.c` extended with 34 new checks (150
  total), including 1 planned correction
- All other pre-R0230 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_L_AI / SUBQ_L_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_l_ai, handle_subq_l_ai, 2 table rows)

tests/machine/
    test_cpu_addq.c   (extended: 1 test updated in place, new AI test
                        section, updated main())
    test_cpu_subq.c   (extended: 1 test updated in place, new AI test
                        section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0230
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0230 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (154 total) and `test_cpu_subq` (150
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0230 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- the "V and C never both set" finding (R0225/R0227) is re-confirmed
  at the `<ea>` memory-destination form by a dedicated boundary-sweep
  regression, for both mnemonics;
- dedicated regressions confirm the Dn-direct and An-direct shapes
  still decode through their OWN handlers, not misrouted through the
  new AI handler (the An-direct check additionally confirms the CCR
  stays untouched, proving the correct handler ran).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0` pointing at a memory cell holding `0x7FFFFFFC`,
`ADDQ.L #8,(A0)` writes `0x80000004` back to that cell with `V=1,
C=0` — the same positive-overflow shape ADDQ.L Dn/An demonstrated
before, now proven correct at the `<ea>` memory-destination form too.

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
  performed before any code was written, continuing R0229's own
  discipline)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs this time, first clean run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ADDQ.B/W, SUBQ.B/W at this mechanism. Every other addressing-mode
mechanism. PC-relative and Immediate forms (permanently invalid as a
destination). No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0231, ADDQ.B/W #<data>,(An), SUBQ.B/W #<data>,(An)**, the natural
"second wave" for this same mechanism, mirroring EOR's own
R0211→R0212 precedent. After that, the remaining six mechanisms
(Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long) each need their own establishment/byte-word-wave pair,
following EOR's own R0213-R0224 pacing. The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0230_CPU_Addq_Subq_Address_Register_Indirect/
    ├── R0230_CPU_Addq_Subq_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── addq_subq_ai_semantics.md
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
