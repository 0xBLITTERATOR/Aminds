# Tests — R0110

`tests/machine/test_cpu_sub.c` is extended in place. 22 new test
functions were added under the `/* ===================== SUB.L
Dn,(xxx).W (R0110) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0110.

New helper: `sub_l_dn_aw_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

All 22 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
