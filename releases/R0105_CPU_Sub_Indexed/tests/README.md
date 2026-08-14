# Tests — R0105

`tests/machine/test_cpu_sub.c` is extended in place. 26 new test
functions were added under the `/* ===================== SUB.L
(d8,An,Xn),Dn (R0105) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0105.

New helpers: `ix_extension_word(index_is_an, index_reg, index_is_long,
disp8)`, `sub_l_ix_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

All 26 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
