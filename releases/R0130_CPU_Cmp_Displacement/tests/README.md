# Tests — R0130

`tests/machine/test_cpu_cmp.c` is extended in place. 26 new test
functions were added under the `/* ===================== CMP.L
(d16,An),Dn (R0130) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0130.

New helper: `cmp_l_di_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 26 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
