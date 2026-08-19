# Tests — R0163

`tests/machine/test_cpu_and.c` is extended in place. 48 new test
functions were added under the `/* ===================== AND.B
Dn,(d8,An,Xn) (R0163) ===================== */` and `/* =====================
AND.W Dn,(d8,An,Xn) (R0163) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0163.

New helpers: `and_b_dn_ix_opcode(unsigned src, unsigned dst_an)`,
`and_w_dn_ix_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 48 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
