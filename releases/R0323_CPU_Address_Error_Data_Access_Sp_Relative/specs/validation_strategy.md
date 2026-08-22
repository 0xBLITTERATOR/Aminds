# R0323 — Validation Strategy

## Reentrancy Question Resolved by Inspection Before Any Code Changed

`am_cpu_raise_exception` and `am_cpu_raise_address_error` were read
directly at Gate 0, confirming their own frame pushes use plain,
unwrapped `am_memory_*` calls - not the CPU-level wrapper. This
established that converting the 21 SP-relative sites introduces no
new reentrancy risk before any conversion was attempted.

## Post-Conversion Call-Count Scan Caught the `handle_bsr` False
## Positive

After running the script, each touched function's own reported
conversion count was compared against the pre-derived expected count
(from the R0312 Gate 0 inventory's own per-mnemonic breakdown).
`handle_bsr` showed 2 where 1 was expected - investigated immediately,
found to be the extension-word-via-local-variable shape, fixed by
hand before the file was built.

## Immediate Full-Regression Check, Proactive Whole-Suite Scan

The full `verify` target was run immediately after both the scripted
conversion and the hand-fix, before any new test was written -
surfacing 2 genuine regressions (`test_rte_sr_pop_failure_leaves_
cpu_completely_unchanged`, `test_rtr_ccr_pop_failure_leaves_cpu_
completely_unchanged`). Rather than assume these were the only two, a
proactive scan of every PEA/JSR/BSR/RTS/RTR/RTE/LINK test file's own
`cpu.ssp`/`cpu.usp`/`cpu.a[7]` assignments (matching R0310's own
established discipline) confirmed no further regressions - every
other odd-value usage was either a pure `am_cpu_get_a7`/`set_a7`
register-logic unit test (no Memory access at all) or an explicit
poison marker proving a register is untouched (never used as an
actual push/pop address).

## Corrections

Both corrected tests used an odd `ssp`/`usp` as an arbitrary out-of-
Memory-range address - harmless before this Release (no alignment
check existed for these handlers), no longer harmless now. Both moved
to the nearest even out-of-range address (`0x00000400`, exactly
Memory's own 1024-byte size), preserving each test's own actual
intent (a genuine bounds failure, not an alignment failure).

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_sp_relative.c` (20 checks
across 7 test functions): PEA's own odd-usp trap, confirmed to leave
usp unchanged and to report the COMPUTED push address (usp-4, not usp
itself) as the fault address - a test-authoring correction caught on
the first run, distinguishing "the stack pointer that faulted" from
"the address the fault actually occurred at"; JSR's own odd-ssp trap
in Supervisor mode, confirmed to use function code 5 (supervisor
data); LINK's own odd-usp trap, confirmed to leave the linked register
unchanged; RTS's, RTR's, RTE's own odd-A7/ssp traps; even-address
non-interference including confirmation that A7 decrements normally
on success (the positive control).

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run (after both
corrections): zero `[FAIL]` lines across the entire suite (87 test
executables including `test_cpu_address_error_sp_relative` itself).
