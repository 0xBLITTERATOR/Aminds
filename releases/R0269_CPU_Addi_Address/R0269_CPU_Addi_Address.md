# Release R0269
## CPU Add Immediate Address: ADDI.B/.W/.L <ea>

**Release ID:** R0269
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0269 closes ADDI's own Dn-only gap (R0266) across all seven legal
data-alterable addressing forms — (An), (An)+, -(An), (d16,An),
(d8,An,Xn), (xxx).W, (xxx).L — the same scope CLR's/NOT's own R0264
and CMPI's own R0267 already proved (21 handlers: 3 sizes × 7 forms).
Unlike CMPI's own read-only memory forms, ADDI's own memory forms
GENUINELY WRITE BACK — this is the first Release to combine CMPI's
own proven extension-word ordering with a true read-modify-write. This
is the thirtieth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

Every addressing computation reused here is already independently
proven: CMPI's own R0267 established the extension-word ordering
(immediate operand always fetched first, right after the opcode word,
with any addressing-mode extension word following it); ADD's own
memory-destination forms (R0059-era, e.g. `handle_add_l_dn_ai`)
already established the read-modify-write idiom for a memory
destination; ADDI's own Dn-only forms (R0266) already established the
X-mirrors-C CCR formula. This Release is a pure composition of these
three already-proven mechanisms — no new architecture was needed, the
same risk profile CMPI's own R0267 already demonstrated for its own
combination of two mechanisms.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants, handlers, or literal test opcodes in this range.

**Deliberately scoped to ADDI alone, not batched with SUBI**, despite
SUBI's own Dn-only forms already existing and being structurally
identical modulo the operator. The full five-mnemonic memory-form
effort (105 handlers total) was flagged by the milestone tracking file
as needing to be split, since it would be far larger than any prior
Release (the previous largest was CLR's/NOT's own 42 handlers). ADDI's
own memory forms alone (21 handlers) are already the largest
WRITE-BACK memory-form Release attempted so far — CMPI's own 21
handlers were read-only, a strictly simpler failure surface (no write
path, no in-place memory mutation to reason about). Keeping ADDI as
its own Release preserves a clean single-mechanism-per-release audit
trail; SUBI's own near-identical memory forms are the natural next
Release.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that fetch an immediate operand, read a value from any legal
ADDI memory destination, add the immediate to it, write the result
back to the same address, and set N/Z/V/C with X mirroring C — with
the immediate operand always fetched before any addressing-mode
extension word.

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_ADDI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_addi.c` extended in place — 20 new tests

### Excluded

- SUBI/ANDI/ORI/EORI's own memory `<ea>` destination forms — deferred
  to their own future Releases
- ADDI's own An-direct, PC-relative, and immediate-source forms —
  illegal for ADDI on real hardware, same exclusion CLR's/NOT's own
  R0264 and CMPI's own R0267 already established for the equivalent
  modes
- CMPM — a structurally distinct, still-unscoped mnemonic
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0267 (frozen) — CMPI's own proof of the extension-word ordering,
reused verbatim. R0059-R0122 (frozen) — ADD's own memory-destination
read-modify-write idiom, reused verbatim. R0266 (frozen) — ADDI's own
Dn-only CCR formula, reused verbatim.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A Gate 0 research subagent's own recommendation, deriving all 21
  MASK/MATCH pairs, confirming the read-modify-write mechanics
  compose safely from already-proven pieces, and recommending against
  batching with SUBI, before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 21 new table entries correctly decoding `ADDI.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- `tests/machine/test_cpu_addi.c` — 20 new tests, all passing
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
    test_cpu_addi.c    (20 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0269 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0269 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 20 new tests in `test_cpu_addi` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_addi.c` among
  test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms ADD's own already-established V/C
  boundary reused verbatim on a memory destination;
- a dedicated test confirms X mirrors C on a memory destination, same
  as the Dn-only forms;
- a dedicated test confirms TWO independently fallible reads (the
  immediate, then the destination) each correctly leave the cpu AND
  memory completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no
  memory location outside the destination width is ever touched.

### Note: thirtieth consecutive Release, clean on first run

All 20 new tests in `test_cpu_addi` passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_addi`'s own extended
totals, all passing. Given a memory long word at `(A0)` holding `10`
and `ADDI.L #5,(A0)` executed, the memory location becomes `15` and
`A0` itself is unchanged. Given that same memory location holding
`0x7FFFFFFF` and `ADDI.L #1,(A0)` executed instead, the location
becomes `0x80000000`, V is set and C is clear — the identical
boundary `handle_add_l_dn_dn`'s own spec already established for a
register destination, now reached through a memory destination
instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_addi` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation, deriving all 21 MASK/MATCH pairs, confirming the
  read-modify-write mechanics compose safely from already-proven
  pieces, and recommending against batching with SUBI, before any
  code was written, plus a proactive collision-check grep across both
  the source tree and the entire test tree)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, the
  generated handler source was read directly for a representative
  sample (AI, PI, AW, AL, DI forms) before wiring, applying R0267's
  own lesson about verifying generator output rather than trusting a
  success message alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

SUBI/ANDI/ORI/EORI's own memory `<ea>` forms. ADDI's own An-direct,
PC-relative, and immediate-source forms (illegal on real hardware).
CMPM. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: SUBI's own memory
`<ea>` forms (the natural next step — a near-identical, low-risk
sibling of this Release), ANDI/ORI/EORI's own memory `<ea>` forms
(bitwise, simpler CCR shape than ADDI's/SUBI's own X-mirrors-C
formula), Shift/Rotate's own Memory `<ea>` forms, MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD, CMPM, TST's own still-open Memory `<ea>` forms, or —
the comprehensive status assessment's own single highest-significance
finding — beginning general exception/interrupt architecture
(currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0269_CPU_Addi_Address/
    ├── R0269_CPU_Addi_Address.md
    ├── specs/
    │   ├── addi_address_semantics.md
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
