# Tests — R0162

`tests/machine/test_cpu_and.c` is extended in place. 43 new test
functions were added under the `/* ===================== AND.B
(d8,An,Xn),Dn (R0162) ===================== */` and `/* =====================
AND.W (d8,An,Xn),Dn (R0162) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0162.

New helpers: `and_b_ix_opcode(unsigned dst, unsigned src_an)`,
`and_w_ix_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 43 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
