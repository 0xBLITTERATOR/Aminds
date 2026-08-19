# Tests — R0197

`tests/machine/test_cpu_or.c` is extended in place. 18 new test
functions were added under the `/* ===================== OR.L
(xxx).W,Dn (R0197) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0197.

New helper: `or_l_aw_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 18 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
