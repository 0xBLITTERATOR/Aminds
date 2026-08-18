# Tests — R0140

`tests/machine/test_cpu_cmp.c` is extended in place. 18 new test
functions were added under the `/* ===================== CMP.L
(d8,PC,Xn),Dn (R0140) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0140.

New helper: `cmp_l_pcix_opcode(unsigned dst)`, reusing the existing
`ix_extension_word()` helper unchanged.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 18 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
