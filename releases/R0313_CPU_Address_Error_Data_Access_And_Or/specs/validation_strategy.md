# R0313 — Validation Strategy

## Reused Script, No New Correctness Check Needed

The conversion script was already proven correct at R0312 (scratch-
copy diff review against representative handlers, including DI/PCDI
forms). R0313 re-runs the same unchanged script against the
`handle_and_`/`handle_or_` prefixes - no new script-correctness check
was performed, since the transform logic is identical and the
addressing-mode shapes (plain AI, DI, PCDI) are the same ones already
verified.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_and_or.c` (21 checks across 7
test functions) - the same structure as R0312's own test file,
restated for AND/OR: plain AI read-direction and write-direction
traps for both mnemonics, a DI-form computed-address trap for AND, a
PCDI-form computed-address trap for OR, and even-address non-
interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (77 test executables including
`test_cpu_address_error_and_or` itself).
