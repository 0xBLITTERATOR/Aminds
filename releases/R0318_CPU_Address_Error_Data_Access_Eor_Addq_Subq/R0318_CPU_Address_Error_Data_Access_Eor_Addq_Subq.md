# Release R0318
## CPU Address Error, data-access alignment — EOR/ADDQ/SUBQ slice

**Release ID:** R0318
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0318 is the data-access Address Error rollout campaign's eighth
slice: EOR's own reversed-role memory-form family and ADDQ's/SUBQ's
own opcode-embedded-count memory-form family, 42 handlers, 84 call
sites. This is the seventy-ninth Release executed under the CPU
Release Optimization Protocol.

---

# 2. Architectural Rationale

**Two differing operand-derivation mechanics, one identical Memory-
access shape**: EOR's own source/destination roles are reversed
relative to AND/OR (Dn is always the source, `ea` is always the
destination - a decision this codebase made back at R0017). ADDQ's/
SUBQ's own "source" is a 3-bit immediate count baked directly into
the opcode word itself (`(opcode >> 9) & 0x07`, mapped 0->8), with no
extension word and no register read at all. Despite these differing
mechanics, both families' own Memory-access shape - read the
destination, compute, write the destination back - is byte-for-byte
identical to every prior read-modify-write slice (ADD/SUB's own
`Dn,(An)` direction, R0312; AND/OR's own equivalent, R0313; the
immediate family, R0314; CLR/NOT/NEG/NEGX, R0315; shift/rotate,
R0316). This Release's own value is confirming the wrapper's own
concern (the computed EFFECTIVE address) is fully decoupled from how
the OTHER operand happens to be derived - no new argument about the
wrapper mechanism itself is needed.

**No new mechanism**: reuses ADR-0011 unchanged.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 84 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to EOR's and ADDQ's/SUBQ's own
entire memory-form family.

---

# 4. Scope

### Included

- Conversion of 42 handlers (14 each for EOR/ADDQ/SUBQ - 7
  data-alterable memory forms × 2 sizes, byte forms for ADDQ/SUBQ are
  register-only-affecting for CCR but DO have memory forms too -
  actually EOR/ADDQ/SUBQ each contribute 14 handlers matching the
  established 7-mode × 2-checkable-size shape) via the scripted
  mechanical transform, 84 call sites total
- New test file
  `tests/machine/test_cpu_address_error_eor_addq_subq.c` (15 checks
  across 6 test functions)

### Excluded

- Byte-sized forms - no alignment constraint exists for them
- ADDQ's/SUBQ's own An-direct destination form - modifies an address
  register directly, no Memory access, unaffected
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 150 after this Release) - continuing rollout
- Stack-operation alignment, a persistent instruction-register field,
  Privilege Violation, Interrupts/autovectoring - unchanged
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_read32`/`data_write16`/`data_write32` and
`am_cpu_raise_address_error` (R0311/R0310, reused verbatim).

---

# 6. Inputs

- The R0312 Gate 0 inventory, updated for R0313-R0317's own progress
- The existing `handle_eor_*`/`handle_addq_*`/`handle_subq_*` handler
  implementations

---

# 7. Outputs

- 42 handlers correctly trap Address Error on an odd computed
  destination address, before any Memory byte is written
- `tests/machine/test_cpu_address_error_eor_addq_subq.c` - 15 checks,
  all passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (42 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_eor_addq_subq.c   (NEW FILE, 15 checks)

CMakeLists.txt   (new test_cpu_address_error_eor_addq_subq executable
                  + verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 15 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; a dedicated test confirms EOR's own
reversed-role trap fires before any write; dedicated tests confirm
ADDQ.W/.L and SUBQ.W trap correctly, with SUBQ's own test confirming
the pre-write property explicitly; a dedicated test confirms EOR's
own DI-form computed-address distinction; a dedicated test confirms
even-address non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_eor_addq_subq`'s own 15
checks, all passing.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_eor_addq_subq` and the full regression
  suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (Gate Model Policy: Sonnet throughout,
  per rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged from
  R0317, applied to three new handler-name prefixes in one pass)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 15 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~150 word/long data-access call sites. Byte-access
alignment. ADDQ's/SUBQ's own An-direct form. Stack-operation
alignment. Privilege Violation. Interrupts/autovectoring. Raspberry
Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidates: MULU/MULS/DIVU/DIVS/CHK's own memory-form family
(45 call sites), MOVE's own remaining 28 forms, CMPI/TST (28 call
sites), or MOVE to/from CCR/SR (25 call sites).

---

# 16. Release Directory Structure

```
releases/
└── R0318_CPU_Address_Error_Data_Access_Eor_Addq_Subq/
    ├── R0318_CPU_Address_Error_Data_Access_Eor_Addq_Subq.md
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
