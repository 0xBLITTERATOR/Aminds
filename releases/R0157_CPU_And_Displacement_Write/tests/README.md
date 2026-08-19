# Tests — R0157

`tests/machine/test_cpu_and.c` is extended in place. 23 new test
functions were added under the `/* ===================== AND.L
Dn,(d16,An) (R0157) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0157.

New helper: `and_l_dn_di_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 23 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
