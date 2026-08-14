# Tests — R0118

`tests/machine/test_cpu_sub.c` is extended in place. 34 new test
functions were added under the `/* ===================== SUB.B
(d16,PC),Dn (R0118) ===================== */` and `/* =====================
SUB.W (d16,PC),Dn (R0118) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0118.

New helpers: `sub_b_pcdi_opcode(unsigned dst)`,
`sub_w_pcdi_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 34 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
