# Tests — R0159

`tests/machine/test_cpu_and.c` is extended in place. 41 new test
functions were added under two section headers, `/* =====================
AND.B Dn,(d16,An) (R0159) ===================== */` and `/* =====================
AND.W Dn,(d16,An) (R0159) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0159.

New helpers: `and_b_dn_di_opcode(unsigned src, unsigned dst_an)`,
`and_w_dn_di_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 41 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
