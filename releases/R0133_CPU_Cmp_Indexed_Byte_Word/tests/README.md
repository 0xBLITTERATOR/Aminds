# Tests — R0133

`tests/machine/test_cpu_cmp.c` is extended in place. 34 new test
functions were added under the `/* ===================== CMP.B
(d8,An,Xn),Dn (R0133) ===================== */` and `.W` equivalent
section headers, registered in `main()`, and the header printf string
was updated to mention R0133.

New helpers: `cmp_b_ix_opcode(unsigned dst, unsigned src_an)`,
`cmp_w_ix_opcode(unsigned dst, unsigned src_an)` (reusing R0132's own
`ix_extension_word()` helper unchanged).

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 34 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
