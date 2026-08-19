# Tests — R0188

`tests/machine/test_cpu_or.c` is extended in place. 42 new test
functions were added under two section headers, `/* =====================
OR.B Dn,-(An) (R0188) ===================== */` and `/* =====================
OR.W Dn,-(An) (R0188) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0188.

New helpers: `or_b_dn_pd_opcode(unsigned src, unsigned dst_an)`,
`or_w_dn_pd_opcode(unsigned src, unsigned dst_an)`.

The `repeated_n_times_is_reproducible` tests (byte and word)
pre-initialize every address the four-instruction predecrement
sequence visits along the way, not just the final one — avoiding the
two test-authoring bugs AND's own R0154 caught and fixed.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 42 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
