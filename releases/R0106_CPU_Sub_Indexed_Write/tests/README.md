# Tests — R0106

`tests/machine/test_cpu_sub.c` is extended in place. 26 new test
functions were added under the `/* ===================== SUB.L
Dn,(d8,An,Xn) (R0106) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0106.

New helper: `sub_l_dn_ix_opcode(unsigned src, unsigned dst_an)`.
`ix_extension_word()` (added at R0105) is reused unchanged.

No other test file in `tests/machine/` was modified by this Release.

All 26 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
