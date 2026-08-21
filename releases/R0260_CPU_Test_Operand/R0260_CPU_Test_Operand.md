# Release R0260
## CPU Test Operand: TST.B/.W/.L Dn

**Release ID:** R0260
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0260 opens a new mnemonic — `TST.B/.W/.L Dn` — the first Release
following this session's own comprehensive, read-only status
assessment of the entire CPU implementation against the full
Motorola MC68000 specification (conducted immediately after R0259's
own freeze, independently of release count, LOC, or roadmap
narrative). That assessment's own single highest-value finding for
this Release's own scoping purposes: TST and MOVEA are both among the
highest-frequency real-world 68000 opcodes and were both entirely
unimplemented. TST is chosen first — a self-contained, genuinely new
opcode line with zero coupling to any already-frozen family's own
addressing-mode grid — over MOVEA, which would require reasoning
about interaction with the already-frozen MOVE opcode surface's own
211 existing constants. This is the twenty-first Release executed
under the CPU Architecture Release Optimization Protocol.

---

# 2. Architectural Rationale

TST reads its own destination and sets N/Z from the tested value,
unconditionally clearing V/C; X is unaffected. It never writes back —
the FIRST single-operand mnemonic in this codebase's own history
where that is true (CLR sets its own destination to zero; NOT
complements it; TST modifies nothing).

**Encoding**: `0100 1010 ss mmm rrr` (top byte `0x4A`), the SAME
size-field position (`ss`, bits 7-6: `00`=byte, `01`=word, `10`=long)
CLR's/NOT's own R0006/R0104 constants already established, and the
SAME arithmetic (`+0x40` per size step from the byte base). `MASK =
0xFFF8` — the tightest-wildcard shape CLR's/NOT's own R0006 constants
already established, only the register field wildcarded, mode field
forced to `000` (Dn direct) for this Release's own Dn-only scope.

**Scoped to all three sizes at once**, unlike CLR's/NOT's own
two-release B/W-then-L split (R0006 then R0104): TST's own CCR effect
is width-independent in exactly the same way CLR's own is (a
sign-extended tested value is still correctly signed at any width,
using the two-sided partial-width idiom already established at
MOVE.B/W R0009 and ADD.B/W R0013) — there is no genuinely new
per-size derivation the way NOT's own byte/word forms needed (NOT
computes a fresh bitwise result per width; TST computes nothing at
all, only reads), so splitting this Release by size would not reduce
risk the way it did for CLR's/NOT's own original split.

**Size field `11` is reserved for TAS**, a structurally adjacent but
entirely separate, still-unimplemented mnemonic occupying the SAME
`0x4Axx` top byte at a different size-field value. Confirmed via
direct bit construction that TST's own three MATCH values, and TAS's
own eventual fourth, can never collide, since the size field is a
disjoint 2-bit space and `11` is excluded entirely from this
Release's own scope.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0x4A00`/`0x4A40`/`0x4A80`.
Found ZERO existing constants or handlers in this range.

New mnemonic, new file: `tests/machine/test_cpu_tst.c`, plus a new
`test_cpu_tst` CMake executable.

---

# 3. Engineering Goal

Extend the opcode dispatch table with three handlers that read a
Dn-direct byte/word/long-width slice of a data register and set the
CCR's own N/Z flags from it, without modifying the register itself.

---

# 4. Scope

### Included

- 3 new `AM_CPU_OPCODE_TST_{B,W,L}_MASK`/`MATCH` constant pairs
- 3 new private handlers
- 3 new table rows in `k_opcode_table`
- New `tests/machine/test_cpu_tst.c` — 63 checks across 28 tests
- New `test_cpu_tst` CMake executable, wired into the `verify` target

### Excluded

- TST's own seven Memory `<ea>` destination mechanisms (mirrors
  CLR's/NOT's own still-open Memory-`<ea>` gap this session's own
  status assessment explicitly flagged)
- MOVEA — deferred to its own future Release, per this Release's own
  Section 2 rationale
- TAS — occupies the same `0x4Axx` top byte at size field `11`, out
  of scope entirely for this Release
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0006/R0104 (frozen) — CLR's/NOT's own established size-field
arithmetic and `MASK = 0xFFF8` shape for a Dn-only single-operand
opcode line, reused verbatim for TST's own new opcode line. R0009/
R0013 (frozen) — the two-sided partial-width idiom, reused for TST's
own sign-extended N-flag computation at `.B`/`.W`.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- This session's own comprehensive, read-only status assessment of
  the entire CPU implementation against the full MC68000
  specification, conducted immediately prior to this Release
- A Gate 0 research subagent's own recommendation, independently
  re-verified by direct bit-level decomposition of the derived
  constants and a direct collision-check grep before any code was
  written
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- 3 new table entries correctly decoding `TST.B/.W/.L Dn`
- New `tests/machine/test_cpu_tst.c` — 63 checks across 28 tests
- All other pre-R0260 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 3 opcode constant pairs)

src/machine/
    am_cpu.c      (add 3 handlers, 3 table rows)

tests/machine/
    test_cpu_tst.c   (NEW FILE)

CMakeLists.txt   (new test_cpu_tst executable, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0260 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0260 is considered complete when:

- `aminds_machine` and all test executables (including the new
  `test_cpu_tst`) build successfully under the same
  warnings-as-errors configuration established in R0001;
- all 63 new checks pass;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0260 test file shows zero changes
  (only the new `test_cpu_tst.c` is added);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per size confirms the destination register is
  COMPLETELY unmodified (TST's own defining characteristic relative
  to every other single-operand mnemonic in this codebase);
- a dedicated test per size confirms only the tested width's own bits
  are examined, even when the register's own untested bits would
  produce a different N/Z outcome if incorrectly included;
- a dedicated test confirms the memory-destination form (mode field
  != 0) is correctly rejected as not-yet-implemented, not misdecoded
  as the Dn-direct form.

### Note: twenty-first consecutive Release with zero test-authoring bugs

All 63 new checks passed on the first build/test run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_tst`'s own new total, all
passing. Given `D1 = 0xFFFF0000` (low word zero, upper bits nonzero),
`TST.W D1` sets `Z` and leaves `D1` completely unchanged — the low
word alone is examined, and no write of any kind occurs.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_tst` (see Section 9)
  and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (a background research subagent's own
  recommendation independently re-verified via direct bit-level
  decomposition of the derived constants against CLR's/NOT's own
  established pattern; proactive collision search performed; found
  zero collisions; scope determined per the Release Optimization
  Protocol, informed by this session's own comprehensive status
  assessment)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

TST's own Memory `<ea>` destination forms. MOVEA. TAS. Odd-address
checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Candidates, per this session's
own comprehensive status assessment: **MOVEA** (the other
highest-frequency-opcode finding, now that TST's own landing
re-confirms the "self-contained new opcode line" pattern is safe),
CLR's/NOT's own memory-operand forms (closing their own long-standing
Dn-only gap), the immediate-to-`<ea>` family (ADDI/SUBI/CMPI/ANDI/
ORI/EORI), address-register arithmetic (ADDA/SUBA/CMPA), MULU/MULS/
DIVU/DIVS, ABCD/SBCD/NBCD, or beginning general exception/interrupt
architecture (currently ≈2% complete, the assessment's own
single highest-significance finding).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0260_CPU_Test_Operand/
    ├── R0260_CPU_Test_Operand.md
    ├── specs/
    │   ├── tst_semantics.md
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
