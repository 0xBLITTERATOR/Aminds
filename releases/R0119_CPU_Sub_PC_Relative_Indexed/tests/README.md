# Tests — R0119

`tests/machine/test_cpu_sub.c` is extended in place. 18 new test
functions were added under the `/* ===================== SUB.L
(d8,PC,Xn),Dn (R0119) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0119.

New helper: `sub_l_pcix_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 18 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
