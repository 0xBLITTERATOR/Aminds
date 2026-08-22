# Release R0320
## CPU Address Error, data-access alignment — MOVE/CMPI/TST slice

**Release ID:** R0320
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0320 is the data-access Address Error rollout campaign's tenth
slice: MOVE's own remaining 28 addressing-mode forms and CMPI's/
TST's entire memory-form family, 56 handlers, 56 call sites. This is
the eighty-first Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**MOVE's own remaining forms close its own family entirely**: R0311
converted only the plain Address Register Indirect forms (4
handlers). This Release converts the remaining 28: Postincrement,
Predecrement, Displacement, Indexed, Absolute Word/Long, and
PC-relative, for both directions (`ea,Dn` and `Dn,ea`) and both
checkable sizes. MOVE's own data-access alignment coverage is now
100% complete across every addressing mode.

**Auto-modify side effects correctly do not commit on a trap**: MOVE's
own Postincrement/Predecrement forms modify the source/destination
address register AFTER the Memory access succeeds - confirmed by
inspection of `handle_move_w_pi_dn` (the `write_address_register`
call follows the wrapper's own `if (trapped) return AM_OK;` early
return) and proven by a dedicated test showing `A0` is NOT incremented
when the underlying access traps. This matches the "cpu completely
untouched on failure" discipline every handler in this codebase
already follows for ordinary access failures, now confirmed to extend
correctly to the NEW Address Error failure path as well.

**CMPI and TST reuse already-proven shapes**: CMPI mirrors ADDI's/
SUBI's own read-only-immediate-vs-memory shape (R0314, minus the
write); TST mirrors CMP's/MOVEA's own single-read shape (R0317). No
new argument is needed for either.

**No new mechanism**: reuses ADR-0011 unchanged.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 56 converted
call sites.

---

# 3. Engineering Goal

Complete MOVE's own data-access alignment coverage across every
addressing mode, and extend the proven wrapper mechanism to CMPI's
and TST's own entire memory-form family.

---

# 4. Scope

### Included

- Conversion of 56 handlers (28 remaining MOVE forms + 14 CMPI + 14
  TST) via the scripted mechanical transform, 56 call sites total
- New test file
  `tests/machine/test_cpu_address_error_move_cmpi_tst.c` (15 checks
  across 6 test functions), including a dedicated proof that MOVE's
  own postincrement/predecrement side effects do not commit on a trap

### Excluded

- Byte-sized MOVE.B/CMPI.B/TST.B forms - no alignment constraint
  exists for them
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 49 after this Release) - continuing rollout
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

- The R0312 Gate 0 inventory, updated for R0313-R0319's own progress
- The existing `handle_move_b_*`/`handle_move_w_*`/`handle_move_l_*`
  (excluding `handle_movea_*`/`handle_movem_*`/`handle_move_usp_*`/
  `handle_move_ccr_*`/`handle_move_sr_*`, all separately scoped
  families), `handle_cmpi_*`, `handle_tst_*` handler implementations

---

# 7. Outputs

- 56 handlers correctly trap Address Error on an odd computed address
- **MOVE's own data-access alignment coverage is now 100% complete**
  across every addressing mode
- `tests/machine/test_cpu_address_error_move_cmpi_tst.c` - 15 checks,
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
    test_cpu_address_error_move_cmpi_tst.c   (NEW FILE, 15 checks)

CMakeLists.txt   (new test_cpu_address_error_move_cmpi_tst executable
                  + verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 15 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; a dedicated test confirms MOVE's own
Postincrement form traps on an odd source address WITHOUT
incrementing the address register; a dedicated test confirms the same
for the Predecrement-shaped write direction (`Dn,(An)+`); a dedicated
test confirms the DI-form computed-address distinction; dedicated
tests confirm CMPI and TST trap correctly; a dedicated test confirms
even-address non-interference, including confirming the address
register IS incremented normally when the access succeeds.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_move_cmpi_tst`'s own 15
checks, all passing. Given `cpu->a[0] = 0x101` (odd): `MOVE.W (A0)+,D1`
traps with `A0` left at exactly `0x101` - the postincrement to `0x103`
never happens.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_move_cmpi_tst` and the full regression
  suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (confirmed no prefix collision with
  MOVEA/MOVEM/MOVE USP/CCR/SR via a diff-based check before trusting
  the scripted output; Gate Model Policy: Sonnet throughout, per rule
  11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged from
  R0319; the auto-modify-side-effect-on-trap question was resolved by
  direct inspection of `handle_move_w_pi_dn`'s own source before
  writing the corresponding test assertion)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 15 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~49 word/long data-access call sites (MOVE to/from
CCR/SR, MOVEM's own shared helpers, ADDX/SUBX/CMPM/UNLK). Byte-access
alignment. Stack-operation alignment. Privilege Violation.
Interrupts/autovectoring. Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidate: the remaining small families combined (MOVE to/
from CCR/SR - 25 call sites; MOVEM's own 6 shared helpers - 7 call
sites, transitively fixing 28 opcode handlers; ADDX/SUBX/CMPM/UNLK -
17 call sites) - together 49 call sites, small enough to batch into
one final Release closing out the campaign's own 871-site scope
(excluding the 21 ambiguous SP-relative sites, which need their own
scope decision first).

---

# 16. Release Directory Structure

```
releases/
└── R0320_CPU_Address_Error_Data_Access_Move_Cmpi_Tst/
    ├── R0320_CPU_Address_Error_Data_Access_Move_Cmpi_Tst.md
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
