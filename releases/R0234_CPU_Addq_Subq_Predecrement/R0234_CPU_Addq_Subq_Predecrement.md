# Release R0234
## CPU Arithmetic: ADDQ.L #<data>,-(An), SUBQ.L #<data>,-(An)

**Release ID:** R0234
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0234 decodes and executes ADDQ.L #<data>,-(An) and SUBQ.L
#<data>,-(An) — opening ADDQ's and SUBQ's own third `<ea>` mechanism,
Predecrement, mirroring EOR's own R0215 establishment pattern for this
identical mechanism exactly. Address Register Indirect (R0230-R0231)
and Postincrement (R0232-R0233) both closed entirely; this Release
begins the third mechanism.

**Predecrement is the structural MIRROR of Postincrement, but was
explicitly re-derived rather than assumed symmetric in every respect.**

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
The decremented address is computed FIRST (into a local variable, `An
- 4`), used for the read-modify-write, and committed to An only AFTER
a successful write — re-derived by direct inspection of
`handle_eor_l_dn_pd`'s own R0215 handler, not assumed by mechanical
mirror-image reasoning from Postincrement's own "increment after"
shape. This is a data-flow/instruction-semantics matter (documented in
`specs/addq_subq_pd_semantics.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0233: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own two new
opcode values (`0x50A0`, `0x51A0`). Found ZERO existing misdecode
regressions using these shapes.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
compute a decremented address FIRST, then add/subtract a 3-bit
quick-data value (1-8) to/from the 32-bit value at that NEW address,
committing the decrement to the address register only on success —
computing full N/Z/V/C/X exactly as every prior `<ea>` mechanism does.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_L_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_L_PD_MASK`/`MATCH` — public constants
- `handle_addq_l_pd`, `handle_subq_l_pd` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 25 new checks in `test_cpu_addq.c`,
  25 new checks in `test_cpu_subq.c`

### Excluded

- ADDQ.B/W, SUBQ.B/W at this mechanism — a natural "second wave" for
  a future Release, mirroring EOR's own R0215→R0216 precedent
- Every other addressing-mode mechanism (Displacement, Indexed,
  Absolute Short, Absolute Long)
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

R0232/R0233 (frozen) — Postincrement's own write-back-only-on-success
pattern, mirrored (not copied) here. R0230 (frozen) — the `<ea>` full
CCR formula, reused unchanged. R0215 (frozen) — EOR's own Predecrement
establishment pattern, mirrored here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0233's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0215 findings (`handle_eor_l_dn_pd`), consulted directly
  to confirm the decrement-before-access ordering rather than assumed

---

# 7. Outputs

- Two new table entries correctly decoding ADDQ.L/SUBQ.L
  `#<data>,-(An)`, including correct decrement-before-access ordering
  and A7 aliasing
- `tests/machine/test_cpu_addq.c` extended with 25 new checks (245
  total)
- `tests/machine/test_cpu_subq.c` extended with 25 new checks (242
  total)
- All other pre-R0234 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_L_PD / SUBQ_L_PD opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_l_pd, handle_subq_l_pd, 2 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new PD test section, updated main())
    test_cpu_subq.c   (extended: new PD test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0234
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0234 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (245 total) and `test_cpu_subq` (242
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0234 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms the operation reads/writes at the NEW
  (decremented) address, NOT the original, with the original address
  proven completely untouched via an explicit poison value;
- a dedicated test confirms a destination read failure leaves the
  address register completely un-decremented;
- a dedicated regression confirms the Postincrement shape (R0232's own
  real opcode) still decodes through its own handler and INCREMENTS
  (not decrements) its own An.

### Note: a genuine test-authoring bug caught and fixed during Gate 4

The initial draft of `test_addq_l_pd_is_deterministic_across_instances`
wrote both the opcode word AND the 32-bit operand data at the SAME
address (`0x390`), because the chosen `An` value's own decremented
address happened to coincide with the opcode fetch address - the data
write silently corrupted the just-written opcode. Caught by the first
`./build/test_cpu_addq` run; fixed by moving the data address to a
non-overlapping location. This is a genuinely new failure mode for
Predecrement specifically (Postincrement's own tests never had this
risk, since the address used for the memory operation is the SAME as
`An`'s own starting value, which test authors naturally keep distinct
from the opcode address; Predecrement's own address is `An - 4`,
easy to accidentally alias with a nearby opcode address if not
checked).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x314` and a memory cell at `0x310` holding `10`,
`ADDQ.L #3,-(A0)` writes `13` back to address `0x310` (NOT `0x314`),
then sets `A0 = 0x310`.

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
  Target Not Applicable to this Release, per Section 11) — caught and
  fixed an address-collision test-authoring bug before the first
  clean run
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
**R0235, ADDQ.B/W/SUBQ.B/W #<data>,-(An)**, the natural "second wave"
for Predecrement, mirroring EOR's own R0215→R0216 precedent (and the
mechanism where A7's own predecrement-by-2 byte-width exception first
becomes observable for ADDQ/SUBQ). The choice is made by that
Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0234_CPU_Addq_Subq_Predecrement/
    ├── R0234_CPU_Addq_Subq_Predecrement.md
    ├── specs/
    │   ├── addq_subq_pd_semantics.md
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
