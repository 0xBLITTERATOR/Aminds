# Release R0272
## CPU Or Immediate Address: ORI.B/.W/.L <ea>

**Release ID:** R0272
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0272 closes ORI's own Dn-only gap (R0266) across all seven legal
data-alterable addressing forms — (An), (An)+, -(An), (d16,An),
(d8,An,Xn), (xxx).W, (xxx).L — the same scope ADDI's own R0269,
SUBI's own R0270, and ANDI's own R0271 already proved (21 handlers:
3 sizes × 7 forms). Like ANDI's own memory forms, ORI's own memory
forms GENUINELY WRITE BACK with the simplified bitwise CCR shape: N/Z
from the result, V/C unconditionally cleared, X untouched. This is
the thirty-third Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

Every addressing computation reused here is already independently
proven, by three immediately preceding sibling Releases with the
identical shape: CMPI's own R0267 established the extension-word
ordering; OR's own memory-destination forms established the
read-modify-write idiom; ORI's own Dn-only forms (R0266) already
established the CCR formula (N/Z from the result, V/C unconditionally
cleared, X untouched — the identical simplified shape ANDI's own
memory forms already re-proved for a bitwise operation at R0271).
This Release is a pure composition of these three already-proven
mechanisms.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants or handlers in this range — ORI's own `0x00xx`
top-byte range is otherwise entirely unoccupied except by ORI's own
already-frozen Dn-only and CCR forms. Two grep hits in unrelated test
files (`test_cpu_ext.c`, `test_cpu_swap.c`) turned out to be plain
data-value literals (`0x0078`) in comments, not opcode collisions —
confirmed harmless by the zero-regression full `verify` run, the same
resolution method R0266's own `0x0000` ambiguity used. Also confirmed
the new AW/AL-mode constants (`0x0038`/`0x0039`) do not collide with
ORI's own already-frozen `#imm,CCR` form (R0268, `0x003C`, register
field `100` at the same mode `111`) — the identical check pattern
ANDI's own R0271 performed for its own CCR form.

**Not batched with EORI's own memory forms**, despite EORI's own
Dn-only forms already existing and sharing this Release's own
addressing surface and identical CCR shape, modulo the bitwise
operator. ORI's own 21 handlers already match the established ceiling
for a single write-back memory-form Release (ADDI's own R0269, SUBI's
own R0270, ANDI's own R0271). Keeping ORI solo preserves the
established single-mechanism-per-release audit trail; EORI's own
memory forms are the natural next Release, closing the entire
five-mnemonic immediate memory-form effort.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that fetch an immediate operand, read a value from any legal
ORI memory destination, OR the immediate into it, write the result
back to the same address, and set N/Z with V/C unconditionally cleared
and X untouched — with the immediate operand always fetched before
any addressing-mode extension word.

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_ORI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_ori.c` extended in place — 19 new tests

### Excluded

- EORI's own memory `<ea>` destination form — deferred to its own
  future Release, the last of the five immediate mnemonics' memory
  forms
- ORI's own An-direct, PC-relative, and immediate-source forms —
  illegal for ORI on real hardware, same exclusion CLR's/NOT's own
  R0264, CMPI's own R0267, and ADDI's/SUBI's/ANDI's own
  R0269/R0270/R0271 already established for the equivalent modes
- ORI's own memory-destination `<ea>,SR` form — still blocked pending
  real privilege-checking machinery, same deferral R0268's own
  `#imm,CCR` Release already recorded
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
reused verbatim. R0059-R0122 (frozen) — OR's own memory-destination
read-modify-write idiom, reused verbatim. R0266 (frozen) — ORI's own
Dn-only CCR formula, reused verbatim. R0271 (frozen) — ANDI's own
immediately preceding sibling Release, whose own structure (constant
derivation, handler shape, test-file extension pattern, and the
simplified-CCR transformation approach) this Release mirrors directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Direct inspection of ANDI's own frozen `ANDI.B/.W/.L <ea>` source
  (R0271) as the mechanical basis for this Release's own
  ORI-equivalent derivation (swap `&` for `|`), cross-checked against
  ORI's own already-frozen Dn-only handlers (`handle_ori_{b,w,l}_dn`)
  for the correct CCR formula
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 21 new table entries correctly decoding `ORI.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- `tests/machine/test_cpu_ori.c` — 19 new tests, all passing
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
    test_cpu_ori.c    (19 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0272 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0272 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 19 new tests in `test_cpu_ori` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_ori.c` among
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

### Note: thirty-third consecutive Release, clean on first run

All 19 new tests in `test_cpu_ori` passed on the first build/test
run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_ori`'s own extended
totals, all passing. Given a memory long word at `(A0)` holding
`0xFF00FF00` and `ORI.L #$0F0F0F0F,(A0)` executed, the memory location
becomes `0xFF0FFF0F` and `A0` itself is unchanged. Executing the same
instruction with V and C both pre-set leaves both cleared afterward,
and X is left exactly as it started — the identical "V/C
unconditionally cleared, X untouched" shape `handle_ori_l_dn`'s own
spec already established for a register destination, now reached
through a memory destination instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_ori` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct derivation from ANDI's own frozen
  memory-form source (R0271), mechanically transformed to ORI's own
  bitwise shape (`&` → `|`), cross-checked against ORI's own Dn-only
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
  directly before wiring, applying R0267's/R0269's/R0270's/R0271's
  own lesson about verifying generated/transformed output rather than
  trusting the transformation script alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

EORI's own memory `<ea>` forms. ORI's own An-direct, PC-relative, and
immediate-source forms (illegal on real hardware). ORI's own
`<ea>,SR` form. CMPM. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: **EORI's own memory
`<ea>` forms** (the natural next step — a near-identical, low-risk
sibling of this Release with `^` instead of `|`, closing the entire
five-mnemonic immediate memory-form effort ADDI/SUBI/ANDI/ORI/EORI
first opened at R0269), Shift/Rotate's own Memory `<ea>` forms,
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, TST's own still-open Memory
`<ea>` forms, or — the comprehensive status assessment's own single
highest-significance finding, still unaddressed — beginning general
exception/interrupt architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0272_CPU_Ori_Address/
    ├── R0272_CPU_Ori_Address.md
    ├── specs/
    │   ├── ori_address_semantics.md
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
