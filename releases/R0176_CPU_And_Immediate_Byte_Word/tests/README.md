# Tests — R0176

`tests/machine/test_cpu_and.c` is extended in place. 35 new test
functions were added under the `/* ===================== AND.B
#imm,Dn (R0176) ===================== */` and `/* =====================
AND.W #imm,Dn (R0176) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0176.

New helpers: `and_b_imm_opcode(unsigned dst)`,
`and_w_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 35 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
