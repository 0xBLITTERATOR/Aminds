# Release R0251
## CPU Shift/Rotate: ROL.L/ROR.L Dx,Dy (register-count)

**Release ID:** R0251
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0251 opens `ROL.L`/`ROR.L Dx,Dy` — its OWN dedicated Release, unlike
R0250's own batched LSL/LSR treatment, because R0250's own Gate 0
already discovered ROL/ROR use a genuinely different branch
architecture from ASL/ASR/LSL/LSR's own three-way pattern. This is the
twelfth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Same `1110 ccc d ss i tt rrr` table shape with `tt = 11` (Rotate).
`MASK = 0xF1F8` unchanged. `MATCH` is each mnemonic's own quick-form
MATCH with bit 5 set: `AM_CPU_OPCODE_ROL_L_DN_R_MATCH = 0xE1B8`,
`AM_CPU_OPCODE_ROR_L_DN_R_MATCH = 0xE0B8`.

Re-derived directly from Musashi's own `rol,32,r`/`ror,32,r` reference
handlers, confirming the genuinely different architecture R0250's own
Gate 0 flagged in advance:

- **Only a TWO-way branch exists, not three.** `orig_shift == 0` is a
  true no-op (destination unchanged, `C` cleared unconditionally).
  Every other `orig_shift` value rotates the register by
  `effective_shift = orig_shift & 0x1F` - Rotate's own periodicity
  means a full multiple of 32 collapses to a value no-op without
  needing a distinct `count >= 32` collapse branch the way
  ASL/ASR/LSL/LSR all require.
- **A subtle THIRD state hides inside the "`orig_shift != 0`"
  branch**: when `orig_shift == 32` EXACTLY, `effective_shift` reduces
  to `0` too - a value no-op IDENTICAL in RESULT to the true
  `orig_shift == 0` no-op - but `C` is FRESHLY RECOMPUTED there (from
  a single bit of the ORIGINAL value: bit 0 for ROL, bit 31 for ROR),
  rather than being unconditionally cleared. Two inputs that produce
  the identical destination value can therefore produce DIFFERENT `C`
  outcomes, purely based on which branch was taken.
- **`X` is NOT TOUCHED AT ALL**, in either branch - re-confirmed by
  direct inspection of Musashi's own handlers (neither assigns
  `FLAG_X` anywhere), matching ROL's/ROR's own quick-count R0247
  finding extended to the register-count form.
- **`V` is ALWAYS CLEAR** in both branches.

Both formulas independently verified via a standalone 1152-case
numeric cross-check performed BEFORE any handler code was written,
using a reference implementation that performs a LITERAL
one-bit-at-a-time rotation `orig_shift` times (deliberately NOT
pre-reducing the count modulo 32 in the reference itself), positively
CONFIRMING the periodicity assumption the closed-form formula depends
on, rather than merely assuming it. Zero mismatches across all 64
possible `orig_shift` values, 9 representative 32-bit operand
patterns, and both directions.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0xE1B8`/`0xE0B8`. Found
ZERO existing constants or handlers in this range.

`tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` are EXTENDED IN
PLACE (not forked), matching R0249's/R0250's own extension convention.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that rotate a
32-bit Dn register by a count read from a second Dn register's own
low 6 bits, correctly implementing the genuinely different two-way
branch shape (with its own subtle `orig_shift == 32` special state)
Rotate's own periodicity requires.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{ROL,ROR}_L_DN_R_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_rol_l_dn_r`, `handle_ror_l_dn_r`
- Two new table rows in `k_opcode_table`
- `tests/machine/test_cpu_rol.c`/`test_cpu_ror.c` extended in place —
  no new executables
- Host-Side Automated Validation: 50 new checks across 22 new tests
  (25 ROL, 25 ROR)

### Excluded

- ROXL's/ROXR's own register-count form — deferred; likely introduces
  yet another distinct shape given the 33-bit rotation period (32 data
  bits plus `X`)
- `.B`/`.W` sizes for the register-count form — deferred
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

R0247 (frozen) — the quick-count Rotate form's own X-untouched
finding, reused unchanged. R0250 (frozen) — the register-count form's
own table shape and same-register/read-before-write discipline reused
unchanged; this Release's own Gate 0 finding was first surfaced there.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0250's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `rol,32,r`/`ror,32,r` reference handlers, consulted
  directly for the two-way branch and the `orig_shift == 32` special
  state
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `ROL.L`/`ROR.L Dx,Dy`
- `tests/machine/test_cpu_rol.c` — extended, 25 new checks across 11
  new tests
- `tests/machine/test_cpu_ror.c` — extended, 25 new checks across 11
  new tests
- All other pre-R0251 test files requiring zero source edits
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
    test_cpu_rol.c   (EXTENDED IN PLACE)
    test_cpu_ror.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target echo-string wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0251 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0251 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check in both extended suites (50/50) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0251 test file OTHER than
  `test_cpu_rol.c`/`test_cpu_ror.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic positively demonstrates `orig_shift ==
  0` and `orig_shift == 32` are genuinely DIFFERENT cases, using the
  IDENTICAL destination value in both, showing `C` diverges (cleared
  vs. freshly set from a single bit of the original value) despite the
  destination value being indistinguishable between the two;
- a dedicated test per mnemonic confirms `X` is never touched in
  either branch, using the same two-sided discipline ROL's/ROR's own
  R0247 quick-count tests established;
- a dedicated test per mnemonic confirms the count register's own
  value is masked to its low 6 bits AND THEN reduced modulo 32
  (`orig_shift & 0x1F`), using a count register value (100) that
  requires BOTH maskings to land on the correct effective shift;
- a dedicated test confirms `ROL.L Dn,Dn`/`ROR.L Dn,Dn` (same register
  for both roles) reads the count from the register's own original
  value before that register is overwritten with the rotation result;
- dedicated non-collision regressions confirm a quick-count-shaped
  opcode still decodes as a quick rotate, and that ROL's own and ROR's
  own real register-count opcodes each decode through their own
  handler.

### Note: zero test-authoring bugs

The genuinely new architecture in this Release (the two-way branch,
the `orig_shift == 32` special state) was fully de-risked by the
1152-case numeric cross-check performed before any handler or test
code was written. All checks passed on the first build/test run for
both extended files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both extended suites' own new
totals, all passing. Given `D0 = 0x80000000` and TWO separate
instructions - `ROL.L D1,D0` with `D1 = 0`, and `ROL.L D1,D0` with `D1
= 32` - both leave `D0` unchanged at `0x80000000`, yet the first
leaves `C` CLEAR while the second leaves `C` SET (reading bit 0 of the
original value, which is `0`... using `D0 = 1` instead makes the
divergence concrete: bit 0 of `1` is `1`, so the `orig_shift == 32`
case sets `C` while the `orig_shift == 0` case clears it, despite both
leaving `D0 = 1` unchanged).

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
  `rol,32,r`/`ror,32,r` reference handlers consulted directly,
  confirming the genuinely different architecture R0250's own Gate 0
  flagged in advance; scope determined per the Release Optimization
  Protocol — its own dedicated Release, not batched with ROXL/ROXR)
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

ROXL's/ROXR's own register-count form. `.B`/`.W` sizes for the
register-count form. Every Memory `<ea>` destination form.
Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ROXL's/ROXR's own register-count
form is the natural remaining candidate to close out the entire
register-count Shift/Rotate family (it likely introduces yet another
distinct branch shape given the 33-bit rotation period, so its own
Gate 0 should re-derive it from Musashi's own `roxl,32,r`/`roxr,32,r`
handlers fresh, not assume it matches either ASL/ASR/LSL/LSR's own
three-way shape or ROL/ROR's own two-way shape) - alongside the
byte/word "second wave" for the quick-count family, MULU/MULS/DIVU/
DIVS, Bit Manipulation's Memory `<ea>` destination forms, or the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0251_CPU_Shift_Rotate_Rol_Ror_Register/
    ├── R0251_CPU_Shift_Rotate_Rol_Ror_Register.md
    ├── specs/
    │   ├── rol_ror_register_semantics.md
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
