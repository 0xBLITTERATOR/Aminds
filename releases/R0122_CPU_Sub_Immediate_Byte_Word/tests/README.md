# Tests — R0122

`tests/machine/test_cpu_sub.c` is extended in place. 26 new test
functions were added under the `/* ===================== SUB.B
#imm,Dn (R0122) ===================== */` and `/* =====================
SUB.W #imm,Dn (R0122) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0122.

New helpers: `sub_b_imm_opcode(unsigned dst)`, `sub_w_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 26 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
