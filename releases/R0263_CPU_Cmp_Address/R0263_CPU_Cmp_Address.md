# Release R0263
## CPU Compare Address: CMPA.W/.L <ea>,An

**Release ID:** R0263
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0263 opens one new mnemonic — `CMPA.W/.L <ea>,An` — the sibling
R0262's own Release Document explicitly deferred: ADDA/SUBA set NO CCR
flags, but CMPA DOES (like ordinary CMP), a genuinely different
derivation that R0262 deliberately did not conflate with its own
no-flags batch. This is the twenty-fourth Release executed under the
CPU Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

CMPA lives under CMP's own already-frozen top nibble (`0xB`),
distinguished from CMP's own Dn-destination opmodes (`000`/`001`/`010`)
and from CMPM's own fixed predecrement-both-operands shape (opmode
`001`, ea-mode forced to `001`, not yet implemented in this codebase)
by opmode field (bits 8-6) = `011` (word) or `111` (long) — the SAME
two opmode values ADDA/SUBA already proved collision-free against
their own families in R0262. A Gate 0 research subagent independently
confirmed both against Musashi's own `m68k_op_cmpa` variants before any
code was written.

**CCR: CMPA DOES set flags** — genuinely different from ADDA's/SUBA's
own no-flags-at-all shape. Confirmed via Musashi's own `cmpa,16/32,.,.`
handlers, which compute `res = dst - src` and set N/Z/V/C through the
SAME 32-bit SUB flag formulas `handle_cmp_l_dn_dn` (R0015) already
uses — reused verbatim here, not re-derived from scratch. X is
explicitly NOT touched, matching every CMP handler's own established
convention.

**Genuinely new confirmation this Release had to make**: for the WORD
form, Musashi computes flags at FULL 32-BIT width using the
sign-extended 16-bit source against the COMPLETE 32-bit An value
(`NFLAG_32`/`VFLAG_SUB_32`/`CFLAG_SUB_32` even in the `,16,` variant) —
CMPA.W does NOT compute flags at 16-bit width the way CMP.W Dn,Dn does
at its own operand width. This is the one true "new question" this
Release answers: no prior Release (MOVEA, ADDA, SUBA) ever combined a
partial-width source with a full-width flag computation in the same
handler. A dedicated test (`test_cmpa_w_flags_computed_at_full_32_bit_
width_not_16_bit`) constructs an operand pair where a plausible-but-
wrong 16-bit-only implementation would produce different N/C values
than the correct 32-bit computation, so this claim is proven, not
merely asserted.

**Sign-extension / no-writeback**: the word form sign-extends ONLY the
SOURCE operand (identical to ADDA's/SUBA's own shape, confirmed via
Musashi's own `MAKE_INT_16(src)` inside the subtraction expression),
but unlike ADDA/SUBA, the computed difference is NEVER stored — An
itself is left completely unmodified, the same "compute for flags
only" discipline `handle_cmp_l_dn_dn` already established. CMPA is
therefore the union of ADDA's own operand-fetch machinery (all twelve
source addressing forms, reused verbatim from R0262) with CMP's own
flag-computation machinery (reused verbatim from R0015) — no new fetch
logic and no new flag formula, only recombination.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for all twenty-four of this
Release's own new MATCH values. Found ZERO existing constants or
handlers in this range.

**Regression scope was WIDER than Gate 0 anticipated.** Gate 0
research flagged CMPM as the only adjacency risk worth naming, and
correctly predicted `test_cpu_cmp.c` would carry pre-existing
CMPA-shaped regression tests (12 found, all asserting rejection).
What Gate 0 did NOT surface — discovered only when the first `verify`
run after implementation still failed after `test_cpu_cmp.c` was
fixed — is that `test_cpu_eor.c` ALSO carries 22 such tests, one per
EOR.B/W/L destination addressing form, each proactively re-confirming
CMPA's own exclusion at that specific `<ea>` shape (a discipline EOR's
own release history applied far more thoroughly than CMP's own did,
likely because EOR's role-reversal mechanism (R0017) made its own
authors more cautious about adjacent-mnemonic collisions). All 34
tests across both files were updated, not deleted, mirroring the
precedent R0261/R0262 established.

---

# 3. Engineering Goal

Extend the opcode dispatch table with twenty-four handlers (1 mnemonic
× 2 sizes × 12 source addressing forms) that read a source operand via
any legal CMP addressing mode and compute `An - source` (sign-extended
at `.W`) purely to derive N/Z/V/C — never writing the result back to
An.

---

# 4. Scope

### Included

- 24 new `AM_CPU_OPCODE_CMPA_{W,L}_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,
  PCIX,IMM}_MASK`/`MATCH` constant pairs
- 24 new private handlers
- 24 new table rows in `k_opcode_table`
- New `tests/machine/test_cpu_cmpa.c` — 91 checks across 36 tests
- New `test_cpu_cmpa` CMake executable, wired into the `verify` target
- 12 pre-existing regression tests in `tests/machine/test_cpu_cmp.c`
  updated (not deleted)
- 22 pre-existing regression tests in `tests/machine/test_cpu_eor.c`
  updated (not deleted)

### Excluded

- CMPA.B — does not exist on real hardware (address registers cannot
  hold a byte)
- CMPM — a structurally distinct mnemonic (fixed predecrement-both
  shape) still unscoped; ruled out here only as a non-collision
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0262 (frozen) — ADDA's/SUBA's own proof that the twelve-source-form
addressing-fetch machinery is safe to reuse verbatim for a compare
rather than an accumulate. R0015 (frozen) — CMP's own flag formula,
reused verbatim. R0261 (frozen) — the precedent for updating (not
deleting) legacy not-yet-implemented regression tests once their own
premise becomes false.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0262's own Release Document, explicitly deferring CMPA as the
  natural next candidate
- A Gate 0 research subagent's own recommendation, independently
  re-verified by direct bit-level derivation of all 24 MASK/MATCH
  pairs, a collision-check grep, and direct Musashi cross-check
  (including the genuinely new full-32-bit-width word-form flag
  question) before any code was written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `m68k_op_cmpa` reference handlers, consulted directly
  for the CCR, sign-extension, and full-width-flag findings

---

# 7. Outputs

- 24 new table entries correctly decoding `CMPA.W/.L <ea>,An` across
  all twelve legal source addressing forms
- New `tests/machine/test_cpu_cmpa.c` — 91 checks across 36 tests
- `tests/machine/test_cpu_cmp.c` — 12 tests updated in place
- `tests/machine/test_cpu_eor.c` — 22 tests updated in place
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 24 opcode constant pairs)

src/machine/
    am_cpu.c        (add 24 handlers, 24 table rows)

tests/machine/
    test_cpu_cmpa.c    (NEW FILE)
    test_cpu_cmp.c     (12 tests UPDATED IN PLACE)
    test_cpu_eor.c     (22 tests UPDATED IN PLACE)

CMakeLists.txt   (one new test executable, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0263 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0263 is considered complete when:

- `aminds_machine` and all test executables (including the new one)
  build successfully under the same warnings-as-errors configuration
  established in R0001;
- all 91 new checks in `test_cpu_cmpa` pass;
- all 24 updated checks in `test_cpu_cmp` and all 44 updated checks in
  `test_cpu_eor` pass, confirming CMPA's own real effect where a
  rejection was previously, correctly, asserted;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` shows changes ONLY to the new test file and the
  two updated test files among test files;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms CMPA sets N/Z/V/C from the computed
  difference, reusing CMP's own boundary values;
- a dedicated test confirms An is NEVER written back, even for an
  operand pair whose difference is nonzero;
- a dedicated test confirms the word form's flags are computed at
  FULL 32-BIT width, not at 16-bit width, using an operand pair where
  the two computations would disagree;
- a dedicated test confirms the same-register source/destination
  `(An)+` case reads the POST-adjusted value as the comparison base,
  matching the same evaluation order R0262's own ADDA established;
- a dedicated test confirms A7 aliasing resolves correctly for BOTH
  source-An and destination-An roles, in both privilege modes.

### Note: twenty-fourth consecutive Release, clean on first run

All 91 checks in `test_cpu_cmpa` passed on the first build/test run.
Three test-authoring slips were caught and fixed BEFORE that first run
(hand-computed flag expectations in three tests, discovered while
manually re-deriving each expected flag value against the handler's
own formula rather than trusting an initial guess) — none were handler
defects.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_cmpa`'s own new totals,
plus `test_cpu_cmp`'s/`test_cpu_eor`'s own updated totals, all
passing. Given `A1 = 0x00020000` and `D3 = 0x00000001`, `CMPA.W D3,A1`
leaves `A1` completely unchanged and sets N=0, C=0 (the full 32-bit
computation), positively demonstrating that a naive 16-bit-only
computation using A1's own low word alone — which would have wrongly
produced N=1, C=1 — is NOT what this codebase does.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmpa`, `test_cpu_cmp`,
  and `test_cpu_eor` (see Section 9) and the full regression suite,
  plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  derivation of all 24 MASK/MATCH pairs, a proactive collision-check
  grep, and direct Musashi cross-check for the CCR shape,
  sign-extension formula, and the genuinely new full-32-bit-width
  word-form flag question, all performed before any code was written)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — three own
  test-authoring flag-computation slips caught and fixed BEFORE the
  first run, plus 34 pre-existing regression tests correctly
  identified and updated across two files (a wider scope than Gate 0's
  own prediction)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

CMPA.B (does not exist on real hardware). CMPM (a structurally
distinct, still-unscoped mnemonic). Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates: CLR's/NOT's own
memory-operand forms (closing their own long-standing Dn-only gap),
the immediate-to-`<ea>` family (ADDI/SUBI/CMPI/ANDI/ORI/EORI, plus
ANDI/ORI/EORI to CCR/SR), Shift/Rotate's own Memory `<ea>` forms,
MULU/MULS/DIVU/DIVS, ABCD/SBCD/NBCD, CMPM, or beginning general
exception/interrupt architecture (currently ≈2% complete, the
comprehensive status assessment's own single highest-significance
finding).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0263_CPU_Cmp_Address/
    ├── R0263_CPU_Cmp_Address.md
    ├── specs/
    │   ├── cmpa_semantics.md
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
