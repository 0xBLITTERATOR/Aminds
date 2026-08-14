# Tests — R0115

`tests/machine/test_cpu_sub.c` is extended in place. 28 new test
functions (14 per size) were added under the `/* =====================
SUB.B (xxx).L,Dn (R0115) ===================== */` and
`/* ===================== SUB.W (xxx).L,Dn (R0115) =====================
*/` section headers, registered in `main()`, and the header printf
string was updated to mention R0115.

New helpers: `sub_b_al_opcode(unsigned dst)`, `sub_w_al_opcode(unsigned
dst)`.

No other test file in `tests/machine/` was modified by this Release.

All 28 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
