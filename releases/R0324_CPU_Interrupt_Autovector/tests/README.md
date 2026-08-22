# R0324 — Test Contribution

**New file:** `tests/machine/test_cpu_interrupt.c`, 73 checks across 14
test functions, written before any implementation code per Manifest
Sec 5.1/5.5. Covers the full boundary recognition matrix (including
`7/7` explicitly marked as the only row exercising the nonmaskable
clause, non-redundant with `6/7`), the pushed SR containing a
NON-ZERO pre-interrupt mask, the final SR asserted field-by-field with
all five CCR bits preserved, `out_taken` on both paths, vector
addresses for all seven levels, `pc` pushed with no adjustment,
argument validation, failure propagation (vector-read failure,
first-write failure, and second-write failure — the last one a test
beyond the required list, confirming the disclosed partial-frame
behavior is genuinely inherited, not merely claimed in prose), and an
RTE round trip restoring a non-zero prior mask. All 73 checks passed
on the first run — no test-authoring bug found or corrected.

No pre-existing test file required correction for this Release. Two
already-frozen tests (`test_cpu_exception.c:126-139`,
`test_cpu_trap.c:94-113`) that assert `am_cpu_raise_exception`
preserves the interrupt mask continue to pass unmodified, confirming
the composition this Release depends on remains valid.
