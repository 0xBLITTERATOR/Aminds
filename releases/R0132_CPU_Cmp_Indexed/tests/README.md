# Tests — R0132

`tests/machine/test_cpu_cmp.c` is extended in place. 22 new test
functions were added under the `/* ===================== CMP.L
(d8,An,Xn),Dn (R0132) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0132.

New helpers: `ix_extension_word(unsigned index_is_an, unsigned
index_reg, unsigned index_is_long, int8_t disp8)`,
`cmp_l_ix_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 22 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
