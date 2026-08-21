# Release R0235
## CPU Arithmetic: ADDQ.B/W #<data>,-(An), SUBQ.B/W #<data>,-(An)

**Release ID:** R0235
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0235 decodes and executes ADDQ.B/W #<data>,-(An) and SUBQ.B/W
#<data>,-(An) — the natural "second wave" for Predecrement, ADDQ's/
SUBQ's own `<ea>` phase third mechanism (R0234), mirroring EOR's own
R0215→R0216 precedent for this identical mechanism exactly. This
CLOSES Predecrement entirely for both mnemonics, at all three sizes.

**This is the mechanism where A7's own predecrement-by-2-not-1
byte-width exception (established at MOVE's own R0035) first becomes
observable for ADDQ/SUBQ** — the genuinely new research question this
Release resolves, mirroring R0233's own equivalent finding for
Postincrement.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Combines R0234's own decrement-before-access shape with R0233's own
PI byte/word partial-width CCR idiom - a data-flow/instruction-
semantics matter (documented in
`specs/addq_subq_pd_semantics_bw.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0234: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own four
new opcode values (`0x5020`, `0x5060`, `0x5120`, `0x5160`). Found
ZERO existing misdecode-regression tests using these shapes.

**Test addresses deliberately kept wide apart from the start**,
learning directly from R0234's own address-collision test-authoring
bug: every new test in this Release used a strict split between the
opcode-fetch range (`0x2B0`-`0x360`) and the data range (`0x3D0`+),
chosen BEFORE any test was written rather than discovered as a bug
during Gate 4. Zero test-authoring bugs resulted.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
compute a decremented address FIRST, then add/subtract a 3-bit
quick-data value (1-8) to/from the byte/word value at that NEW
address, THEN commit the correct narrow-width decrement amount (1 for
byte on A0-A6, 2 for byte on A7 specifically, 2 for word on every
register) — reusing `predecrement_byte_amount` unchanged.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_B_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_PD_MASK`/`MATCH` — public constants
- `handle_addq_b_pd`, `handle_addq_w_pd`, `handle_subq_b_pd`,
  `handle_subq_w_pd` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 18 new checks in `test_cpu_addq.c`,
  18 new checks in `test_cpu_subq.c`

### Excluded

- Every other addressing-mode mechanism (Displacement, Indexed,
  Absolute Short, Absolute Long) — Predecrement only, now CLOSED
  entirely at all three sizes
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

R0234 (frozen) — the Predecrement mechanism this Release's own
byte/word wave extends. R0233 (frozen) — ADDQ.B/W's/SUBQ.B/W's own PI
partial-width CCR idiom, reused unchanged. R0035 (frozen) —
`predecrement_byte_amount`, reused unchanged for the A7 exception.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0234's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0216 findings (`handle_eor_b_dn_pd`), consulted directly
  to confirm `predecrement_byte_amount`'s own applicability rather
  than assumed

---

# 7. Outputs

- Four new table entries correctly decoding ADDQ.B/W and SUBQ.B/W
  `#<data>,-(An)`, including the A7 byte-width exception
- `tests/machine/test_cpu_addq.c` extended with 18 new checks (263
  total)
- `tests/machine/test_cpu_subq.c` extended with 18 new checks (260
  total)
- All other pre-R0235 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_B_PD / ADDQ_W_PD / SUBQ_B_PD / SUBQ_W_PD
                    opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_b_pd, handle_addq_w_pd,
                    handle_subq_b_pd, handle_subq_w_pd, 4 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new PD byte/word test section, updated main())
    test_cpu_subq.c   (extended: new PD byte/word test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0235
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0235 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (263 total) and `test_cpu_subq` (260
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0235 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms A0-A6 decrement by exactly 1 at byte
  width;
- a dedicated test confirms A7 SPECIFICALLY decrements by exactly 2 at
  byte width, in both privilege modes;
- a dedicated regression confirms the Postincrement shape (R0233's own
  real opcode) still decodes through its own handler, not misrouted
  through the new Predecrement handlers, and INCREMENTS (not
  decrements).

### Note: zero test-authoring bugs, applying R0234's own lesson proactively

Every test address in this Release was chosen from a pre-planned,
strictly separated opcode/data range BEFORE any test was written -
the direct, deliberate application of the lesson R0234's own address-
collision bug taught. Unlike R0234 (where the bug was discovered
reactively during the first build/test run), R0235 avoided it
proactively.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A7 = usp = 0x3D8` and a memory cell at `0x3D6` holding
`10`, `ADDQ.B #1,-(A7)` writes `11` back to address `0x3D6`, then sets
`usp = 0x3D6` — a decrement of exactly 2, not 1 — the A7 byte-width
predecrement exception, observable for the first time in ADDQ's own
history.

**This closes Predecrement entirely for both ADDQ and SUBQ, at all
three sizes (R0234-R0235).**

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
  test-authoring bugs, first clean run for both files, address
  collisions avoided proactively this time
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
**R0236, ADDQ.L/SUBQ.L #<data>,(d16,An)** — Displacement, the next
mechanism EOR's own R0217 opened, mirroring that precedent. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0235_CPU_Addq_Subq_Predecrement_Byte_Word/
    ├── R0235_CPU_Addq_Subq_Predecrement_Byte_Word.md
    ├── specs/
    │   ├── addq_subq_pd_semantics_bw.md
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
