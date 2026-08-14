# Tests — R0111

`tests/machine/test_cpu_sub.c` is extended in place. 38 new test
functions (19 per size) were added under the `/* =====================
SUB.B (xxx).W,Dn (R0111) ===================== */` and
`/* ===================== SUB.W (xxx).W,Dn (R0111) =====================
*/` section headers, registered in `main()`, and the header printf
string was updated to mention R0111.

New helpers: `sub_b_aw_opcode(unsigned dst)`, `sub_w_aw_opcode(unsigned
dst)`.

No other test file in `tests/machine/` was modified by this Release.

All 38 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
