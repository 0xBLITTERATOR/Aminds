# Tests — R0098

`tests/machine/test_cpu_sub.c` is extended in place. 42 new test
functions were added under the `/* ===================== SUB.B
Dn,-(An) (R0098) ===================== */` and `/* =====================
SUB.W Dn,-(An) (R0098) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0098.

New helpers: `sub_b_dn_pd_opcode(unsigned src, unsigned dst_an)`,
`sub_w_dn_pd_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

All 42 tests passed on the first full build/test run — zero
test-authoring bugs, continuing R0097's own clean run (in contrast to
R0096's own two subtraction-operand-order mistakes).

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
