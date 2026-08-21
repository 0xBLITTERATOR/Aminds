# Release R0268
## CPU Immediate CCR: ANDI/ORI/EORI #imm,CCR

**Release ID:** R0268
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0268 is a small, self-contained Release closing part of the
long-deferred "ANDI/ORI/EORI to CCR/SR" gap: `ANDI #imm,CCR`,
`ORI #imm,CCR`, `EORI #imm,CCR` — three handlers, no size variants,
batched together per the Release Optimization Protocol's own "batch
aggressively on a proven pattern" clause, since all three are
structurally identical, differing only in their own bitwise operator.
The SR forms remain deliberately excluded (see Section 2). This is the
twenty-ninth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

Each mnemonic's own already-established top byte (ORI=`0x00`,
ANDI=`0x02`, EORI=`0x0A`, R0266) combines with the FIXED low byte
`0x3C` (mode `111`, reg `100` — CCR is a special fixed destination,
not addressed via a general `<ea>`). No size field exists: CCR is
always an 8-bit operand carried in a 16-bit immediate extension word,
the upper byte of which is ignored. `MASK=0xFFFF` for all three —
register-field-free, matching the precedent already established for
CLR's/NOT's own AW/AL forms and CMPI's own AW/AL forms (R0264/R0267).

**Architecturally different from ANDI's/ORI's/EORI's own Dn-only
forms (R0266): the result BECOMES the new CCR directly.** There is NO
"compute N/Z from a result, clear V/C unconditionally" step at all.
Confirmed against the Motorola manual: the immediate byte is
bitwise-combined with the CCR's own current low byte using the
mnemonic's own operator, and that combined byte IS the new CCR,
covering all five condition bits (X, N, Z, V, C) directly — not
derived from any other operation's own flag formula. Only the LOW
byte of `cpu->sr` may ever change; the upper byte (Trace, Supervisor,
IPL) is preserved exactly, since this codebase's own `am_cpu_t.sr` is
a single `uint16_t` combining the system byte and the CCR low byte,
with no separate CCR field — the same two-sided partial-width idiom
ADD.B/W Dn,Dn (R0013) and ANDI's/ORI's/EORI's own R0266 Dn-only
handlers already established, applied here to `cpu->sr` instead of
`cpu->d[reg]`.

**A dedicated test per mnemonic proves this distinction, not just
asserts it**: each constructs a CCR/immediate combination where the
correct "whole byte replaced by the bitwise combination" formula and
a plausible-but-wrong "compute the combination but then unconditionally
clear V/C anyway" formula (mistakenly carried over from the Dn-only
forms) would produce OBSERVABLY DIFFERENT results.

**ANDI/ORI/EORI to SR are deliberately EXCLUDED**: this codebase has
ZERO privilege-checking/trap-on-privilege-violation machinery anywhere
(confirmed via grep before scoping this Release). Implementing the SR
forms now would mean either silently skipping privilege enforcement
(an accuracy gap the Manifest's own Sec 4.2/20.2 priorities argue
against) or building throwaway privilege-check logic ahead of the real
exception architecture work. Both are deferred together.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree AND the entire test tree for
all three of this Release's own new MATCH values. Found ZERO existing
constants, handlers, or literal test opcodes in this range.

---

# 3. Engineering Goal

Extend the opcode dispatch table with three handlers that fetch an
8-bit immediate operand and combine it with the low byte of the
status register using each mnemonic's own bitwise operator, with the
combined result becoming the new CCR directly and the system byte
left untouched.

---

# 4. Scope

### Included

- 3 new `AM_CPU_OPCODE_{ORI,ANDI,EORI}_B_CCR_MASK`/`MATCH` constant
  pairs
- 3 new private handlers
- 3 new table rows in `k_opcode_table`
- `tests/machine/test_cpu_ori.c`/`test_cpu_andi.c`/`test_cpu_eori.c`
  extended in place — 7 new tests each, 21 total

### Excluded

- ANDI/ORI/EORI to SR — blocked pending real privilege-checking
  machinery, which does not yet exist anywhere in this codebase
- ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` destination forms —
  deferred to a future Release
- CMPI's own already-closed scope — unaffected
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

R0266 (frozen) — ANDI's/ORI's/EORI's own top-byte values and
immediate-fetch idiom, reused verbatim. R0264/R0267 (frozen) — the
`MASK=0xFFFF` register-field-free precedent for CLR's/NOT's own AW/AL
forms and CMPI's own AW/AL forms, applied here.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A Gate 0 research subagent's own recommendation, confirming the
  encoding, the CCR-manipulation semantics, and the absence of any
  privilege-checking machinery before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 3 new table entries correctly decoding `ANDI/ORI/EORI #imm,CCR`
- 21 new tests across three extended files, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 3 opcode constant pairs)

src/machine/
    am_cpu.c        (add 3 handlers, 3 table rows)

tests/machine/
    test_cpu_ori.c     (7 new tests, EXTENDED IN PLACE)
    test_cpu_andi.c    (7 new tests, EXTENDED IN PLACE)
    test_cpu_eori.c    (7 new tests, EXTENDED IN PLACE)

CMakeLists.txt   (verify target COMMENT/echo wording updated only)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0268 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0268 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 21 new tests across the three extended files pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to the three extended test
  files among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic proves the result-becomes-CCR-directly
  formula, using values where a wrong "clear V/C unconditionally"
  formula (mistakenly carried over from the Dn-only forms) would
  produce an observably different result;
- a dedicated test per mnemonic confirms the system byte (Trace,
  Supervisor, IPL) is always preserved;
- a dedicated test per mnemonic confirms it never misdecodes as its
  own structurally adjacent immediate-group-to-CCR neighbor.

### Note: twenty-ninth consecutive Release, clean on first run

All 21 new tests across all three extended files passed on the first
build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus all three extended suites' own new
totals, all passing. Given `CCR = 0x11` (X, C set) and
`ORI #2,CCR` executed, the CCR becomes `0x13` (X, V, C set) — the
bitwise OR result directly, not a value with V/C forcibly cleared
afterward, which is what a naive reuse of the Dn-only forms' own
formula would have produced instead.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_ori`, `test_cpu_andi`,
  `test_cpu_eori` (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation, confirming the encoding, the CCR-manipulation
  semantics, and the absence of any privilege-checking machinery
  before any code was written, plus a proactive collision-check grep
  across both the source tree and the entire test tree)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

ANDI/ORI/EORI to SR (blocked pending real privilege-checking
machinery). ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` forms. CMPM.
Odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: ADDI/SUBI/ANDI/ORI/
EORI's own memory `<ea>` destination forms (a larger, CLR/NOT-style
gap-closing effort, likely worth splitting across more than one
Release), Shift/Rotate's own Memory `<ea>` forms, MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD, CMPM, TST's own still-open Memory `<ea>` forms, or —
the comprehensive status assessment's own single highest-significance
finding — beginning general exception/interrupt architecture
(currently ≈2% complete), which is also the direct prerequisite for
ANDI's/ORI's/EORI's own now-twice-deferred SR forms.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0268_CPU_Immediate_Ccr/
    ├── R0268_CPU_Immediate_Ccr.md
    ├── specs/
    │   ├── immediate_ccr_semantics.md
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
