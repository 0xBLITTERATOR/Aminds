# Release R0316
## CPU Address Error, data-access alignment — shift/rotate slice

**Release ID:** R0316
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0316 is the data-access Address Error rollout campaign's sixth
slice: the eight shift/rotate mnemonics' own Memory `<ea>` forms
(ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR), 56 handlers, 112 call sites.
This is the seventy-seventh Release executed under the CPU Release
Optimization Protocol.

---

# 2. Architectural Rationale

**Identical shape to CLR/NOT/NEG/NEGX, restricted to word size**: real
MC68000 hardware imposes no byte or long memory-operand shift/rotate
- only `.W`, single-bit (the register-count field that governs
Dn-destination shift/rotate counts does not exist for the memory
form; the memory form always shifts/rotates by exactly one bit). The
read-modify-write shape (read destination, compute, write destination)
is otherwise identical to R0315's own single-operand family - no new
argument is needed.

**Using the corrected script**: this Release uses the conversion
script as fixed at R0315 (multi-line comment support). A check
confirmed none of the eight mnemonics' own memory-form handlers use a
multi-line trailing comment on their own read-failure path (all use
the same single-line "cpu completely untouched: the destination read
failed" convention already seen throughout the codebase), so the fix
was precautionary here, not load-bearing - but running the corrected
script rather than reverting to the old one was the safer default.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 112 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to the eight shift/rotate
mnemonics' own entire Memory `<ea>` form.

---

# 4. Scope

### Included

- Conversion of 56 handlers (7 each for ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
  ROXR - all seven data-alterable memory forms) via the scripted
  mechanical transform, 112 call sites total
- New test file `tests/machine/test_cpu_address_error_shift_rotate.c`
  (17 checks across 7 test functions)

### Excluded

- Dn-destination shift/rotate forms (both count forms - register
  literal and register-in-Dn) - register-only, no Memory access,
  unaffected
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 324 after this Release) - continuing rollout
- Stack-operation alignment, a persistent instruction-register field,
  Privilege Violation, Interrupts/autovectoring - unchanged
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_write16` and `am_cpu_raise_address_error`
(R0311/R0310, reused verbatim). This family has no `.L` memory form,
so `data_read32`/`data_write32` are not exercised by this Release.

---

# 6. Inputs

- The R0312 Gate 0 inventory, updated for R0313/R0314/R0315's own
  progress
- The existing `handle_asl_*`/`handle_asr_*`/`handle_lsl_*`/
  `handle_lsr_*`/`handle_rol_*`/`handle_ror_*`/`handle_roxl_*`/
  `handle_roxr_*` handler implementations

---

# 7. Outputs

- 56 handlers correctly trap Address Error on an odd computed
  destination address
- `tests/machine/test_cpu_address_error_shift_rotate.c` - 17 checks,
  all passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (56 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_shift_rotate.c   (NEW FILE, 17 checks)

CMakeLists.txt   (new test_cpu_address_error_shift_rotate executable
                  + verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 17 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; dedicated tests confirm read-modify-
write traps before any write, for all eight mnemonics (one
representative test each, ASL/ASR/LSL/ROL/ROXL, plus ASR/LSR/ROR/ROXR
covered by the identical-shape argument since their own arithmetic
differs only in bit direction, not in Memory-access structure); a
dedicated test confirms the DI-form computed-address distinction; a
dedicated test confirms even-address non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_shift_rotate`'s own 17
checks, all passing.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_shift_rotate` and the full regression suite,
  plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (confirmed none of the eight mnemonics'
  own handlers use a multi-line trailing comment, so R0315's own
  script fix is precautionary here; Gate Model Policy: Sonnet
  throughout, per rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged from
  R0315, applied to eight new handler-name prefixes in one pass)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 17 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~324 word/long data-access call sites. Byte-access
alignment. Stack-operation alignment. Privilege Violation.
Interrupts/autovectoring. Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidate: CMP/MOVEA/ADDA/SUBA/CMPA's own memory-form family
(90 call sites, the next highest count).

---

# 16. Release Directory Structure

```
releases/
└── R0316_CPU_Address_Error_Data_Access_Shift_Rotate/
    ├── R0316_CPU_Address_Error_Data_Access_Shift_Rotate.md
    ├── specs/
    │   ├── data_access_alignment_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
