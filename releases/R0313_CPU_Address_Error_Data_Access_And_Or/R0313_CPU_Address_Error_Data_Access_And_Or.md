# Release R0313
## CPU Address Error, data-access alignment — AND/OR slice

**Release ID:** R0313
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0313 is the data-access Address Error rollout campaign's third
slice: AND's and OR's entire memory-form family (63 handlers, 91 call
sites), converted via the same conversion script proven at R0312. This
is the seventy-fourth Release executed under the CPU Release
Optimization Protocol.

---

# 2. Architectural Rationale

**Identical memory-access shape to ADD/SUB, different CCR shape**:
AND/OR share the exact same addressing-mode coverage and read/read-
modify-write structure R0312 already proved (9 source EA-modes for
the read direction, 7 destination EA-modes for the write direction,
both sizes). Their own CCR computation differs (V/C unconditionally
cleared, rather than ADD's/SUB's own carry/overflow arithmetic), but
that difference is irrelevant to the wrapper conversion, which only
touches the Memory-access call sites, never the CCR logic. No new
argument is needed beyond R0312's own - this Release is a direct
repetition of a proven transform on a new mnemonic pair.

**One pre-existing gap surfaced, correctly left alone**: the Gate 0
inventory (performed for R0312, reused here) noted `handle_and_w_
pcdi_dn` does not exist - AND.W's own PC-relative-with-displacement
source form is simply unimplemented, a pre-existing gap unrelated to
this campaign. This Release does not add it (out of scope - the
rollout campaign converts EXISTING handlers, it does not fill
addressing-mode gaps), and explicitly does not silently "fix" it by
implication; noted here for completeness only.

**Zero regressions**: matching R0311's and R0312's own result, the
full `verify` target run immediately after the scripted conversion -
before any new test was written - found no pre-existing test relying
on odd-address tolerance for any of the 91 converted call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to AND's and OR's own entire
memory-form family, continuing the rollout campaign's own established
cadence.

---

# 4. Scope

### Included

- Conversion of 63 handlers (31 AND + 32 OR - AND has one fewer due
  to the pre-existing `pcdi` gap noted above) via the scripted
  mechanical transform, 91 call sites total
- New test file `tests/machine/test_cpu_address_error_and_or.c` (21
  checks across 7 test functions)

### Excluded

- Byte-sized AND.B/OR.B forms - no alignment constraint exists for
  them
- The pre-existing `handle_and_w_pcdi_dn` implementation gap - not
  this Release's concern, noted but not filled
- Every OTHER remaining word/long data-access call site in the
  codebase (roughly 688 after this Release) - continuing rollout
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

- The R0312 Gate 0 inventory (871 call sites across 580 functions,
  grouped by family) - AND/OR chosen as the next-highest-count family
- The existing `handle_and_*`/`handle_or_*` handler implementations

---

# 7. Outputs

- 63 AND/OR handlers correctly trap Address Error on an odd computed
  operand address
- `tests/machine/test_cpu_address_error_and_or.c` - 21 checks, all
  passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (63 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_and_or.c   (NEW FILE, 21 checks)

CMakeLists.txt   (new test_cpu_address_error_and_or executable +
                  verify target wiring)
```

---

# 9. Acceptance Criteria

Same shape as R0312's own Section 9, restated for AND/OR: build
succeeds warnings-as-errors; all 21 new checks pass; all other suites
pass unchanged; `check_no_dynamic_allocation.sh` passes; boundary-file
diffs are empty; dedicated tests confirm read-direction traps
(source unchanged), write-direction traps (before any write), the DI
and PCDI extension-word-vs-computed-address distinction, and even-
address non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_and_or`'s own 21 checks,
all passing.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_address_error_and_or`
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (reused R0312's own inventory; Gate Model
  Policy: Sonnet throughout, per rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged from
  R0312, re-run against `handle_and_`/`handle_or_` prefixes)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 21 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

The remaining ~688 word/long data-access call sites. The pre-existing
`handle_and_w_pcdi_dn` gap. Byte-access alignment. Stack-operation
alignment. Privilege Violation. Interrupts/autovectoring. Raspberry
Pi 4 / bare-metal target work.

---

# 15. Next Release

Standing candidate: the CLR/NOT/NEG/NEGX single-operand family (112
call sites, the next highest count) or the ADDI/SUBI/ANDI/ORI/EORI
immediate family (140 call sites).

---

# 16. Release Directory Structure

```
releases/
└── R0313_CPU_Address_Error_Data_Access_And_Or/
    ├── R0313_CPU_Address_Error_Data_Access_And_Or.md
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
