# Release R0236
## CPU Arithmetic: ADDQ.L #<data>,(d16,An), SUBQ.L #<data>,(d16,An)

**Release ID:** R0236
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0236 decodes and executes ADDQ.L #<data>,(d16,An) and SUBQ.L
#<data>,(d16,An) — opening ADDQ's and SUBQ's own fourth `<ea>`
mechanism, Displacement, mirroring EOR's own R0217 establishment
pattern for this identical mechanism exactly. Address Register
Indirect (R0230-R0231), Postincrement (R0232-R0233), and Predecrement
(R0234-R0235) all closed entirely; this Release begins the fourth
mechanism.

**Displacement is the FIRST ADDQ/SUBQ `<ea>` mechanism with an
extension word** — a genuinely new structural shape, not a variation
on any prior mechanism's own two-fallible-operation, no-extension-word
form.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
The effective address is computed from a 16-bit sign-extended
displacement extension word added to the base address register's own
value — re-derived by direct inspection of `handle_eor_l_dn_di`'s own
R0217 handler, not assumed by analogy to any prior ADDQ/SUBQ
mechanism, since none of them read an extension word at all. This is a
data-flow/instruction-semantics matter (documented in
`specs/addq_subq_di_semantics.md`), not an architectural-boundary
change per Manifest §7.5. **No new ADR is introduced.**

**A proactive cross-file check performed BEFORE writing any code**,
continuing the discipline established at R0229-R0235: `grep`'d both
`test_cpu_addq.c` and `test_cpu_subq.c` for this Release's own two new
opcode values (`0x50A8`, `0x51A8`). Found ZERO existing misdecode
regressions using these shapes.

`tests/machine/test_cpu_addq.c` and `tests/machine/test_cpu_subq.c`
are **extended in place**, not forked.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly
read a 16-bit displacement extension word, sign-extend it, add it to
the base address register's own current value to compute the
effective address, then add/subtract a 3-bit quick-data value (1-8)
to/from the 32-bit value at that effective address — computing full
N/Z/V/C/X exactly as every prior `<ea>` mechanism does, with NO
auto-modify of the address register at all.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_ADDQ_L_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_L_DI_MASK`/`MATCH` — public constants
- `handle_addq_l_di`, `handle_subq_l_di` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: 22 new checks in `test_cpu_addq.c`,
  22 new checks in `test_cpu_subq.c`

### Excluded

- ADDQ.B/W, SUBQ.B/W at this mechanism — a natural "second wave" for
  a future Release, mirroring EOR's own R0217→R0218 precedent
- Every other addressing-mode mechanism (Indexed, Absolute Short,
  Absolute Long)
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

R0234/R0235 (frozen) — Predecrement's own closure, the third
mechanism to close before Displacement opens. R0230 (frozen) — the
`<ea>` full CCR formula, reused unchanged. R0217 (frozen) — EOR's own
Displacement establishment pattern, mirrored here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0235's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- EOR's own R0217 findings (`handle_eor_l_dn_di`), consulted directly
  to confirm the extension-word-read-then-effective-address-compute
  ordering rather than assumed

---

# 7. Outputs

- Two new table entries correctly decoding ADDQ.L/SUBQ.L
  `#<data>,(d16,An)`, including correct sign-extension of the
  displacement and the absence of any auto-modify
- `tests/machine/test_cpu_addq.c` extended with 22 new checks (285
  total)
- `tests/machine/test_cpu_subq.c` extended with 22 new checks (282
  total)
- All other pre-R0236 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add ADDQ_L_DI / SUBQ_L_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_addq_l_di, handle_subq_l_di, 2 table rows)

tests/machine/
    test_cpu_addq.c   (extended: new DI test section, updated main())
    test_cpu_subq.c   (extended: new DI test section, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `CMakeLists.txt`, and every other pre-R0236
test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0236 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in `test_cpu_addq` (285 total) and `test_cpu_subq` (282
  total) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0236 test file EXCEPT
  `test_cpu_addq.c` and `test_cpu_subq.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c`, and `CMakeLists.txt` is empty;
- a dedicated test confirms a NEGATIVE displacement is correctly
  sign-extended and subtracts from the base address, not merely
  proving the positive-displacement case;
- a dedicated test confirms the address register itself is completely
  unchanged after execution — Displacement has no auto-modify at all;
- a dedicated test confirms an extension-word read failure leaves
  `cpu` completely unchanged, with `pc` NOT advanced at all;
- a dedicated regression confirms the Predecrement shape (R0234's own
  real opcode) still decodes through its own handler and DECREMENTS
  its own An, proving the PD handler (not the new no-auto-modify DI
  one) actually ran.

### Note: no test-authoring bugs this Release

Every test address was pre-planned into strictly separated ranges
(opcode+extension-word: `0x000-0x0A0`, data: `0x100+`) BEFORE any test
was written, continuing R0235's own proactively-applied discipline
(itself descended from R0234's own reactively-discovered
address-collision bug). All checks passed on the first build/test run
for both files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both suites' new totals, all
passing. Given `A0 = 0x100` and a memory cell at `0x108` holding `10`,
`ADDQ.L #3,(8,A0)` writes `13` back to address `0x108`, leaves `A0`
unchanged at `0x100`, and advances `pc` by exactly 4 (the opcode word
plus the one 16-bit displacement extension word).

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
**R0237, ADDQ.B/W/SUBQ.B/W #<data>,(d16,An)**, the natural "second
wave" for Displacement, mirroring EOR's own R0217→R0218 precedent. The
choice is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0236_CPU_Addq_Subq_Displacement/
    ├── R0236_CPU_Addq_Subq_Displacement.md
    ├── specs/
    │   ├── addq_subq_di_semantics.md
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
