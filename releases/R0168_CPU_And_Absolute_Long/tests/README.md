# Tests — R0168

`tests/machine/test_cpu_and.c` is extended in place. 18 new test
functions were added under the `/* ===================== AND.L
(xxx).L,Dn (R0168) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0168.

New helper: `and_l_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 18 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
