# Tests — R0138

`tests/machine/test_cpu_cmp.c` is extended in place. 17 new test
functions were added under the `/* ===================== CMP.L
(d16,PC),Dn (R0138) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0138.

New helper: `cmp_l_pcdi_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 17 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
