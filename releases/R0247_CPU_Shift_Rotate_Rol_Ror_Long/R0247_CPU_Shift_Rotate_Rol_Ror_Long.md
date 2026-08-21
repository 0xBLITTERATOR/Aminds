# Release R0247
## CPU Shift/Rotate: ROL.L/ROR.L #<data>,Dn (quick-immediate count)

**Release ID:** R0247
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0247 decodes and executes `ROL`/`ROR #<data>,Dn` — the third
Shift/Rotate type opened (after ASL/ASR at R0245 and LSL/LSR at
R0246), reusing the exact same quick-immediate-count, Dn-destination,
`.L`-size-only table shape with `tt = 11` (Rotate). This is the
eighth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Every CCR fact was re-derived directly from Musashi's own `rol,32,s`/
`ror,32,s` reference handlers, not assumed from the shift
instructions' own R0245/R0246 formulas despite the identical table
shape:

- **`X` is NOT touched at all by Rotate** — re-confirmed by direct
  inspection of Musashi's own `rol,32,s`/`ror,32,s` handlers, neither
  of which assigns `FLAG_X` anywhere. This is a genuine difference
  from every Shift instruction (ASL/ASR/LSL/LSR), all four of which
  set `X = C` together. The handler therefore must NOT clear
  `AM_CPU_SR_X` in its own flag-clearing mask, unlike every prior
  CCR-affecting handler in this project.
- **`V` is ALWAYS CLEAR** for both ROL and ROR (confirmed via
  Musashi's own `FLAG_V = VFLAG_CLEAR` in both handlers).
- **`C`** reuses the SAME bit-position formulas the shift instructions
  established (ROL's own `C` at the same position ASL's/LSL's own `C`
  uses; ROR's own `C` at the same position ASR's/LSR's own `C` uses),
  but this was re-confirmed independently, not assumed to transfer
  merely because the bit-position tricks looked similar in Musashi's
  own source.

Encoding `1110 ccc d ss i tt rrr` with `tt = 11` — cross-checked
against two well-known real-hardware opcode values with the quick-
count field explicitly ORed in at 1: `ROL.L #1,D0 = 0xE398`,
`ROR.L #1,D0 = 0xE298`. `MASK = 0xF1F8`, unchanged.

**R0245's own MATCH-constant lesson applied proactively again** —
both constants correctly derived as their own field=0 base from the
start (`0xE198`/`0xE098`). Zero test-authoring bugs resulted, the
third consecutive Shift/Rotate Release to apply this lesson correctly.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for this Release's own two new
opcode values. Found ZERO existing constants or handlers in this
range.

`tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` are **new files**,
matching the "new mnemonic, new file" precedent.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that rotate a
32-bit Dn register by a quick immediate count (1-8), wrapping the bits
shifted out of one end around to the other end, computing full N/Z/C
(V always clear, X never touched) per Musashi's own re-derived
formulas, with no Memory access at all.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{ROL,ROR}_L_DN_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_rol_l_dn`, `handle_ror_l_dn`
- Two new table rows in `k_opcode_table`
- Two new files, two new executables (CMakeLists.txt)
- Host-Side Automated Validation: 36 checks across 20 tests (18 ROL,
  18 ROR)

### Excluded

- `.B`/`.W` sizes — deferred to a future "second wave" Release
- The register-count form — deferred
- ROXL/ROXR (Rotate through Extend) — the most complex of the four
  Shift/Rotate types, since X participates IN the rotation itself
  (unlike here, where X is untouched) — entirely unscoped
- Every Memory `<ea>` destination form — entirely unscoped
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0245/R0246 (frozen) — ASL/ASR's/LSL/LSR's own table shape and
opcode-derivation discipline reused unchanged; every CCR formula
independently re-derived from Musashi's own reference handlers.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0246's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `rol,32,s`/`ror,32,s` reference handlers, consulted
  directly for the CCR formulas rather than assumed to mirror the
  shift instructions' own R0245/R0246 shape
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `ROL.L`/`ROR.L
  #<data>,Dn`
- `tests/machine/test_cpu_rol.c` — new file, 18 checks across 10 tests
- `tests/machine/test_cpu_ror.c` — new file, 18 checks across 10 tests
- All other pre-R0247 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 2 opcode constant pairs)

src/machine/
    am_cpu.c      (add 2 handlers, 2 table rows)

tests/machine/
    test_cpu_rol.c   (NEW FILE)
    test_cpu_ror.c   (NEW FILE)

CMakeLists.txt   (2 new executables, verify target wiring)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0247 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0247 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every check in the two new suites (18/18) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0247 test file shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms X remains EXACTLY as it was
  before, even when the SAME instruction call sets C — proving X's
  own independence, not merely its absence from the clearing mask;
- a dedicated test per mnemonic confirms X remains SET when it was
  set beforehand, even when C is clear this time — ruling out an
  implementation that accidentally clears X unconditionally;
- a dedicated test per mnemonic confirms the wrapped bit is correctly
  preserved (not lost), contrasted directly against the corresponding
  shift instruction which WOULD lose that same bit;
- dedicated non-collision regressions confirm ROL's own and ROR's own
  real opcodes each decode through their own handler, and that ASL's/
  ASR's own real opcodes (differing only in `tt`) still decode through
  THEIR OWN handlers.

### Note: zero test-authoring bugs, third consecutive application of R0245's own lesson

The MATCH-constant field-baking bug R0245 caught reactively was
avoided here for the third consecutive Shift/Rotate Release. All
checks passed on the first build/test run for both files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both new suites' own totals, all
passing. Given `D0 = 0x80000000` and `X` clear beforehand, `ROL.L
#1,D0` produces `D0 = 1` (the top bit wraps to the bottom) and sets
`C`, but `X` stays CLEAR — the same operand that would set BOTH `C`
and `X` together for ASL leaves `X` completely untouched here.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_rol`, `test_cpu_ror`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  reference handlers consulted directly; scope determined per the
  Release Optimization Protocol — third Shift/Rotate type, same table
  shape reused, CCR facts independently re-derived)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — zero
  test-authoring bugs, first clean run for both files
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`.B`/`.W` sizes. The register-count form. ROXL/ROXR (Rotate through
Extend, the most complex remaining type). Every Memory `<ea>`
destination form. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time — candidates include ROXL/ROXR
(the most complex of the four Shift/Rotate types, since X
participates IN the rotation itself), the byte/word "second wave" for
any of ASL/ASR/LSL/LSR/ROL/ROR, MULU/MULS/DIVU/DIVS, or the
immediate-to-`<ea>` forms.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0247_CPU_Shift_Rotate_Rol_Ror_Long/
    ├── R0247_CPU_Shift_Rotate_Rol_Ror_Long.md
    ├── specs/
    │   ├── rol_ror_semantics.md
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
