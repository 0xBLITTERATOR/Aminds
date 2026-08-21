# Release R0267
## CPU Compare Immediate Address: CMPI.B/.W/.L <ea>

**Release ID:** R0267
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0267 closes CMPI's own Dn-only gap (R0265) across all seven legal
data-alterable addressing forms — (An), (An)+, -(An), (d16,An),
(d8,An,Xn), (xxx).W, (xxx).L — the same scope CLR's/NOT's own R0264
already proved for a two-mnemonic batch, applied here to CMPI alone
(21 handlers: 3 sizes × 7 forms). This is the twenty-eighth Release
executed under the CPU Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

Every addressing computation reused here (register-indirect, post/
pre-increment/decrement, displacement, indexed, absolute) is already
independently proven by ADDA's/CMPA's own memory-form handlers
(R0262/R0263) and by CLR's/NOT's own R0264 precedent for the exact
same seven-form scope. CMPI's own flag formula is unchanged from its
Dn-only forms (R0265), itself reused verbatim from ordinary CMP
(R0015). No new addressing mechanism and no new CCR formula were
needed.

**The one genuinely new question this Release answers: extension-word
ORDERING when an instruction carries BOTH an immediate operand AND an
addressing-mode extension word.** No prior handler in this codebase's
own history needed both at once — CMPI's own Dn-only forms (R0265)
need an immediate but no ea extension word (Dn has none); every
existing memory-form handler (ADDA, CMPA, CLR, NOT) needs an ea
extension word but no immediate. Resolved by direct derivation from
the Motorola opcode format: the IMMEDIATE OPERAND always occupies the
extension word(s) immediately following the opcode word (one word for
`.B`/`.W`, two words for `.L`), and any ADDRESSING-MODE extension word
(displacement, brief extension word, or absolute address) follows
AFTER the immediate. This was proven, not merely asserted: a dedicated
test (`test_cmpi_l_di_extension_word_ordering`) constructs operand
values where a swapped ordering would produce an OBSERVABLY DIFFERENT
result (comparing against the wrong memory address with the wrong
immediate value, landing on still-zero memory and mismatching) —
giving an unambiguous pass/fail signal rather than a value that could
coincidentally match either possible ordering.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-one of this
Release's own new MATCH values, AND the entire test tree. Found ZERO
existing constants, handlers, or literal test opcodes in this range.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-one handlers (3 sizes ×
7 forms) that fetch an immediate operand, read a value from any legal
CMPI memory destination, compute `<ea> - immediate` for CCR flags, and
never write the destination back — with the immediate operand always
fetched before any addressing-mode extension word.

---

# 4. Scope

### Included

- 21 new `AM_CPU_OPCODE_CMPI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs
- 21 new private handlers
- 21 new table rows in `k_opcode_table`
- New `tests/machine/test_cpu_cmpi.c` — 61 checks across 20 tests
- New `test_cpu_cmpi` CMake executable, wired into the `verify` target

### Excluded

- CMPI's own An-direct, PC-relative, and immediate-source forms —
  illegal for CMPI on real hardware, same exclusion CLR's/NOT's own
  R0264 already established for the equivalent modes
- ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` destination forms —
  deferred to a future Release (these DO write back, a different
  concern from CMPI's own read-only shape)
- ANDI/ORI/EORI to CCR/SR — a smaller, self-contained mechanism,
  deferred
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

R0265 (frozen) — CMPI's own Dn-only forms and flag formula, reused
verbatim. R0262/R0263 (frozen) — ADDA's/CMPA's own memory-form
addressing computation, reused verbatim. R0264 (frozen) — CLR's/NOT's
own precedent for the exact seven-form scope and its own mode-offset
ladder derivation.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A Gate 0 research subagent's own recommendation, comparing this
  candidate against ANDI/ORI/EORI-to-CCR/SR and correcting an initial
  handler-count estimate (21, not ~12) before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 21 new table entries correctly decoding `CMPI.B/.W/.L <ea>` across
  all seven legal data-alterable destination forms
- New `tests/machine/test_cpu_cmpi.c` — 61 checks across 20 tests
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
    test_cpu_cmpi.c    (NEW FILE)

CMakeLists.txt   (one new test executable, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0267 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0267 is considered complete when:

- `aminds_machine` and all test executables (including the new one)
  build successfully under the same warnings-as-errors configuration
  established in R0001;
- all 61 new checks in `test_cpu_cmpi` pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to the new test file among
  test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms the destination value is never written
  back, even for an operand pair whose difference is nonzero;
- a dedicated test proves the extension-word ordering (immediate
  before ea extension word) with operand values that would produce a
  different, wrong result under a swapped ordering;
- a dedicated test confirms two independently fallible reads (the
  immediate, then the destination) each correctly leave the cpu
  completely unchanged on their own failure.

### Note: twenty-eighth consecutive Release, clean on first run

All 61 checks in `test_cpu_cmpi` passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_cmpi`'s own new totals,
all passing. Given `A0 = 0x300`, memory at `0x310` holding `5`, and
`CMPI.L #5,(16,A0)` executed, `Z` is set and `A0`/memory are
completely unchanged — and the SAME operand layout with a swapped
extension-word ordering would instead compare against memory at
`0x305` (still zero) using immediate `0x10`, producing a mismatched,
Z-clear result, positively demonstrating the correct real-hardware
ordering is what this codebase implements.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmpi` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation, comparing this candidate against ANDI/ORI/EORI-to-
  CCR/SR and correcting an initial handler-count estimate before any
  code was written, plus a proactive collision-check grep across both
  the source tree and the entire test tree)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — clean on
  first run, zero pre-existing regression-test updates required, one
  own generator-script ordering bug caught and fixed BEFORE any test
  was run (see `docs/README.md`)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CMPI's own An-direct, PC-relative, and immediate-source forms
(illegal on real hardware). ADDI/SUBI/ANDI/ORI/EORI's own memory
`<ea>` forms. ANDI/ORI/EORI to CCR/SR. CMPM. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: ADDI/SUBI/ANDI/ORI/
EORI's own memory `<ea>` forms (a larger, CLR/NOT-style gap-closing
effort — likely worth splitting across more than one Release given
its own combined size), ANDI/ORI/EORI to CCR (the SR forms remain
blocked pending real privilege-checking machinery, which does not yet
exist anywhere in this codebase), Shift/Rotate's own Memory `<ea>`
forms, MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, TST's own still-open
Memory `<ea>` forms, or — the comprehensive status assessment's own
single highest-significance finding — beginning general exception/
interrupt architecture (currently ≈2% complete), which real privilege
checking and the SR forms of ANDI/ORI/EORI both depend on.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0267_CPU_Cmpi_Address/
    ├── R0267_CPU_Cmpi_Address.md
    ├── specs/
    │   ├── cmpi_address_semantics.md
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
