# R0326 — Host-Side Validation Report (TEMPLATE — Gate 4 not started)

This template is filled in at Gate 4. R0326 is at the end of its design
phase; no implementation or validation has occurred.

**Release:** R0326_CPU_Instruction_Timing_Exposure
**Validation date:** (to fill)
**Environment:** (to fill — expected: Debian ARM64, GCC, CMake ≥ 3.20;
the access-count suite requires a linker supporting `--wrap` — GNU ld or
LLD, both present on the documented host baseline)
**Validated by:** (to fill — Gate 4 re-runs everything independently in
a clean build directory rather than accepting the Gate 3 report, per the
R0325 precedent)

## Checklist (from the Release Document Sec 9 and specs/validation_strategy.md)

- [ ] Clean configure + build, warnings-as-errors, zero warnings
      (this alone proves all 1,165 row-gate initializers are explicit)
- [ ] `test_cpu_timing_exposure`: all checks pass (count: ___)
- [ ] `test_cpu_timing_access_count`: all checks pass (count: ___),
      including the harness self-check (`read32` counted as two word
      cycles) and every exception-list assertion (X-P1…X-P6, X-C1,
      X-C2) with its entry named in the message
- [ ] All 88 pre-existing suites pass **unmodified** — identical check
      counts to R0325's freeze record (19,296 total then; new total:
      ___)
- [ ] `check_no_dynamic_allocation.sh` passes
- [ ] `git diff --stat` empty on the Sec 8 zero-diff list (paste output)
- [ ] Suite-count convention: 90 test executables + 2 scripts (banner
      count per R0325's convention: ___)
- [ ] ADR-0014 status matches Francesco's Gate 2 decision; milestone
      state file carries H-8, the RTR open transcription check, and the
      ADR-0015 renumbering note
- [ ] Bare-Metal Target Validation: Not Applicable
      (`../target/NOT_APPLICABLE.md`)

## Full `verify` output

(to paste)

## Deviations, authoring bugs, and their dispositions

(to fill — every deviation disclosed, per the R0325 precedent)
