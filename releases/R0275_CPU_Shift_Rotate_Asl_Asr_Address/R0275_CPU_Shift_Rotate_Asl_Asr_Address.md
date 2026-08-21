# Release R0275
## CPU Shift/Rotate Address: ASL/ASR.W <ea>

**Release ID:** R0275
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0275 opens the Shift/Rotate family's own Memory `<ea>` gap — the
first Release in this family with a fallible Memory operand, every
prior Shift/Rotate Release (R0245-R0259) having explicitly documented
"No fallible Memory operation" for its own Dn-destination forms.
ASL.W and ASR.W now decode correctly across all seven legal
data-alterable memory forms (14 handlers: 2 mnemonics × 7 forms). This
is the thirty-sixth Release executed under the CPU Architecture
Release Optimization Protocol.

---

# 2. Architectural Rationale

Unlike every other memory-form Release in this codebase's own history
(CLR/NOT R0264, CMPI R0267, ADDI/SUBI/ANDI/ORI/EORI R0269-R0273, TST
R0274), the Shift/Rotate memory form is **not** an offset-ladder
extension of an already-implemented Dn-only opcode base — it is a
genuinely different opcode sub-format, repurposing the register
form's own 2-bit size field (normally `00`/`01`/`10` for B/W/L) to
the otherwise-illegal value `11` as the memory-form marker, with the
shift/rotate type field relocated from bits 4-3 (register form) to
bits 10-9 (memory form). Because of this structural difference, a
dedicated Gate 0 research pass was performed BEFORE any code was
written, cross-checking the bit-level derivation against Musashi's
own opcode-info table (approved secondary source only, per Manifest
Sec 4.3.1) rather than deriving the encoding purely from the register
form's own already-established bit layout.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all fourteen of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants or handlers in this range. Gate 0 research also
confirmed the entire `1110`-prefixed top nibble is dedicated
exclusively to Shift/Rotate on the plain MC68000 (this project's own
reference hardware target) — no adjacency hazard with any other
mnemonic exists anywhere in this range.

**Handlers generated from fresh per-form templates, not transformed
from a sibling's own source**: every memory-form Release since R0269
was derived by mechanically transforming an immediately preceding
sibling's own frozen source. ASL/ASR's own memory forms have no such
sibling to transform from — this Release combines the extension-word
ordering (already proven since CMPI's own R0267) with a genuine
read-modify-write (already proven since ADD's own R0059-era memory
forms) and Shift/Rotate's own compute step (already proven since
ASL's/ASR's own Dn-only forms, R0245) for the FIRST time. Explicit
Python templates, parameterized only by addressing form and mnemonic,
kept the composition of these three already-proven pieces visible and
independently verifiable.

**Deliberately scoped to ASL/ASR alone**, mirroring the exact pairing
R0245's own Dn-form precedent already established for these two
mnemonics (same `tt`=`00` "arithmetic" type family). LSL/LSR, ROL/ROR,
and ROXL/ROXR's own memory forms are each their own future Release,
consistent with the single-mechanism-per-release audit trail every
prior memory-form family has maintained — and, since the read-
modify-write mechanism is now proven, each remaining pair can be
derived by transforming this Release's own frozen source, the same
way SUBI/ANDI/ORI/EORI's own memory forms were each derived from
ADDI's own R0269 precedent.

---

# 3. Engineering Goal

Extend the opcode dispatch table with fourteen handlers (2 mnemonics
× 7 forms) that read a 16-bit value from any legal ASL/ASR memory
destination, shift it left/right by exactly 1, write the result back
to the same address, and set N/Z/V/C with X mirroring C (ASL) or C
alone with V always clear (ASR) — with PC advancement uniform across
form (no count field or immediate operand whose width could vary).

---

# 4. Scope

### Included

- 14 new `AM_CPU_OPCODE_{ASL,ASR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 14 new private handlers
- 14 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` each extended
  in place — 14 new tests each (28 total)

### Excluded

- LSL/LSR, ROL/ROR, ROXL/ROXR's own memory `<ea>` forms — each
  deferred to its own future Release
- ASL/ASR's own `.B`/`.L` memory forms — illegal on real hardware,
  the memory form is word-only by definition (no size field exists;
  the size-field bit position is repurposed as the memory-form
  marker itself)
- ASL/ASR's own Dn-direct, An-direct, PC-relative, and immediate-
  source memory forms — illegal shift/rotate targets, the same
  exclusion category every prior memory-form Release has established
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0261 (frozen) — MOVEA's own offset ladder, reused verbatim. R0059-
R0122 (frozen) — the memory-destination read-modify-write idiom,
reused verbatim. R0267 (frozen) — CMPI's own extension-word ordering,
reused verbatim. R0245 (frozen) — ASL's/ASR's own Dn-only CCR
formulas, re-derived for the fixed `data=1`, 16-bit-width special
case.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A dedicated Gate 0 research subagent's own bit-level derivation of
  the memory-form opcode encoding, cross-checked against Musashi's
  own opcode-info table, performed BEFORE any code was written
  (unlike every other memory-form Release, which derived MATCH values
  directly from an already-implemented Dn-only base via the
  already-proven offset ladder)
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 14 new table entries correctly decoding `ASL.W <ea>` and
  `ASR.W <ea>` across all seven legal data-alterable destination forms
- `tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` — 14 new tests
  each, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 14 opcode constant pairs)

src/machine/
    am_cpu.c        (add 14 handlers, 14 table rows)

tests/machine/
    test_cpu_asl.c    (14 new tests, EXTENDED IN PLACE)
    test_cpu_asr.c    (14 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0275 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0275 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 28 new tests (14 per file) pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to `test_cpu_asl.c` and
  `test_cpu_asr.c` among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms ASL's own V/C-can-both-be-set boundary
  and V-clear-when-sign-stable boundary reused verbatim on a memory
  destination;
- a dedicated test confirms ASR's own V-always-clear finding and
  sign-extension behavior reused verbatim on a memory destination;
- a dedicated test confirms a single fallible destination read AND a
  single fallible destination write each correctly leave the cpu (and,
  for the read, memory) completely unchanged on their own failure;
- a dedicated test confirms full isolation: no register and no
  memory location outside the destination width is ever touched;
- a dedicated test confirms the adjacent direction bit (ASL vs. ASR)
  never collides.

### Note: thirty-sixth consecutive Release, clean on first run

All 28 new tests passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_asl`'s and
`test_cpu_asr`'s own extended totals, all passing. Given a memory
word at `(A0)` holding `5` and `ASL.W (A0)` executed, the memory
location becomes `10`, `A0` itself is unchanged, and `pc` advances by
exactly 2. Given that same memory location holding `0x8000` and
`ASR.W (A0)` executed instead, the location becomes `0xC000`
(sign-extended), N is set, and V is always clear — the identical
formulas `handle_asr_w_dn`'s own spec already established for a
register destination, now reached through a memory destination
instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_asl` and `test_cpu_asr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a dedicated background research subagent
  derived the exact bit-level opcode encoding — direction bit, type
  field position, memory-form marker, addressing-mode field, legal
  mode set, CCR formulas, and adjacency-hazard check — before any
  code was written, since this Release introduces a genuinely
  different opcode sub-format rather than an offset-ladder extension;
  cross-checked against Musashi's own opcode-info table as an
  approved secondary source; plus a proactive collision-check grep
  across both the source tree and the entire test tree)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, a
  representative sample of the generated handler source (AI, DI, AL,
  both mnemonics) was read directly before wiring, applying R0267's
  own and every subsequent Release's own lesson about verifying
  generated output rather than trusting a success message alone
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

LSL/LSR, ROL/ROR, ROXL/ROXR's own memory `<ea>` forms. ASL's/ASR's
own `.B`/`.L`, Dn-direct, An-direct, PC-relative, and immediate-source
memory forms (illegal on real hardware, or structurally nonexistent
for the memory form). Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: **LSL/LSR's own
memory `<ea>` forms** (the natural next step — a near-identical,
low-risk sibling of this Release, transformable from ASL's/ASR's own
frozen source with V unconditionally cleared instead of computed),
ROL/ROR's own memory forms (X untouched, only C newly set), ROXL/
ROXR's own memory forms (X consumed as an input to the rotate, the
most structurally distinct of the remaining three pairs), MULU/MULS/
DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, ANDI/ORI/EORI `#imm,SR` (still
blocked pending real privilege-checking machinery), or — the
comprehensive status assessment's own single highest-significance
finding, still unaddressed — beginning general exception/interrupt
architecture (currently ≈2% complete).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0275_CPU_Shift_Rotate_Asl_Asr_Address/
    ├── R0275_CPU_Shift_Rotate_Asl_Asr_Address.md
    ├── specs/
    │   ├── asl_asr_address_semantics.md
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
