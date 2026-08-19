# Tests — R0192

`tests/machine/test_cpu_or.c` is extended in place. 46 new test
functions were added under two section headers, `/* =====================
OR.B Dn,(d16,An) (R0192) ===================== */` and `/* =====================
OR.W Dn,(d16,An) (R0192) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0192.

New helpers: `or_b_dn_di_opcode(unsigned src, unsigned dst_an)`,
`or_w_dn_di_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 46 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
