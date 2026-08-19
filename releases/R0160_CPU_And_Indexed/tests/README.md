# Tests — R0160

`tests/machine/test_cpu_and.c` is extended in place. 25 new test
functions were added under the `/* ===================== AND.L
(d8,An,Xn),Dn (R0160) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0160.

New helpers: `ix_extension_word(unsigned index_is_an, unsigned
index_reg, unsigned index_is_long, int8_t disp8)`,
`and_l_ix_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 25 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
