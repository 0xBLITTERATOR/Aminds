# Release R0233
## CPU Arithmetic: ADDQ.B/W #<data>,(An)+, SUBQ.B/W #<data>,(An)+

**Release ID:** R0233
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0233 decodes and executes ADDQ.B/W #<data>,(An)+ and SUBQ.B/W
#<data>,(An)+ — the natural "second wave" for Postincrement, ADDQ's/
SUBQ's own `<ea>` phase second mechanism (R0232), mirroring EOR's own
R0213→R0214 precedent for this identical mechanism exactly. This
CLOSES Postincrement entirely for both mnemonics, at all three sizes.

**This is the mechanism where A7's own postincrement-by-2-not-1
byte-width exception (established at MOVE's own R0033) first becomes
observable for ADDQ/SUBQ** — the genuinely new research question this
Release resolves.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: four more table rows.
Combines R0232's own postincrement write-back-only-on-success shape
with R0231's own AI byte/word partial-width CCR idiom - a data-flow/
instruction-semantics matter (documented in
`specs/addq_subq_pi_semantics_bw.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0232: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own four
new opcode values (`0x5018`, `0x5058`, `0x5118`, `0x5158`). Found
ZERO existing misdecode-regression tests using these shapes.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with four handlers that correctly
add/subtract a 3-bit quick-data value (1-8) to/from a byte/word value
at the memory address an address register holds, THEN advance that
register by the correct narrow-width amount (1 for byte on A0-A6, 2
for byte on A7 specifically, 2 for word on every register) — reusing
`postincrement_byte_amount` unchanged, the same helper every prior
Postincrement-capable mnemonic in this project has used since R0031.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_B_PI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_PI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_PI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_PI_MASK`/`MATCH` — public constants
- `handle_addq_b_pi`, `handle_addq_w_pi`, `handle_subq_b_pi`,
  `handle_subq_w_pi` — four new private handlers
- Four new table rows in `k_opcode_table`
- Host-Side Automated Validation: 18 new checks in `test_cpu_addq.c`,
  18 new checks in `test_cpu_subq.c`

### Excluded

- Every other addressing-mode mechanism (Predecrement, Displacement,
  Indexed, Absolute Short, Absolute Long) — Postincrement only, now
  CLOSED entirely at all three sizes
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

R0232 (frozen) — the Postincrement mechanism this Release's own
byte/word wave extends. R0231 (frozen) — ADDQ.B/W's/SUBQ.B/W's own
AI partial-width CCR idiom, reused unchanged. R0031 (frozen) —
`postincrement_byte_amount`, reused unchanged for the A7 exception.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0232's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0214 findings (`handle_eor_b_dn_pi`), consulted directly
  to confirm `postincrement_byte_amount`'s own applicability rather
  than assumed

---

# 7. Outputs

- Four new table entries correctly decoding ADDQ.B/W and SUBQ.B/W
  `#<data>,(An)+`, including the A7 byte-width exception
- `tests/machine/test_cpu_addq.c` extended with 18 new checks (220
  total)
- `tests/machine/test_cpu_subq.c` extended with 18 new checks (217
  total)
- All other pre-R0233 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_B_PI / ADDQ_W_PI / SUBQ_B_PI / SUBQ_W_PI
                    opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_b_pi, handle_addq_w_pi,
                    handle_subq_b_pi, handle_subq_w_pi, 4 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new PI byte/word test section, updated main())
    test_cpu_subq.c   (extended: new PI byte/word test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0233
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0233 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (220 total) and `test_cpu_subq` (217
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0233 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms A0-A6 advance by exactly 1 at byte width;
- a dedicated test confirms A7 SPECIFICALLY advances by exactly 2 at
  byte width, in both privilege modes;
- a dedicated regression confirms the AI shape (R0231's own real
  opcode) still decodes through its own handler, not misrouted
  through the new Postincrement handlers, and does NOT increment.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A7 = usp = 0x100` pointing at a memory cell holding
`10`, `ADDQ.B #1,(A7)+` writes `11` back to address `0x100`, then sets
`usp = 0x102` — NOT `0x101` — the A7 byte-width exception, observable
for the first time in ADDQ's own history.

**This closes Postincrement entirely for both ADDQ and SUBQ, at all
three sizes (R0232-R0233).**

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
**R0234, ADDQ.L/SUBQ.L #<data>,-(An)** — Predecrement, the next
mechanism EOR's own R0215 opened, mirroring that precedent. The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0233_CPU_Addq_Subq_Postincrement_Byte_Word/
    ├── R0233_CPU_Addq_Subq_Postincrement_Byte_Word.md
    ├── specs/
    │   ├── addq_subq_pi_semantics_bw.md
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
