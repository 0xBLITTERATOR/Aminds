# Tests — R0102

`tests/machine/test_cpu_sub.c` is extended in place. 42 new test
functions were added under the `/* ===================== SUB.B
Dn,(d16,An) (R0102) ===================== */` and `/* =====================
SUB.W Dn,(d16,An) (R0102) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0102.

New helpers: `sub_b_dn_di_opcode(unsigned src, unsigned dst_an)`,
`sub_w_dn_di_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

All 42 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
