# Release R0271
## CPU And Immediate Address: ANDI.B/.W/.L <ea>

**Release ID:** R0271
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0271 closes ANDI's own Dn-only gap (R0266) across all seven legal
data-alterable addressing forms — (An), (An)+, -(An), (d16,An),
(d8,An,Xn), (xxx).W, (xxx).L — the same scope ADDI's own R0269 and
SUBI's own R0270 already proved (21 handlers: 3 sizes × 7 forms).
Like ADDI's and SUBI's own memory forms, ANDI's own memory forms
GENUINELY WRITE BACK. Unlike ADDI's/SUBI's own arithmetic CCR
formula, ANDI's own CCR effect is strictly simpler — a pure bitwise
operation has no carry/overflow arithmetic at all: N/Z from the
result, V/C unconditionally cleared, X untouched. This is the
thirty-second Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

Every addressing computation reused here is already independently
proven, by two immediately preceding sibling Releases with the
identical shape: CMPI's own R0267 established the extension-word
ordering; ADD's/SUB's own memory-destination forms established the
read-modify-write idiom, now reused for AND's own bitwise combine;
ANDI's own Dn-only forms (R0266) already established the CCR formula
(N/Z from the result, V/C unconditionally cleared, X untouched — the
same simple shape AND.L Dn,Dn already established even earlier, at
R0016). This Release is a pure composition of these three
already-proven mechanisms.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants, handlers, or literal test opcodes in this range.
In particular, confirmed the seven new AW/AL-mode constants
(`0x0238`/`0x0239`, etc.) do not collide with ANDI's own already-frozen
`#imm,CCR` form (R0268, `0x023C`) — the CCR form occupies register
field `100` at mode `111`, a distinct slot from AW's `000` and AL's
`001`.

**Not batched with ORI/EORI's own memory forms**, despite those two
mnemonics' own Dn-only forms already existing and sharing this
Release's own addressing surface modulo the bitwise operator. ANDI's
own 21 handlers already match ADDI's own R0269 and SUBI's own R0270
size — the established ceiling for a single write-back memory-form
Release — and batching two more mnemonics on top (63 handlers total)
would repeat the exact over-large-Release risk R0269's own
docs/README.md first reasoned through when it declined to batch ADDI
with SUBI. Keeping ANDI solo preserves the established
single-mechanism-per-release audit trail; ORI's and EORI's own memory
forms (identical shape, `|`/`^` instead of `&`) are the natural next
two Releases.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that fetch an immediate operand, read a value from any legal
ANDI memory destination, AND the immediate into it, write the result
back to the same address, and set N/Z with V/C unconditionally
cleared and X untouched — with the immediate operand always fetched
before any addressing-mode extension word.

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_ANDI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_andi.c` extended in place — 19 new tests

### Excluded

- ORI/EORI's own memory `<ea>` destination forms — deferred to their
  own future Releases
- ANDI's own An-direct, PC-relative, and immediate-source forms —
  illegal for ANDI on real hardware, same exclusion CLR's/NOT's own
  R0264, CMPI's own R0267, and ADDI's/SUBI's own R0269/R0270 already
  established for the equivalent modes
- ANDI's own memory-destination `<ea>,SR` form — still blocked pending
  real privilege-checking machinery, same deferral R0268's own
  `#imm,CCR` Release already recorded for the register-direct SR form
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
reused verbatim. R0059-R0122 (frozen) — AND's own memory-destination
read-modify-write idiom, reused verbatim. R0266 (frozen) — ANDI's own
Dn-only CCR formula, reused verbatim. R0269/R0270 (frozen) — the two
immediately preceding sibling Releases whose own structure (constant
derivation, handler shape, test-file extension pattern) this Release
mirrors directly, adapted to a bitwise rather than arithmetic
operation.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of R0269's own frozen `ADDI.B/.W/.L <ea>` source
  as the mechanical basis for this Release's own ANDI-equivalent
  derivation, cross-checked against ANDI's own already-frozen Dn-only
  handlers (`handle_andi_{b,w,l}_dn`) for the correct simplified CCR
  formula (no carry/overflow computation at all)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 21 new table entries correctly decoding `ANDI.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- `tests/machine/test_cpu_andi.c` — 19 new tests, all passing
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
    test_cpu_andi.c    (19 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0271 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0271 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 19 new tests in `test_cpu_andi` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_andi.c` among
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

### Note: thirty-second consecutive Release, clean on first run

All 19 new tests in `test_cpu_andi` passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_andi`'s own extended
totals, all passing. Given a memory long word at `(A0)` holding
`0xFF00FF00` and `ANDI.L #$0F0F0F0F,(A0)` executed, the memory
location becomes `0x0F000F00` and `A0` itself is unchanged. Executing
the same instruction with V and C both pre-set leaves both cleared
afterward, and X is left exactly as it started — the identical
"V/C unconditionally cleared, X untouched" shape
`handle_andi_l_dn`'s own spec already established for a register
destination, now reached through a memory destination instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_andi` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct derivation from R0269's own
  frozen ADDI memory-form source, mechanically transformed to ANDI's
  own bitwise shape — dropping carry/overflow computation entirely —
  and cross-checked against ANDI's own Dn-only handlers for the
  correct simplified CCR formula, plus a proactive collision-check
  grep across both the source tree and the entire test tree, all
  performed before any code was wired into the dispatch table)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the transformed handler source was read
  directly before wiring, applying R0267's own and R0269's own lesson
  about verifying generated/transformed output rather than trusting
  the transformation script alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ORI/EORI's own memory `<ea>` forms. ANDI's own An-direct,
PC-relative, and immediate-source forms (illegal on real hardware).
ANDI's own `<ea>,SR` form. CMPM. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: ORI's own memory
`<ea>` forms (the natural next step — a near-identical, low-risk
sibling of this Release with `|` instead of `&`), EORI's own memory
`<ea>` forms (same shape again, with `^`), Shift/Rotate's own Memory
`<ea>` forms, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, TST's own
still-open Memory `<ea>` forms, or — the comprehensive status
assessment's own single highest-significance finding, still
unaddressed — beginning general exception/interrupt architecture
(currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0271_CPU_Andi_Address/
    ├── R0271_CPU_Andi_Address.md
    ├── specs/
    │   ├── andi_address_semantics.md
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
