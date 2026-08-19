# Tests — R0161

`tests/machine/test_cpu_and.c` is extended in place. 25 new test
functions were added under the `/* ===================== AND.L
Dn,(d8,An,Xn) (R0161) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0161.

New helper: `and_l_dn_ix_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 25 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
