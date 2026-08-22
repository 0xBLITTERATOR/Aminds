# Release R0314
## CPU Address Error, data-access alignment — immediate slice

**Release ID:** R0314
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0314 is the data-access Address Error rollout campaign's fourth
slice, and its largest single batch to date: ADDI's, SUBI's, ANDI's,
ORI's, and EORI's entire memory-form family (70 handlers, 140 call
sites), converted via the same conversion script proven at R0312/
R0313. This is the seventy-fifth Release executed under the CPU
Release Optimization Protocol.

---

# 2. Architectural Rationale

**A three-extension-word shape, one new proof point**: unlike ADD/
SUB/AND/OR's own register-source forms, ADDI/SUBI/ANDI/ORI/EORI read
an IMMEDIATE value as their own source, always at `cpu->pc + 2u`
(excluded, always even). For the Displacement/Indexed destination
forms, a SECOND extension word (the ea displacement) follows at
`cpu->pc + 4u` (also excluded, also always even), before the
COMPUTED destination address is accessed (wrapped, can be odd). This
Release confirms the wrapper's own exclusion rule handles not just
one but TWO excluded extension-word reads ahead of the wrapped
access in the same handler, with no script changes needed - the
exclusion rule already operates per-call-site, not per-handler.

**No new mechanism**: reuses ADR-0011 unchanged. The read-modify-
write shape (read destination, compute, write destination) is
identical to ADD's/SUB's own `Dn,(An)` direction (R0312) and AND's/
OR's own equivalent (R0313) - only the SOURCE differs (immediate vs.
register), which is irrelevant to the wrapper conversion.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 140 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to ADDI's, SUBI's, ANDI's, ORI's,
and EORI's entire memory-form family, and confirm the exclusion rule
correctly handles a two-extension-word-then-computed-address shape.

---

# 4. Scope

### Included

- Conversion of 70 handlers (14 handlers each for ADDI/SUBI/ANDI/ORI/
  EORI - Dn-only forms are register-direct and unaffected, only the
  seven data-alterable memory forms convert) via the scripted
  mechanical transform, 140 call sites total
- New test file `tests/machine/test_cpu_address_error_immediate.c`
  (19 checks across 8 test functions), covering all five mnemonics,
  the two-extension-word DI form, and even-address non-interference

### Excluded

- ANDI/ORI/EORI's own `#imm,SR`/`#imm,CCR` register-only forms - no
  Memory access at a computed address, unaffected and untouched by
  the conversion script (confirmed: the script found zero call sites
  in these handlers)
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 548 after this Release) - continuing rollout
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

- The R0312 Gate 0 inventory, updated after R0313's own freeze -
  ADDI/SUBI/ANDI/ORI/EORI chosen as the next-highest-count family
  (140 call sites, the single largest remaining batch)
- The existing `handle_addi_*`/`handle_subi_*`/`handle_andi_*`/
  `handle_ori_*`/`handle_eori_*` handler implementations

---

# 7. Outputs

- 70 handlers correctly trap Address Error on an odd computed
  destination address, before any Memory byte is written
- `tests/machine/test_cpu_address_error_immediate.c` - 19 checks, all
  passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (70 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_immediate.c   (NEW FILE, 19 checks)

CMakeLists.txt   (new test_cpu_address_error_immediate executable +
                  verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 19 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; dedicated tests confirm read-modify-
write traps before any write, for all five mnemonics; a dedicated
test confirms the two-extension-word DI form correctly reads both
extension words (immediate + ea displacement) before trapping on the
separately computed destination address; a dedicated test confirms
even-address non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_immediate`'s own 19
checks, all passing. Given `cpu->a[0] = 0x100` (even) and a
displacement of `+3` for `ANDI.W #imm,(3,A0)`: both extension words
(immediate at `pc+2`, displacement at `pc+4`) are read normally, the
computed destination address `0x103` (odd) then traps.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_immediate` and the full regression suite,
  plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (reused the R0312 inventory, updated for
  R0313's own progress; Gate Model Policy: Sonnet throughout, per
  rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged, applied
  to five new handler-name prefixes in one pass)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 19 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~548 word/long data-access call sites. Byte-access
alignment. Stack-operation alignment. Privilege Violation.
Interrupts/autovectoring. Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidates, in call-site-count order: the CLR/NOT/NEG/NEGX
single-operand family (112 call sites) or the eight shift/rotate
mnemonics' own memory forms (112 call sites) - a tie, to be broken at
the next Gate 0 by whichever offers a cleaner single-pass conversion.

---

# 16. Release Directory Structure

```
releases/
└── R0314_CPU_Address_Error_Data_Access_Immediate/
    ├── R0314_CPU_Address_Error_Data_Access_Immediate.md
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
