# Tests — R0131

`tests/machine/test_cpu_cmp.c` is extended in place. 36 new test
functions were added under the `/* ===================== CMP.B
(d16,An),Dn (R0131) ===================== */` and `/* =====================
CMP.W (d16,An),Dn (R0131) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0131.

New helpers: `cmp_b_di_opcode(unsigned dst, unsigned src_an)`,
`cmp_w_di_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 36 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
