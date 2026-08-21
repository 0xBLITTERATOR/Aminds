# Release R0274
## CPU Test Operand Address: TST.B/.W/.L <ea>

**Release ID:** R0274
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0274 closes the Memory `<ea>` gap TST's own R0260 comment explicitly
flagged in advance ("This Release covers Dn only; the seven Memory
`<ea>` mechanisms remain out of scope, mirroring CLR's/NOT's own
still-open Memory-`<ea>` gap this session's own status assessment
explicitly flagged"). All seven legal data-alterable addressing
forms — (An), (An)+, -(An), (d16,An), (d8,An,Xn), (xxx).W, (xxx).L —
now decode correctly for TST, all three sizes (21 handlers). This is
the thirty-fifth Release executed under the CPU Architecture Release
Optimization Protocol, and the first Release after the closure of the
five-mnemonic immediate memory-form family (R0269-R0273).

---

# 2. Architectural Rationale

Every addressing computation reused here is already independently
proven: MOVEA's own R0261 offset ladder derives all seven forms'
own MATCH values from TST's own Dn-form base (`0x4A00`/`0x4A40`/
`0x4A80`); CMPI's own R0267 memory forms already established the
"read the destination, compute flags, never store" read-only shape
this Release reuses, minus CMPI's own immediate-fetch step entirely
(TST has no second operand — there is nothing to fetch except the
destination itself, making TST's own memory forms structurally
SIMPLER than every immediate-group Release, R0267 included); TST's
own Dn-only forms (R0260) already established the CCR formula (N/Z
from the value, V/C unconditionally cleared, X untouched — the
identical simplified shape ANDI's/ORI's/EORI's own memory forms
re-proved for a non-arithmetic operation at R0271-R0273).

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants, handlers, or literal test opcodes in this range —
including confirming no collision with TAS's own still-unimplemented
opcode space (`0x4AC0`-`0x4AFF`), which reuses TST's own top byte and
opmode but repurposes the otherwise-illegal size-field value `11`;
TST's own MASK already fixes the size field within each row, so TAS's
own future opcode space is untouched regardless of whether TAS is
ever implemented.

**Re-confirmed the pre-existing regression test's own continued
correctness**: `test_tst_b_does_not_misdecode_w_l_shapes_or_memory_
destination_form` (R0260) asserts that `TST.B (A0)` — encoded with
mode field `001` (Address Register Direct, offset `+0x08` from the
Dn base) — is rejected as `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. This
Release's own AI form uses mode field `010` (Address Register
Indirect, "(An)", offset `+0x10`), a numerically and semantically
distinct encoding. The pre-existing test remains correct and requires
no modification: An-direct addressing is illegal for TST on the
original MC68000 (this project's own reference hardware target) and
stays rejected, unaffected by this Release's own new mode-`010` row.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that read a value from any legal TST memory destination and
set N/Z from it, unconditionally clearing V/C and leaving X untouched
— never writing back, with PC advancement uniform per addressing form
(no immediate operand whose width could vary by size).

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_TST_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_tst.c` extended in place — 20 new tests

### Excluded

- TST's own An-direct, PC-relative, and immediate-source forms —
  illegal for TST on the original MC68000 (added only by the 68020's
  own extended TST; out of scope per this project's own reference-
  hardware target), the same exclusion category CLR's/NOT's own R0264
  and every memory-form Release since has established for the
  equivalent modes
- TAS — a structurally distinct, still-unimplemented mnemonic that
  happens to share TST's own top byte and opmode via an otherwise-
  illegal size-field value
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0261 (frozen) — MOVEA's own offset ladder, reused verbatim. R0267
(frozen) — CMPI's own read-only memory-form shape, reused verbatim
minus the immediate-fetch step. R0260 (frozen) — TST's own Dn-only
CCR formula, reused verbatim.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of TST's own already-frozen R0260 Dn-only source
  (`handle_tst_{b,w,l}`), whose own doc comment explicitly named this
  Release's own scope as future work
- Direct inspection of CMPI's own frozen R0267 memory-form source as
  the structural basis for the read-only addressing shape, adapted to
  remove the immediate-fetch step entirely (TST has no immediate
  operand)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1) — confirming TST's own
  legal addressing-mode set on the original MC68000 (Dn plus the
  seven data-alterable memory forms; An-direct and PC-relative are
  68020-only extensions, out of this project's own scope)

---

# 7. Outputs

- 21 new table entries correctly decoding `TST.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- `tests/machine/test_cpu_tst.c` — 20 new tests, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 21 opcode constant pairs)

src/machine/
    am_cpu.c        (add 21 handlers, 21 table rows)

tests/machine/
    test_cpu_tst.c    (20 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0274 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0274 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 20 new tests in `test_cpu_tst` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_tst.c` among
  test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the tested memory location is genuinely
  byte-for-byte unchanged after execution (TST never writes back,
  even to its own destination — the same non-modification guarantee
  the Dn-only forms already established for a register destination);
- a dedicated test confirms V/C are unconditionally cleared and X is
  left untouched, same as the Dn-only forms;
- a dedicated test confirms a single fallible destination read
  correctly leaves the cpu completely unchanged on its own failure;
- a dedicated test confirms full isolation: no register and no memory
  location outside the tested width is ever touched;
- the pre-existing R0260 regression test for the still-illegal
  An-direct mode continues to pass unmodified.

### Note: thirty-fifth consecutive Release, clean on first run

All 20 new tests in `test_cpu_tst` passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_tst`'s own extended
totals, all passing. Given a memory long word at `(A0)` holding
`0x80000000` and `TST.L (A0)` executed, N is set, Z is clear, V and C
are cleared, X is untouched, `A0` itself is unchanged, `pc` advances
by exactly 2, and the memory long word itself remains byte-for-byte
`0x80000000` afterward — TST never writes back, even through a memory
destination.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_tst` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct derivation from TST's own frozen
  Dn-only source and CMPI's own frozen memory-form source, structured
  as fresh handler templates rather than a mechanical transformation
  of an existing block — since TST's own shape differs from CMPI's
  own in more than one dimension at once (no immediate fetch AND
  no write-back AND uniform-per-size PC advancement), a direct
  transformation risked compounding errors across all three
  differences simultaneously; templates parameterized cleanly by
  size and form instead, plus a proactive collision-check grep
  across both the source tree and the entire test tree, all performed
  before any code was wired into the dispatch table)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the generated handler source (DI, IX, AL)
  was read directly before wiring, applying R0267's own and every
  subsequent Release's own lesson about verifying generated output
  rather than trusting a success message alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

TST's own An-direct, PC-relative, and immediate-source forms (illegal
on the original MC68000, 68020-only extensions). TAS. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: Shift/Rotate's own
Memory `<ea>` forms, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM
(structurally distinct from CMPA, its own fixed
predecrement-both-operands shape), ANDI/ORI/EORI `#imm,SR` (now the
single largest remaining gap specifically within the immediate-
instruction family, still blocked pending real privilege-checking
machinery), or — the comprehensive status assessment's own single
highest-significance finding, still unaddressed — beginning general
exception/interrupt architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0274_CPU_Tst_Address/
    ├── R0274_CPU_Tst_Address.md
    ├── specs/
    │   ├── tst_address_semantics.md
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
