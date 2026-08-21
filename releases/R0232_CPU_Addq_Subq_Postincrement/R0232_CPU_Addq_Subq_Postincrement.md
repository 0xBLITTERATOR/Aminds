# Release R0232
## CPU Arithmetic: ADDQ.L #<data>,(An)+, SUBQ.L #<data>,(An)+

**Release ID:** R0232
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0232 decodes and executes ADDQ.L #<data>,(An)+ and SUBQ.L
#<data>,(An)+ — opening ADDQ's and SUBQ's own second `<ea>` mechanism,
Postincrement, mirroring EOR's own R0213 establishment pattern for
this identical mechanism exactly. Address Register Indirect closed
entirely at R0231; this Release begins the next mechanism.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Read-modify-write at the PRE-increment address, then increment An by
4 ONLY AFTER a successful write — mirrors `handle_eor_l_dn_pi`'s own
R0213 shape exactly, re-confirmed rather than assumed to extend
Address Register Indirect's own (no auto-modify) shape. This is a
data-flow/instruction-semantics matter (documented in
`specs/addq_subq_pi_semantics.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0231: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own two new
opcode values (`0x5098`, `0x5198`). Found ZERO existing misdecode
regressions using these shapes.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
add/subtract a 3-bit quick-data value (1-8) to/from a 32-bit value at
the memory address an address register holds, THEN advance that
address register by 4 — but only once the read and write both
succeed — computing full N/Z/V/C/X exactly as Address Register
Indirect's own form does.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_L_PI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_L_PI_MASK`/`MATCH` — public constants
- `handle_addq_l_pi`, `handle_subq_l_pi` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 24 new checks in `test_cpu_addq.c`,
  24 new checks in `test_cpu_subq.c`

### Excluded

- ADDQ.B/W, SUBQ.B/W at this mechanism — a natural "second wave" for
  a future Release, mirroring EOR's own R0213→R0214 precedent
- Every other addressing-mode mechanism (Predecrement, Displacement,
  Indexed, Absolute Short, Absolute Long)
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

R0230/R0231 (frozen) — Address Register Indirect's own full CCR shape,
reused unchanged. R0025/R0029 (frozen) — `read_address_register`/
`write_address_register`, reused unchanged. R0213 (frozen) — EOR's own
Postincrement establishment pattern, mirrored here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0231's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0213 findings (`handle_eor_l_dn_pi`), consulted directly
  to confirm the write-back-only-on-success ordering rather than
  assumed

---

# 7. Outputs

- Two new table entries correctly decoding ADDQ.L/SUBQ.L
  `#<data>,(An)+`, including correct post-increment ordering and A7
  aliasing
- `tests/machine/test_cpu_addq.c` extended with 24 new checks (202
  total)
- `tests/machine/test_cpu_subq.c` extended with 24 new checks (199
  total)
- All other pre-R0232 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_L_PI / SUBQ_L_PI opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_l_pi, handle_subq_l_pi, 2 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new PI test section, updated main())
    test_cpu_subq.c   (extended: new PI test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0232
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0232 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (202 total) and `test_cpu_subq` (199
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0232 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms the address register is incremented by
  exactly 4, AFTER the write;
- a dedicated test confirms a destination read failure leaves the
  address register completely unincremented;
- a dedicated regression confirms the Address Register Indirect shape
  (R0230's own real opcode) still decodes through its own handler,
  not misrouted through the new Postincrement handlers, and does NOT
  increment its own An.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x100` pointing at a memory cell holding `10`,
`ADDQ.L #3,(A0)+` writes `13` back to address `0x100`, then sets
`A0 = 0x104`.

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

ADDQ.B/W, SUBQ.B/W at this mechanism. Every other addressing-mode
mechanism. PC-relative and Immediate forms. No odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not fully prescribed by this document, but strongly indicated:
**R0233, ADDQ.B/W/SUBQ.B/W #<data>,(An)+**, the natural "second wave"
for Postincrement, mirroring EOR's own R0213→R0214 precedent. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0232_CPU_Addq_Subq_Postincrement/
    ├── R0232_CPU_Addq_Subq_Postincrement.md
    ├── specs/
    │   ├── addq_subq_pi_semantics.md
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
