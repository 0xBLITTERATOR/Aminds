# Tests — R0097

`tests/machine/test_cpu_sub.c` is extended in place. 42 new test
functions were added under the `/* ===================== SUB.B
-(An),Dn (R0097) ===================== */` and `/* =====================
SUB.W -(An),Dn (R0097) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0097.

New helpers: `sub_b_pd_opcode(unsigned dst, unsigned src_an)`,
`sub_w_pd_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

All 42 tests passed on the first full build/test run — zero
test-authoring bugs, a contrast with R0096's own two subtraction-
operand-order mistakes, attributed to this Release's tests being
adapted from R0089's own already-SUB-native byte/word test set rather
than copy-adapted from ADD's own commutative test set.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
