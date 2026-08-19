# Tests — R0187

`tests/machine/test_cpu_or.c` is extended in place. 42 new test
functions were added under two section headers, `/* =====================
OR.B -(An),Dn (R0187) ===================== */` and `/* =====================
OR.W -(An),Dn (R0187) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0187.

New helpers: `or_b_pd_opcode(unsigned dst, unsigned src_an)`,
`or_w_pd_opcode(unsigned dst, unsigned src_an)`.

The `repeated_n_times_is_reproducible` tests (byte and word) reused
AND's own already-corrected R0154 template directly, pre-initializing
every address the four-instruction predecrement sequence visits along
the way, not just the final one — avoiding the two test-authoring bugs
R0154 itself caught and fixed.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 42 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
