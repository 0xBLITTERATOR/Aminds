# Tests — R0086

`tests/machine/test_cpu_add.c` is extended in place. 24 new test
functions were added under the `/* ===================== ADD.B
#imm,Dn (R0086) ===================== */` and `/* =====================
ADD.W #imm,Dn (R0086) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0086.

New helpers: `add_b_imm_opcode(unsigned dst)`,
`add_w_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release,
including `tests/machine/test_cpu_move.c`, which has now been
unchanged for twenty-nine consecutive Releases.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_add
```
