# Tests — R0193

`tests/machine/test_cpu_or.c` is extended in place. 24 new test
functions were added under the `/* ===================== OR.L
(d8,An,Xn),Dn (R0193) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0193.

New helpers: `ix_extension_word(unsigned index_is_an, unsigned
index_reg, unsigned index_is_long, int8_t disp8)`,
`or_l_ix_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 24 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
