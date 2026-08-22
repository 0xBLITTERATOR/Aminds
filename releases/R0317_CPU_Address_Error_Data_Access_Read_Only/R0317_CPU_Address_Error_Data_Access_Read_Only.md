# Release R0317
## CPU Address Error, data-access alignment — read-only slice

**Release ID:** R0317
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0317 is the data-access Address Error rollout campaign's seventh
slice: CMP's, MOVEA's, ADDA's, SUBA's, and CMPA's entire memory-form
family (90 handlers, 90 call sites), all read-only. This is the
seventy-eighth Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**A simpler structural case - no write direction at all**: unlike
every prior slice (MOVE, ADD/SUB, AND/OR, the immediate family, CLR/
NOT/NEG/NEGX, and the shift/rotate family all had at least one
read-modify-write form), CMP/MOVEA/ADDA/SUBA/CMPA never write to
Memory - CMP compares without storing, MOVEA/ADDA/SUBA/CMPA operate
on address registers, never on the source Memory location. Each of
the 90 handlers therefore has exactly ONE `am_memory_read{16,32}`
call and zero writes, the simplest possible shape for the wrapper
conversion.

**No new mechanism**: reuses ADR-0011 unchanged. The single-read
shape is a strict subset of every prior slice's own structure (read,
then either update a register/CCR with no further Memory access) -
nothing new is being proven here beyond confirming the wrapper handles
"zero writes" as cleanly as it handles "one or two."

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 90 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to CMP's, MOVEA's, ADDA's,
SUBA's, and CMPA's entire memory-form family.

---

# 4. Scope

### Included

- Conversion of 90 handlers (18 each for CMP/MOVEA/ADDA/SUBA/CMPA -
  9 source EA-modes × 2 sizes) via the scripted mechanical transform,
  90 call sites total
- New test file `tests/machine/test_cpu_address_error_read_only.c`
  (18 checks across 7 test functions)

### Excluded

- Byte-sized CMP.B forms - MOVEA/ADDA/SUBA/CMPA have no byte form on
  real hardware (address registers are never byte-addressed);
  unaffected
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 234 after this Release) - continuing rollout
- Stack-operation alignment, a persistent instruction-register field,
  Privilege Violation, Interrupts/autovectoring - unchanged
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_read32` and `am_cpu_raise_address_error` (R0311/
R0310, reused verbatim). This slice never calls `data_write16`/
`data_write32`.

---

# 6. Inputs

- The R0312 Gate 0 inventory, updated for R0313-R0316's own progress
- The existing `handle_cmp_*`/`handle_movea_*`/`handle_adda_*`/
  `handle_suba_*`/`handle_cmpa_*` handler implementations

---

# 7. Outputs

- 90 handlers correctly trap Address Error on an odd source address,
  before any register is modified
- `tests/machine/test_cpu_address_error_read_only.c` - 18 checks, all
  passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (90 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_read_only.c   (NEW FILE, 18 checks)

CMakeLists.txt   (new test_cpu_address_error_read_only executable +
                  verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 18 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; dedicated tests confirm each of the
five mnemonics traps on an odd source address, leaving its own
destination register (or, for CMP/CMPA, no register at all) unchanged;
a dedicated test confirms the DI-form computed-address distinction;
a dedicated test confirms even-address non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_read_only`'s own 18
checks, all passing.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_read_only` and the full regression suite,
  plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (Gate Model Policy: Sonnet throughout,
  per rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged from
  R0316, applied to five new handler-name prefixes in one pass)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 18 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~234 word/long data-access call sites. Byte-access
alignment. Stack-operation alignment. Privilege Violation.
Interrupts/autovectoring. Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidates: EOR/ADDQ/SUBQ's own memory-form family (84 call
sites) or MULU/MULS/DIVU/DIVS/CHK's own memory-form family (45 call
sites).

---

# 16. Release Directory Structure

```
releases/
└── R0317_CPU_Address_Error_Data_Access_Read_Only/
    ├── R0317_CPU_Address_Error_Data_Access_Read_Only.md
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
