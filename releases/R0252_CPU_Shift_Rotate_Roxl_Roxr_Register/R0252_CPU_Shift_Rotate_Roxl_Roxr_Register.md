# Release R0252
## CPU Shift/Rotate: ROXL.L/ROXR.L Dx,Dy (register-count)

**Release ID:** R0252
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0252 opens `ROXL.L`/`ROXR.L Dx,Dy` — the LAST remaining
register-count Shift/Rotate mnemonic pair. **With this freeze, the
ENTIRE register-count Shift/Rotate family
(ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR) is 100% COMPLETE**, alongside the
already-complete quick-count family (R0245-R0248). This is the
thirteenth Release executed under the CPU Architecture Release
Optimization Protocol.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
Same `1110 ccc d ss i tt rrr` table shape with `tt = 10` (Rotate
through Extend). `MASK = 0xF1F8` unchanged. `MATCH` is each mnemonic's
own quick-form MATCH with bit 5 set: `AM_CPU_OPCODE_ROXL_L_DN_R_MATCH
= 0xE1B0`, `AM_CPU_OPCODE_ROXR_L_DN_R_MATCH = 0xE0B0`.

Re-derived directly from Musashi's own `roxl,32,r`/`roxr,32,r`
reference handlers (non-64-bit fallback branch), revealing a
GENUINELY DIFFERENT architecture from BOTH prior register-count
shapes:

- **The rotation is 33-bit** (32 data bits plus X, matching ROXL's/
  ROXR's own quick-count R0248 finding), so its own PERIOD is 33, not
  32. The effective rotation amount is `effective_shift = orig_shift %
  33` - modulo 33, NOT `& 0x1F`/mod 32 the way ROL's/ROR's own
  register-count form (R0251) reduces.
- **Only ONE no-op condition exists, not two divergent ones.**
  `effective_shift == 0` happens for BOTH `orig_shift == 0` (the
  field's own natural zero) AND `orig_shift == 33` (the only other
  multiple of 33 reachable within the `Dx & 0x3F` range of 0-63) -
  and BOTH leave the destination completely unchanged with `C` simply
  mirroring `X`'s own CURRENT value (not cleared, and not recomputed
  from a bit of the operand). This is the OPPOSITE of ROL's/ROR's own
  R0251 finding, where `orig_shift == 0` and `orig_shift == 32`
  diverged in `C` - proven here with a dedicated same-value test pair
  demonstrating EQUIVALENCE rather than divergence.
- For `effective_shift` in `1..32`, the SAME "old X rotates in as an
  input, new C/X are set together from the bit rotated out" mechanic
  ROXL's/ROXR's own quick-count R0248 established applies unchanged,
  generalized from a fixed `data` of 1-8 to any `effective_shift` of
  1-32 - independently verified via a standalone 1152-case numeric
  cross-check (shift values 1 through 32) against an iterative
  single-bit reference implementation, zero mismatches, performed
  BEFORE any handler code was written.
- **`V` is ALWAYS CLEAR** in every branch.

**A proactive collision check performed BEFORE writing any code**:
`grep`'d the entire header/source tree for `0xE1B0`/`0xE0B0`. Found
ZERO existing constants or handlers in this range.

`tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` are EXTENDED IN
PLACE (not forked), matching R0249's/R0250's/R0251's own extension
convention.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that rotate a
32-bit Dn register through the Extend flag by a count read from a
second Dn register's own low 6 bits, correctly implementing the
33-bit-period reduction and the single unified no-op condition this
33-bit rotation requires.

---

# 4. Scope

### Included

- Two new `AM_CPU_OPCODE_{ROXL,ROXR}_L_DN_R_MASK`/`MATCH` constant
  pairs
- Two new private handlers: `handle_roxl_l_dn_r`, `handle_roxr_l_dn_r`
- Two new table rows in `k_opcode_table`
- `tests/machine/test_cpu_roxl.c`/`test_cpu_roxr.c` extended in place
  — no new executables
- Host-Side Automated Validation: 45 new checks across 22 new tests
  (22 ROXL, 23 ROXR)
- **MILESTONE: the entire register-count Shift/Rotate family is now
  100% complete**

### Excluded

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

R0248 (frozen) — the quick-count ROXL's/ROXR's own 33-bit rotation
mechanic and result-value formulas, reused (generalized from `data` =
1-8 to `effective_shift` = 1-32) unchanged. R0251 (frozen) — the
register-count form's own table shape and same-register/read-before-
write discipline reused unchanged; the DIVERGENCE from its own
`orig_shift == 0` vs. `== 32` shape is this Release's own key finding.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- R0251's frozen state as the concrete constraint this Release builds
  on
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Musashi's own `roxl,32,r`/`roxr,32,r` reference handlers (non-64-bit
  fallback branch), consulted directly for the 33-bit period and the
  unified no-op condition
- Francesco's own CPU Architecture Release Optimization Protocol
  (2026-08-21), consulted directly to determine this Release's own
  scope

---

# 7. Outputs

- Two new table entries correctly decoding `ROXL.L`/`ROXR.L Dx,Dy`
- `tests/machine/test_cpu_roxl.c` — extended, 22 new checks across 11
  new tests
- `tests/machine/test_cpu_roxr.c` — extended, 23 new checks across 11
  new tests
- All other pre-R0252 test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- **The entire register-count Shift/Rotate family reaches 100%
  completion**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add 2 opcode constant pairs)

src/machine/
    am_cpu.c      (add 2 handlers, 2 table rows)

tests/machine/
    test_cpu_roxl.c   (EXTENDED IN PLACE)
    test_cpu_roxr.c   (EXTENDED IN PLACE)

CMakeLists.txt   (verify target echo-string wording only - no new executables)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0252 test file are
explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0252 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- every new check in both extended suites (45/45) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every pre-R0252 test file OTHER than
  `test_cpu_roxl.c`/`test_cpu_roxr.c` shows zero changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test per mnemonic positively demonstrates `orig_shift ==
  0` and `orig_shift == 33` produce IDENTICAL behavior (same
  destination value, same C outcome mirroring X), directly contrasted
  against ROL's/ROR's own R0251 divergence;
- a dedicated test per mnemonic exercises the `effective_shift == 32`
  boundary (the widest rotation, and the specific value the
  implementation special-cased to avoid undefined-behavior shifts);
- a dedicated test per mnemonic confirms the old X value rotates into
  a GENERAL bit position (not just the single-position case the
  quick-count form's own tests exercised), generalizing the mechanic
  to any rotation amount;
- a dedicated test confirms the count register's own value is masked
  to its low 6 bits AND THEN reduced modulo 33;
- a dedicated test confirms `ROXL.L Dn,Dn`/`ROXR.L Dn,Dn` (same
  register for both roles) reads the count from the register's own
  original value before that register is overwritten;
- dedicated non-collision regressions confirm a quick-count-shaped
  opcode still decodes as a quick rotate-through-X, and that ROXL's
  own, ROXR's own, AND the sibling plain-Rotate mnemonics' own real
  opcodes each decode through their own handler.

### Note: zero test-authoring bugs, completing the register-count family cleanly

All checks passed on the first build/test run for both extended files,
closing out the register-count Shift/Rotate family without a single
reactive fix across all four Releases (R0249-R0252).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus both extended suites' own new
totals, all passing. Given `D0 = 5`, `X` SET, and TWO separate
instructions - `ROXL.L D1,D0` with `D1 = 0`, and `ROXL.L D1,D0` with
`D1 = 33` - BOTH leave `D0` unchanged at `5` AND both leave `C` SET
(mirroring X) - UNLIKE ROL's own R0251 finding, where the analogous
`orig_shift == 0` vs. `== 32` pair produced DIFFERENT `C` outcomes for
an identical destination value.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_roxl`, `test_cpu_roxr`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (proactive collision search performed
  before any code was written; found zero collisions; Musashi's own
  `roxl,32,r`/`roxr,32,r` reference handlers consulted directly,
  revealing the 33-bit period and the unified no-op condition; scope
  determined per the Release Optimization Protocol — completing the
  entire register-count Shift/Rotate family)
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

`.B`/`.W` sizes for the register-count form. Every Memory `<ea>`
destination form. Odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. With BOTH the quick-count and
register-count Shift/Rotate families now 100% complete for `.L` size,
Dn destination, candidates include: the byte/word "second wave" for
either family, MULU/MULS/DIVU/DIVS, Bit Manipulation's Memory `<ea>`
destination forms, or the immediate-to-`<ea>` forms
(ANDI/ORI/EORI/CMPI).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0252_CPU_Shift_Rotate_Roxl_Roxr_Register/
    ├── R0252_CPU_Shift_Rotate_Roxl_Roxr_Register.md
    ├── specs/
    │   ├── roxl_roxr_register_semantics.md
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
