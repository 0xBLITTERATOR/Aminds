# Tests — R0107

`tests/machine/test_cpu_sub.c` is extended in place. 48 new test
functions (24 per size) were added under the `/* =====================
SUB.B (d8,An,Xn),Dn (R0107) ===================== */` and
`/* ===================== SUB.W (d8,An,Xn),Dn (R0107)
===================== */` section headers, registered in `main()`,
and the header printf string was updated to mention R0107.

New helpers: `sub_b_ix_opcode(unsigned dst, unsigned src_an)`,
`sub_w_ix_opcode(unsigned dst, unsigned src_an)`. `ix_extension_word()`
(added at R0105) is reused unchanged.

No other test file in `tests/machine/` was modified by this Release.

All 48 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
