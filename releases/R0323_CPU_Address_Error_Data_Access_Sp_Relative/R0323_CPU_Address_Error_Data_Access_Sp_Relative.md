# Release R0323
## CPU Address Error, data-access alignment — SP-relative slice

**Release ID:** R0323
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0323 resolves the SP-relative implicit push/pop scope question
ADR-0011 flagged at R0311 and R0322 explicitly left open when it
closed the campaign's own 871-call-site scope: converts PEA's,
JSR's, BSR's, RTS's, RTR's, RTE's, and LINK's own 21 call sites (all
implicit stack accesses through the current-mode A7 alias, or `ssp`
directly for RTE) to the ADR-0011 wrapper mechanism. This is the
eighty-fourth Release executed under the CPU Release Optimization
Protocol, and closes the LAST remaining gap in Address Error's own
data-access coverage.

---

# 2. Architectural Rationale

**The reentrancy question, resolved by direct inspection, not
assumption**: R0321's/R0322's own deferral note (and ADR-0011's own
original Future Implications section) raised a real question - does
extending alignment checking to these implicit stack accesses risk a
reentrancy problem with the trap machinery's own frame-push, if `ssp`
happens to be odd at the moment the NEW check fires? Gate 0 resolved
this by reading `am_cpu_raise_exception`'s and `am_cpu_raise_address_
error`'s own source directly: both ALREADY push their own exception
frame via plain, completely unwrapped `am_memory_read16`/`read32`/
`write16`/`write32` calls, with NO alignment check of their own - this
has been true since R0310/R0311, by deliberate design (the trap
machinery is never subject to the check it itself implements, the
same reasoning ADR-0011's own "alignment is a CPU bus property"
argument already established). Converting the 21 SP-relative sites
therefore introduces ZERO NEW reentrancy risk: if `ssp` is odd when
ANY trap fires - one of these 21 sites, or any of the 871 already-
converted ones - the frame push proceeds exactly as it already does
today, unaffected by this Release.

**What remains genuinely, deliberately out of scope**: whether the
trap machinery's OWN frame push should ITSELF be alignment-checked -
which on real hardware, if it ALSO faults, produces the genuine
double-fault/halt condition - remains unaddressed. Modeling that
would require a HALT CPU state this codebase does not have, is not
part of the current Roadmap scope, and is a genuinely new
architectural question, not a rollout-campaign mechanical extension.
This Release does not introduce that gap; it was already the
codebase's own posture before R0323, for all 871 already-converted
sites, and remains unchanged.

**A conversion-script false positive found and fixed before running
`verify`**: `handle_bsr`'s own optional 16-bit displacement read uses
a LOCAL VARIABLE (`base = cpu->pc + 2u`) as its own call's address
argument, rather than the literal `cpu->pc + 2u` expression every
other handler's own extension-word read uses directly. The
conversion script's own exclusion rule (a textual match on whether
the address argument begins with `cpu->pc`) does not perform data-
flow analysis, so it missed this indirection and wrapped an
extension-word read that can, by construction, never be odd. This is
the SAME class of false positive an earlier Gate 0 inventory (R0312)
had already caught and excluded by hand for `handle_bra`/`resolve_
dbcc`/`resolve_conditional_branch` - `handle_bsr` is a fourth instance
of the identical shape, missed this time because those three earlier
functions were never run through the mechanical script (they were
excluded from every prior batch by name). Reverted the one call site
to a plain `am_memory_read16` call; the push itself (the only
genuinely computed address in `handle_bsr`) remains correctly wrapped.

**Two genuine regressions found via a full proactive scan**: matching
R0310's own established discipline, every PEA/JSR/BSR/RTS/RTR/RTE/
LINK test file was scanned for stack-pointer values that might now
interact with the new check. Two were found: `test_cpu_exception.c`'s
own RTE sr-pop-failure test and `test_cpu_rtr.c`'s own RTR ccr-pop-
failure test each used an odd `ssp`/`usp` value as an arbitrary out-
of-Memory-range address - harmless before this Release, now correctly
intercepted by the new alignment check before ever reaching the
intended bounds failure. Both corrected to the nearest even out-of-
range address.

**No new ADR**: reuses ADR-0011 unchanged - the reentrancy question
was resolved by inspection, not by a new architectural decision.

---

# 3. Engineering Goal

Close the last remaining gap in Address Error's own data-access
coverage by extending the proven wrapper mechanism to the SP-relative
implicit push/pop family, having first resolved the reentrancy
question ADR-0011 originally flagged.

---

# 4. Scope

### Included

- Conversion of 19 handlers, 21 call sites (PEA: 7; JSR: 7; BSR: 1;
  RTS: 1; RTR: 1 handler, 2 call sites; RTE: 1 handler, 2 call sites;
  LINK: 1) via the scripted mechanical transform
- One hand-fix: `handle_bsr`'s own extension-word read reverted from
  an incorrectly-wrapped `data_read16` back to plain `am_memory_
  read16`
- Two test corrections (`test_cpu_exception.c`, `test_cpu_rtr.c`)
- New test file `tests/machine/test_cpu_address_error_sp_relative.c`
  (20 checks across 7 test functions)

### Excluded

- The trap machinery's OWN frame push/pop (`am_cpu_raise_exception`,
  `am_cpu_raise_address_error`) - deliberately, explicitly, unchanged
  from every prior Release's own posture; modeling a HALT/double-fault
  state is a genuinely separate architectural question
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_read32`/`data_write16`/`data_write32` and
`am_cpu_raise_address_error` (R0311/R0310, reused verbatim, zero
changes). `am_cpu_get_a7`/`am_cpu_set_a7` (unchanged, the existing
current-mode A7 alias mechanism every SP-relative handler already
used).

---

# 6. Inputs

- ADR-0011's own Future Implications section, naming this exact
  reentrancy question
- The R0312 Gate 0 inventory's own 21-site enumeration
- `am_cpu_raise_exception`'s and `am_cpu_raise_address_error`'s own
  source, read directly to resolve the reentrancy question before any
  code was changed
- The existing `handle_pea_*`/`handle_jsr_*`/`handle_bsr`/
  `handle_rts`/`handle_rtr`/`handle_rte`/`handle_link` implementations

---

# 7. Outputs

- 21 call sites correctly trap Address Error on an odd current-mode
  A7 (or `ssp`)
- **Address Error's own data-access coverage is now 100% complete**,
  including the SP-relative family
- `tests/machine/test_cpu_address_error_sp_relative.c` - 20 checks,
  all passing
- Zero regressions in the pre-existing suite (after two corrections)
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (19 handlers converted; one false-positive call
                     site in handle_bsr reverted by hand)

tests/machine/
    test_cpu_address_error_sp_relative.c   (NEW FILE, 20 checks)
    test_cpu_exception.c   (CORRECTED: one odd ssp value moved to the
                             nearest even out-of-range address)
    test_cpu_rtr.c         (CORRECTED: one odd usp value moved to the
                             nearest even out-of-range address)

CMakeLists.txt   (new test_cpu_address_error_sp_relative executable +
                  verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 20 new checks pass; all other
suites pass unchanged after the two corrections; `check_no_dynamic_
allocation.sh` passes; boundary-file diffs are empty; a dedicated
test confirms PEA traps on an odd usp with the fault address equal to
the COMPUTED push address (usp-4), not usp itself; a dedicated test
confirms JSR's own push in Supervisor mode uses function code 5
(supervisor data); a dedicated test confirms LINK's own register is
left unchanged on a trap; dedicated tests confirm RTS/RTR/RTE trap
correctly on an odd current-mode A7/ssp; a dedicated test confirms
even-address non-interference, including that A7 decrements normally
on success.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_sp_relative`'s own 20
checks, all passing. Given `cpu->usp = 0x101` (odd) in User mode:
`PEA (A0)` traps with the pushed frame's own fault address reading
`0xFD` (the computed push address, `usp - 4`), `usp` itself left
completely unchanged.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_sp_relative` and the full regression suite,
  plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (the reentrancy question resolved by
  direct inspection of the trap machinery's own source before any
  code was written; Gate Model Policy: Sonnet throughout, per rule
  11 - the reentrancy question was answered by reading existing code,
  not by introducing new architecture)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (script reused unchanged; the
  `handle_bsr` false positive found and fixed via a per-function
  post-conversion scan before building)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion surfaced
  two genuine regressions via a proactive whole-suite scan (matching
  R0310's own discipline) BEFORE the new test file was even written;
  both fixed; all 20 new checks passed after one test-authoring
  correction (the PEA fault-address expectation)
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release, plus: confirmation that Address Error's own
data-access coverage, including the SP-relative family, is complete.

---

# 14. Out of Scope

The trap machinery's own frame push/pop alignment (a HALT/double-fault
question, genuinely separate architecture). Raspberry Pi 4 / bare-
metal target work of any kind.

---

# 15. Next Release

Not fully prescribed by this document. Address Error's own scope
(both instruction-fetch, R0310, and data-access, R0311-R0323) is now
complete. Standing candidate: Interrupts/autovectoring, blocked until
the Machine Timing milestone provides a real clock to interleave
against.

---

# 16. Release Directory Structure

```
releases/
└── R0323_CPU_Address_Error_Data_Access_Sp_Relative/
    ├── R0323_CPU_Address_Error_Data_Access_Sp_Relative.md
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
