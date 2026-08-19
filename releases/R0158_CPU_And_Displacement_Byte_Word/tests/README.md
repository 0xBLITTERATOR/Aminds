# Tests — R0158

`tests/machine/test_cpu_and.c` is extended in place. 41 new test
functions were added under two section headers, `/* =====================
AND.B (d16,An),Dn (R0158) ===================== */` and `/* =====================
AND.W (d16,An),Dn (R0158) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0158.

New helpers: `and_b_di_opcode(unsigned dst, unsigned src_an)`,
`and_w_di_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 41 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
