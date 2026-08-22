# Release R0319
## CPU Address Error, data-access alignment — MULU/MULS/DIVU/DIVS/CHK slice

**Release ID:** R0319
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0319 is the data-access Address Error rollout campaign's ninth
slice: MULU's, MULS's, DIVU's, DIVS's, and CHK's entire memory-form
family (45 handlers, 45 call sites, all read-only, word-only). This
is the eightieth Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**Read-only, word-only, and downstream-arithmetic-independent**: all
five mnemonics read a single word source and never write to Memory.
None has a long-source form on real hardware (MULU/MULS/DIVU/DIVS
always read a 16-bit operand even though their own results are wider;
CHK's own bound is always 16-bit). This confirms once more (after
R0317's own read-only family and R0318's own operand-derivation
independence) that the wrapper's own concern - the read at a computed
address - has no bearing on what the handler does with the value
afterward, regardless of how arithmetically involved that downstream
work is (widening multiply, division with its own zero-divide trap,
or a conditional bounds-violation trap).

**CHK's own read-vs-bounds-check ordering, confirmed explicitly**:
CHK is the first mnemonic in this slice (and in the entire campaign)
whose OWN handler can itself raise a DIFFERENT exception (vector 6,
CHK bounds violation) after a successful read. This Release's own
test suite includes a dedicated check confirming that an odd-address
read failure raises Address Error (vector 3) and never reaches the
bounds comparison at all - the two traps are mutually exclusive by
construction (the wrapper's own `if (trapped) return AM_OK;` early-
return means CHK's own bounds-check code is simply never executed
when the read itself faults).

**No new mechanism**: reuses ADR-0011 unchanged.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 45 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to MULU's, MULS's, DIVU's, DIVS's,
and CHK's entire memory-form family, and confirm CHK's own two-trap
ordering is correct.

---

# 4. Scope

### Included

- Conversion of 45 handlers (9 each for MULU/MULS/DIVU/DIVS/CHK - 9
  source EA-modes, word-only) via the scripted mechanical transform,
  45 call sites total
- New test file `tests/machine/test_cpu_address_error_mul_div_chk.c`
  (18 checks across 7 test functions)

### Excluded

- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 105 after this Release) - continuing rollout
- Stack-operation alignment, a persistent instruction-register field,
  Privilege Violation, Interrupts/autovectoring - unchanged
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16` and `am_cpu_raise_address_error` (R0311/R0310, reused
verbatim). This slice never calls `data_read32`/`data_write16`/
`data_write32` (all five mnemonics are word-source-only, read-only).

---

# 6. Inputs

- The R0312 Gate 0 inventory, updated for R0313-R0318's own progress
- The existing `handle_mulu_*`/`handle_muls_*`/`handle_divu_*`/
  `handle_divs_*`/`handle_chk_*` handler implementations

---

# 7. Outputs

- 45 handlers correctly trap Address Error on an odd source address
- `tests/machine/test_cpu_address_error_mul_div_chk.c` - 18 checks,
  all passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (45 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_mul_div_chk.c   (NEW FILE, 18 checks)

CMakeLists.txt   (new test_cpu_address_error_mul_div_chk executable +
                  verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 18 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; dedicated tests confirm each of the
five mnemonics traps on an odd source address, leaving its own
destination register unchanged; a dedicated test confirms CHK's own
read failure raises vector 3, never vector 6; a dedicated test
confirms the DI-form computed-address distinction; a dedicated test
confirms even-address non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_mul_div_chk`'s own 18
checks, all passing.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_mul_div_chk` and the full regression suite,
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
  R0318, applied to five new handler-name prefixes in one pass)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 18 new checks passed on the first run, including
  the CHK vector-ordering check
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~105 word/long data-access call sites. Stack-operation
alignment. Privilege Violation. Interrupts/autovectoring. Raspberry
Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidates: MOVE's own remaining 28 forms, CMPI/TST (28 call
sites), MOVE to/from CCR/SR (25 call sites), MOVEM's own 6 shared
helpers (7 call sites, transitively fixing 28 opcode handlers), or
ADDX/SUBX/CMPM/UNLK (17 call sites) - the remaining slices are all
comparably small, likely batchable into one or two final Releases.

---

# 16. Release Directory Structure

```
releases/
└── R0319_CPU_Address_Error_Data_Access_Mul_Div_Chk/
    ├── R0319_CPU_Address_Error_Data_Access_Mul_Div_Chk.md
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
