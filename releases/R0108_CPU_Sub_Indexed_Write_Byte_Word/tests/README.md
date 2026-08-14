# Tests — R0108

`tests/machine/test_cpu_sub.c` is extended in place. 46 new test
functions (23 per size) were added under the `/* =====================
SUB.B Dn,(d8,An,Xn) (R0108) ===================== */` and
`/* ===================== SUB.W Dn,(d8,An,Xn) (R0108)
===================== */` section headers, registered in `main()`,
and the header printf string was updated to mention R0108.

New helpers: `sub_b_dn_ix_opcode(unsigned src, unsigned dst_an)`,
`sub_w_dn_ix_opcode(unsigned src, unsigned dst_an)`. `ix_extension_word()`
(added at R0105) is reused unchanged.

No other test file in `tests/machine/` was modified by this Release.

All 46 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
