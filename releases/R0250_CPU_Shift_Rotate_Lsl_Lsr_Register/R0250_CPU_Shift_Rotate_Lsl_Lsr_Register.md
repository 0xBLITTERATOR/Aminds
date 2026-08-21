# Release R0250
## CPU Shift/Rotate: LSL.L/LSR.L Dx,Dy (register-count)

**Release ID:** R0250
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0250 opens `LSL.L`/`LSR.L Dx,Dy` — the natural companion to ASL's/
ASR's own R0249 register-count form, reusing the same table shape
(`tt = 01` instead of `00`). This is the eleventh Release executed
under the CPU Architecture Release Optimization Protocol, and — unlike
R0249's own deliberately conservative two-mnemonic scope — batches
both LSL and LSR together in one Release, since ASL's/ASR's own
three-way-branch architecture is now proven and this Release's own
Gate 0 research confirmed the SAME shape transfers correctly (with
narrow, well-understood differences), matching the Protocol's own
"batch aggressively once a pattern is proven" guidance.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Same `1110 ccc d ss i tt rrr` table shape, `MASK = 0xF1F8` unchanged.
`MATCH` is each mnemonic's own quick-form MATCH with bit 5 set:
`AM_CPU_OPCODE_LSL_L_DN_R_MATCH = 0xE1A8`,
`AM_CPU_OPCODE_LSR_L_DN_R_MATCH = 0xE0A8`.

Every CCR fact was re-derived directly from Musashi's own `lsl,32,r`/
`lsr,32,r` reference handlers, NOT assumed to mirror ASL's/ASR's own
R0249 formulas merely because the table shape and the `1 <= count <
32` result formula are identical:

- **The SAME three-way branch shape applies**: `count == 0` leaves the
  destination unchanged with `C` cleared and `X` untouched; `1 <=
  count < 32` reuses the quick-count form's own proven formula;
  `count >= 32` collapses the result to `0`.
- **`V` is ALWAYS CLEAR in every branch for both mnemonics** —
  confirmed via Musashi's own unconditional `FLAG_V = VFLAG_CLEAR` in
  both handlers, matching the quick-count family's own R0246 finding
  extended to the full 0-63 count range.
- **LSL's own `count >= 32` behavior matches ASL's own count-sensitive
  shape**: `C`/`X` read bit 0 of the ORIGINAL value only when `count
  == 32` EXACTLY, clearing unconditionally for any larger count.
- **LSR's own `count >= 32` behavior is genuinely DIFFERENT from ASR's
  own R0249 finding**: LSR's own `C`/`X` read bit 31 of the ORIGINAL
  value only when `count == 32` EXACTLY (matching LSL's own
  count-sensitive shape, not ASL's), clearing unconditionally for any
  larger count. This is the OPPOSITE of ASR's own shape, where the
  sign bit governs EVERY count `>= 32` alike — because LSR's zero-fill
  result has no "sign" concept to persist across the whole `>= 32`
  range the way ASR's sign-extension does. Proven with a dedicated
  test using `count = 40` and an operand with bit 31 set, confirming
  `C`/`X` clear despite what ASR's own shape would predict.

Both formulas independently verified via the same standalone
1152-case numeric cross-check methodology R0249 established — zero
mismatches, performed BEFORE any handler code was written.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0xE1A8`/`0xE0A8`. Found
ZERO existing constants or handlers in this range.

`tests/machine/test_cpu_lsl.c` and `test_cpu_lsr.c` are EXTENDED IN
PLACE (not forked), matching R0249's own extension convention.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that logically
shift a 32-bit Dn register by a count read from a second Dn register's
own low 6 bits, reusing the proven three-way-branch shape with each
mnemonic's own genuinely re-derived V-always-clear and
count-sensitive-at-exactly-32 formulas.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{LSL,LSR}_L_DN_R_MASK`/`MATCH` constant pairs
- Two new private handlers: `handle_lsl_l_dn_r`, `handle_lsr_l_dn_r`
- Two new table rows in `k_opcode_table`
- `tests/machine/test_cpu_lsl.c`/`test_cpu_lsr.c` extended in place —
  no new executables
- Host-Side Automated Validation: 46 new checks across 20 new tests
  (23 LSL, 23 LSR)

### Excluded

- The remaining four register-count Shift/Rotate mnemonics (ROL/ROR,
  ROXL/ROXR) — deferred, since Gate 0 research already flagged ROL's/
  ROR's own register-count form uses a GENUINELY DIFFERENT two-way
  branch shape (count wraps modulo 32 via `& 31` rather than a
  distinct `count >= 32` collapse branch, with a subtle
  `orig_shift == 32` vs `orig_shift == 0` distinction neither ASL/ASR
  nor LSL/LSR exhibit) - deliberately not batched into this Release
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

R0249 (frozen) — the register-count form's own table shape,
three-way-branch architecture, and same-register/read-before-write
discipline reused unchanged; every CCR formula independently
re-derived from Musashi's own reference handlers.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0249's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `lsl,32,r`/`lsr,32,r` reference handlers, consulted
  directly for the CCR formulas, plus `rol,32,r`/`ror,32,r`/
  `roxl,32,r`/`roxr,32,r` consulted during this Release's own Gate 0
  to confirm the remaining four register-count mnemonics genuinely
  need separate scoping (not batched here)
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `LSL.L`/`LSR.L Dx,Dy`
- `tests/machine/test_cpu_lsl.c` — extended, 23 new checks across 10
  new tests
- `tests/machine/test_cpu_lsr.c` — extended, 23 new checks across 10
  new tests
- All other pre-R0250 test files requiring zero source edits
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
    test_cpu_lsl.c   (EXTENDED IN PLACE)
    test_cpu_lsr.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target echo-string wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0250 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0250 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check in both extended suites (46/46) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0250 test file OTHER than
  `test_cpu_lsl.c`/`test_cpu_lsr.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic confirms `count == 0` leaves the
  destination completely unchanged with `X` proven untouched via a
  poisoned-beforehand check;
- a dedicated test per mnemonic confirms `V` remains clear even at
  `count >= 32` with a nonzero original value (contrasted directly
  against ASL's own R0249 finding, which WOULD set V there);
- a dedicated test confirms LSR's own `count > 32` behavior clears
  `C`/`X` unconditionally despite a set bit 31, directly contrasted
  against ASR's own R0249 finding (which would keep `C`/`X` set for
  every count `>= 32` given a negative operand) - proving the genuine
  divergence, not assuming symmetry;
- dedicated non-collision regressions confirm a quick-count-shaped
  opcode still decodes as a quick shift, and that LSL's own and LSR's
  own real register-count opcodes each decode through their own
  handler.

### Note: zero test-authoring bugs

All checks passed on the first build/test run for both extended files.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both extended suites' own new
totals, all passing. Given `D0 = 0x80000001`, `D1 = 40` (count `> 32`),
`LSR.L D1,D0` produces `D0 = 0`, `C`/`X` CLEAR — the SAME operand
value that, if this were `ASR.L D1,D0` (per R0249's own finding),
would leave `C`/`X` SET, since ASR's own sign-extension behavior
persists across every count `>= 32` while LSR's own zero-fill
behavior does not.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_lsl`, `test_cpu_lsr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  `lsl,32,r`/`lsr,32,r` reference handlers consulted directly; the
  remaining four register-count mnemonics' own handlers ALSO consulted
  during this Release's own Gate 0, confirming ROL/ROR/ROXL/ROXR
  genuinely need separate scoping rather than being batched here;
  scope determined per the Release Optimization Protocol)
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

The remaining four register-count Shift/Rotate mnemonics (ROL/ROR,
ROXL/ROXR — genuinely different branch architecture, per this
Release's own Gate 0 finding). `.B`/`.W` sizes for the register-count
form. Every Memory `<ea>` destination form. Odd-address checking. No
change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical
Amiga memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal
target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. This Release's own Gate 0
research already surfaced that ROL's/ROR's own register-count form
uses a genuinely different TWO-way branch (count reduced modulo 32 via
`& 31`, with a subtle distinction between `orig_shift == 0` — a true
no-op, `C` cleared — and `orig_shift == 32` — value unchanged but `C`
freshly recomputed from a full-rotation formula) rather than the
THREE-way branch ASL/ASR/LSL/LSR all share; ROXL's/ROXR's own
register-count form likely introduces yet another distinct shape given
the 33-bit rotation period. Strong candidates: ROL/ROR register-count
(its own dedicated Release, given the genuinely different branch
shape just discovered), ROXL/ROXR register-count, the byte/word
"second wave" for the quick-count family, MULU/MULS/DIVU/DIVS, Bit
Manipulation's Memory `<ea>` destination forms, or the
immediate-to-`<ea>` forms (ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0250_CPU_Shift_Rotate_Lsl_Lsr_Register/
    ├── R0250_CPU_Shift_Rotate_Lsl_Lsr_Register.md
    ├── specs/
    │   ├── lsl_lsr_register_semantics.md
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
