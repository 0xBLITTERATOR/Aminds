# Release R0315
## CPU Address Error, data-access alignment — single-operand slice

**Release ID:** R0315
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0315 is the data-access Address Error rollout campaign's fifth
slice: CLR's, NOT's, NEG's, and NEGX's entire memory-form family (56
handlers, 112 call sites). This Release also fixes a latent bug in
the conversion script that had gone unnoticed through R0311-R0314
because no earlier converted handler happened to trigger it. This is
the seventy-sixth Release executed under the CPU Release Optimization
Protocol.

---

# 2. Architectural Rationale

**A conversion-script bug found and fixed, with its own blast radius
checked**: CLR's own memory-form handlers document their real-
hardware discarded-read-before-write behavior with a three-line
trailing C comment after `return status;` (explaining why a CLR
destined for zero still performs a genuine read first, matching real
MC68000 bus behavior). The original conversion script's own regex
only captured a SINGLE line of trailing comment before the closing
brace, so this specific call site was silently left unconverted -
not corrupted, not miscompiled, simply invisible to the script's own
pattern match. Caught immediately during this Release's own Gate 0
(the script was re-derived after the session's own scratchpad state
was lost between turns, and the CLR handler's own multi-line comment
was noticed on inspection before the script was even run against the
real file). Fixed by widening the comment capture to span multiple
lines (non-greedy, terminated by the closing brace's own indent-
matched line). **A full re-scan of every previously-converted family**
(MOVE, ADD, SUB, AND, OR, ADDI, SUBI, ANDI, ORI, EORI) confirmed zero
missed call sites - CLR is the ONLY family in the codebase with this
multi-line-comment shape on the read-failure path, so R0311-R0314
remain fully complete and correct as frozen; nothing needs
re-opening.

**No new mechanism**: reuses ADR-0011 unchanged. The single-operand
read-modify-write shape (a real, hardware-accurate discarded read for
CLR; a genuine value-dependent read for NOT/NEG/NEGX) followed by a
write at the same computed address is structurally identical to the
`Dn,(An)`/`#imm,(An)` shapes R0312/R0313/R0314 already proved - only
the number of logical source operands (zero, for this family) differs,
which the wrapper conversion does not care about.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 112 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to CLR's, NOT's, NEG's, and
NEGX's entire memory-form family, and confirm the multi-line-comment
fix produces correct output.

---

# 4. Scope

### Included

- Conversion of 56 handlers (14 each for CLR/NOT/NEG/NEGX) via the
  corrected scripted mechanical transform, 112 call sites total
- The conversion script's own multi-line-comment fix
- A full re-verification pass confirming R0311-R0314's own converted
  families have zero missed call sites
- New test file
  `tests/machine/test_cpu_address_error_single_operand.c` (18 checks
  across 7 test functions), with a dedicated test proving CLR's own
  discarded read still correctly traps before any write

### Excluded

- Byte-sized `.B` forms - no alignment constraint exists for them
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 436 after this Release) - continuing rollout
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

- The R0312 Gate 0 inventory, updated for R0313/R0314's own progress
- The existing `handle_clr_*`/`handle_not_*`/`handle_neg_*`/
  `handle_negx_*` handler implementations, including CLR's own
  multi-line doc comment on the discarded-read failure path

---

# 7. Outputs

- 56 handlers correctly trap Address Error on an odd computed
  destination address
- The conversion script's own comment-matching bug fixed
- `tests/machine/test_cpu_address_error_single_operand.c` - 18
  checks, all passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (56 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_single_operand.c   (NEW FILE, 18 checks)

CMakeLists.txt   (new test_cpu_address_error_single_operand executable
                  + verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 18 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; a dedicated test confirms CLR's own
discarded read traps BEFORE any write is attempted (the destination
byte is confirmed unwritten); dedicated tests confirm NOT/NEG/NEGX
trap identically; a dedicated test confirms the DI-form computed-
address distinction; a dedicated test confirms even-address non-
interference; a full re-scan confirms zero missed call sites in every
previously-converted family.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_single_operand`'s own
18 checks, all passing. Given `cpu->a[0] = 0x101` (odd): `CLR.W (A0)`
traps on its own discarded read before any write reaches Memory - the
destination byte is confirmed to remain untouched.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_single_operand` and the full regression
  suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (the multi-line-comment bug was found
  during Gate 0 inspection of CLR's own handler source, before the
  script ran against the real file; Gate Model Policy: Sonnet
  throughout, per rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script fix proven on a scratch
  copy scoped to CLR only, hand-diffed against the multi-line comment
  case, before being applied to the real file; a full re-scan of
  R0311-R0314's own families confirmed zero missed call sites)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 18 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~436 word/long data-access call sites. Byte-access
alignment. Stack-operation alignment. Privilege Violation.
Interrupts/autovectoring. Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidate: the eight shift/rotate mnemonics' own memory
forms (112 call sites, the next highest count).

---

# 16. Release Directory Structure

```
releases/
└── R0315_CPU_Address_Error_Data_Access_Single_Operand/
    ├── R0315_CPU_Address_Error_Data_Access_Single_Operand.md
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
