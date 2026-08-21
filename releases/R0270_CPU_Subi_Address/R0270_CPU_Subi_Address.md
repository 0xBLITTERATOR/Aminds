# Release R0270
## CPU Sub Immediate Address: SUBI.B/.W/.L <ea>

**Release ID:** R0270
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0270 closes SUBI's own Dn-only gap (R0266) across all seven legal
data-alterable addressing forms — (An), (An)+, -(An), (d16,An),
(d8,An,Xn), (xxx).W, (xxx).L — the same scope ADDI's own R0269 (and
before it CLR's/NOT's own R0264 and CMPI's own R0267) already proved
(21 handlers: 3 sizes × 7 forms). Like ADDI's own memory forms and
unlike CMPI's own read-only memory forms, SUBI's own memory forms
GENUINELY WRITE BACK. This Release was explicitly named as the
natural next step in R0269's own Release Document (Section 15) and is
the thirty-first Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

Every addressing computation reused here is already independently
proven, and this time by TWO prior Releases with the identical shape:
CMPI's own R0267 established the extension-word ordering (immediate
operand always fetched first, right after the opcode word, with any
addressing-mode extension word following it); SUB's own
memory-destination forms (R0059-era, e.g. `handle_sub_l_dn_dn`'s own
memory-form siblings) already established the read-modify-write idiom
for a memory destination; SUBI's own Dn-only forms (R0266) already
established the borrow/overflow CCR formula (X mirrors C, borrow via
`a < b`, overflow via `(a ^ b) & (a ^ result)` with no inversion — the
mirror image of ADDI's own addition-shaped `~(a ^ b) & (a ^ result)`
formula). This Release is a pure composition of these three
already-proven mechanisms — no new architecture was needed, the same
risk profile CMPI's own R0267 and ADDI's own R0269 already
demonstrated for their own compositions.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants, handlers, or literal test opcodes in this range.

**Not batched with ANDI/ORI/EORI's own memory forms**, despite those
three mnemonics' own Dn-only forms already existing. SUBI's own memory
forms alone (21 handlers) already match ADDI's own R0269 size — the
largest write-back memory-form Release so far — and batching three
more mnemonics on top would repeat the same over-large-Release risk
R0269's own docs/README.md already reasoned through for ADDI+SUBI.
Keeping SUBI as its own Release preserves the established
single-mechanism-per-release audit trail; ANDI/ORI/EORI's own memory
forms (a simpler bitwise CCR shape, no carry/overflow arithmetic to
re-verify) are the natural next Release.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that fetch an immediate operand, read a value from any legal
SUBI memory destination, subtract the immediate from it, write the
result back to the same address, and set N/Z/V/C with X mirroring C —
with the immediate operand always fetched before any addressing-mode
extension word.

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_SUBI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_subi.c` extended in place — 20 new tests

### Excluded

- ANDI/ORI/EORI's own memory `<ea>` destination forms — deferred to
  their own future Release
- SUBI's own An-direct, PC-relative, and immediate-source forms —
  illegal for SUBI on real hardware, same exclusion CLR's/NOT's own
  R0264, CMPI's own R0267, and ADDI's own R0269 already established
  for the equivalent modes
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
reused verbatim. R0059-R0122 (frozen) — SUB's own memory-destination
read-modify-write idiom, reused verbatim. R0266 (frozen) — SUBI's own
Dn-only CCR formula, reused verbatim. R0269 (frozen) — the immediately
preceding sibling Release whose own structure (constant derivation,
handler shape, test-file extension pattern) this Release mirrors
directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of R0269's own frozen `ADDI.B/.W/.L <ea>` source
  (header constants, all 21 handlers, table rows, extended test file)
  as the mechanical basis for this Release's own SUBI-equivalent
  derivation, cross-checked against SUBI's own already-frozen Dn-only
  handlers (`handle_subi_{b,w,l}_dn`) for the correct borrow/overflow
  formula shape
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 21 new table entries correctly decoding `SUBI.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- `tests/machine/test_cpu_subi.c` — 20 new tests, all passing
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
    test_cpu_subi.c    (20 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0270 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0270 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 20 new tests in `test_cpu_subi` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_subi.c` among
  test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms SUB's own already-established V/C boundary
  reused verbatim on a memory destination;
- a dedicated test confirms X mirrors C on a memory destination, same
  as the Dn-only forms;
- a dedicated test confirms TWO independently fallible reads (the
  immediate, then the destination) each correctly leave the cpu AND
  memory completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no memory
  location outside the destination width is ever touched.

### Note: thirty-first consecutive Release, clean on first run

All 20 new tests in `test_cpu_subi` passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_subi`'s own extended
totals, all passing. Given a memory long word at `(A0)` holding `10`
and `SUBI.L #5,(A0)` executed, the memory location becomes `5` and
`A0` itself is unchanged. Given that same memory location holding
`0x7FFFFFFF` and `SUBI.L #-1,(A0)` executed instead (subtracting -1,
i.e. adding 1 in twos-complement terms), the location becomes
`0x80000000`, V is set and C is set (borrow) — the identical boundary
`handle_sub_l_dn_dn`'s own spec already established for a register
destination, now reached through a memory destination instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_subi` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct derivation from R0269's own
  frozen ADDI memory-form source, mechanically transformed to SUBI's
  own subtraction shape and cross-checked against SUBI's own Dn-only
  handlers for the correct borrow/overflow formula, plus a proactive
  collision-check grep across both the source tree and the entire
  test tree, all performed before any code was wired into the
  dispatch table)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the transformed handler source (AI, AW,
  AL) was read directly before wiring, applying R0267's own and
  R0269's own lesson about verifying generated/transformed output
  rather than trusting the transformation script alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ANDI/ORI/EORI's own memory `<ea>` forms. SUBI's own An-direct,
PC-relative, and immediate-source forms (illegal on real hardware).
CMPM. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: ANDI/ORI/EORI's own
memory `<ea>` forms (the natural next step — a simpler bitwise CCR
shape than ADDI's/SUBI's own X-mirrors-C formula, no carry/overflow
arithmetic to re-verify), Shift/Rotate's own Memory `<ea>` forms,
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, TST's own still-open Memory
`<ea>` forms, or — the comprehensive status assessment's own single
highest-significance finding, still unaddressed — beginning general
exception/interrupt architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0270_CPU_Subi_Address/
    ├── R0270_CPU_Subi_Address.md
    ├── specs/
    │   ├── subi_address_semantics.md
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
