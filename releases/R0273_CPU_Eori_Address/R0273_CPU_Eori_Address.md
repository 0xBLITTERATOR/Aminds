# Release R0273
## CPU Eor Immediate Address: EORI.B/.W/.L <ea>

**Release ID:** R0273
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0273 closes EORI's own Dn-only gap (R0266) across all seven legal
data-alterable addressing forms — (An), (An)+, -(An), (d16,An),
(d8,An,Xn), (xxx).W, (xxx).L — the same scope ADDI's, SUBI's, ANDI's,
and ORI's own R0269-R0272 already proved (21 handlers: 3 sizes × 7
forms). **This Release closes the entire five-mnemonic immediate
memory-form effort** that opened at R0269: ADDI, SUBI, ANDI, ORI, and
now EORI all have full addressing-mode parity between their own
Dn-only and memory-destination forms. This is the thirty-fourth
Release executed under the CPU Architecture Release Optimization
Protocol.

---

# 2. Architectural Rationale

Every addressing computation reused here is already independently
proven, by four immediately preceding sibling Releases with the
identical shape: CMPI's own R0267 established the extension-word
ordering; EOR's own memory-destination forms established the
read-modify-write idiom; EORI's own Dn-only forms (R0266) already
established the CCR formula (N/Z from the result, V/C unconditionally
cleared, X untouched — the identical simplified shape ANDI's and
ORI's own memory forms already re-proved for a bitwise operation at
R0271/R0272). This Release is a pure composition of these three
already-proven mechanisms.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants, handlers, or literal test opcodes in this range.
Also confirmed the new AW/AL-mode constants (`0x0A38`/`0x0A39`) do not
collide with EORI's own already-frozen `#imm,CCR` form (R0268,
`0x0A3C`, register field `100` at the same mode `111`) — the identical
check pattern ANDI's and ORI's own R0271/R0272 each performed for
their own CCR forms.

**No batching decision was needed** — EORI is the last of the five
mnemonics in this family, so there is no remaining sibling to weigh
against. This Release's own 21 handlers match the established ceiling
for a single write-back memory-form Release (ADDI's own R0269, SUBI's
own R0270, ANDI's own R0271, ORI's own R0272), keeping the
single-mechanism-per-release audit trail intact through the entire
five-Release family.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that fetch an immediate operand, read a value from any legal
EORI memory destination, XOR the immediate into it, write the result
back to the same address, and set N/Z with V/C unconditionally cleared
and X untouched — with the immediate operand always fetched before
any addressing-mode extension word.

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_EORI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_eori.c` extended in place — 19 new tests

### Excluded

- EORI's own An-direct, PC-relative, and immediate-source forms —
  illegal for EORI on real hardware, same exclusion CLR's/NOT's own
  R0264, CMPI's own R0267, and ADDI's/SUBI's/ANDI's/ORI's own
  R0269-R0272 already established for the equivalent modes
- EORI's own memory-destination `<ea>,SR` form — this mnemonic has no
  such form on real hardware in the first place (only ANDI, ORI, and
  EORI's own register-direct-to-SR forms exist for EORI, all still
  blocked pending real privilege-checking machinery, same deferral
  R0268's own `#imm,CCR` Release already recorded)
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
reused verbatim. R0059-R0122 (frozen) — EOR's own memory-destination
read-modify-write idiom, reused verbatim. R0266 (frozen) — EORI's own
Dn-only CCR formula, reused verbatim. R0272 (frozen) — ORI's own
immediately preceding sibling Release, whose own structure (constant
derivation, handler shape, test-file extension pattern) this Release
mirrors directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of ORI's own frozen `ORI.B/.W/.L <ea>` source
  (R0272) as the mechanical basis for this Release's own
  EORI-equivalent derivation (swap `|` for `^`), cross-checked against
  EORI's own already-frozen Dn-only handlers (`handle_eori_{b,w,l}_dn`)
  for the correct CCR formula
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 21 new table entries correctly decoding `EORI.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- `tests/machine/test_cpu_eori.c` — 19 new tests, all passing
- A passing static check confirming no dynamic allocation was
  introduced
- The entire five-mnemonic (ADDI/SUBI/ANDI/ORI/EORI) immediate
  memory-form effort now closed

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 21 opcode constant pairs)

src/machine/
    am_cpu.c        (add 21 handlers, 21 table rows)

tests/machine/
    test_cpu_eori.c    (19 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0273 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0273 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 19 new tests in `test_cpu_eori` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_eori.c` among
  test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms V/C are unconditionally cleared on a
  memory destination, same as the Dn-only forms;
- a dedicated test confirms X is left untouched on a memory
  destination, same as the Dn-only forms;
- a dedicated test confirms TWO independently fallible reads (the
  immediate, then the destination) each correctly leave the cpu AND
  memory completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no
  memory location outside the destination width is ever touched.

### Note: thirty-fourth consecutive Release, clean on first run

All 19 new tests in `test_cpu_eori` passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_eori`'s own extended
totals, all passing. Given a memory long word at `(A0)` holding
`0xFF00FF00` and `EORI.L #$0F0F0F0F,(A0)` executed, the memory
location becomes `0xF00FF00F` and `A0` itself is unchanged. Executing
the same instruction with V and C both pre-set leaves both cleared
afterward, and X is left exactly as it started — the identical "V/C
unconditionally cleared, X untouched" shape `handle_eori_l_dn`'s own
spec already established for a register destination, now reached
through a memory destination instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_eori` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct derivation from ORI's own frozen
  memory-form source (R0272), mechanically transformed to EORI's own
  bitwise shape (`|` → `^`), cross-checked against EORI's own Dn-only
  handlers for the correct CCR formula, plus a proactive
  collision-check grep across both the source tree and the entire
  test tree, all performed before any code was wired into the
  dispatch table)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the transformed handler source was read
  directly before wiring, applying R0267's through R0272's own
  lesson about verifying generated/transformed output rather than
  trusting the transformation script alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

EORI's own An-direct, PC-relative, and immediate-source forms
(illegal on real hardware). Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With the entire five-mnemonic
immediate memory-form effort now closed, candidates: Shift/Rotate's
own Memory `<ea>` forms, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM
(structurally distinct from CMPA, its own fixed
predecrement-both-operands shape), TST's own still-open Memory `<ea>`
forms, or — the comprehensive status assessment's own single
highest-significance finding, still unaddressed after five
consecutive Releases in the immediate memory-form family — beginning
general exception/interrupt architecture (currently ≈2% complete:
only a bare reset-vector read exists; no general exception dispatch,
no stack-frame push, no privilege checking, no TRAP/TRAPV/CHK/RTE/
STOP; the Manifest's own Sec 20.2 explicitly names exception handling
as a required accuracy dimension, not a stretch goal — and real
privilege checking is a DIRECT PREREQUISITE for ANDI's/ORI's/EORI's
own still-deferred SR forms, now the largest remaining gap in the
immediate-instruction family specifically).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0273_CPU_Eori_Address/
    ├── R0273_CPU_Eori_Address.md
    ├── specs/
    │   ├── eori_address_semantics.md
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
