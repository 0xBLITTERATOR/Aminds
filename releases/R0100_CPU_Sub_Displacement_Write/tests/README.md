# Tests — R0100

`tests/machine/test_cpu_sub.c` is extended in place. 25 new test
functions were added under the `/* ===================== SUB.L
Dn,(d16,An) (R0100) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0100.

New helper: `sub_l_dn_di_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

All 25 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
