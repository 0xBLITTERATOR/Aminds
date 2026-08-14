# Tests — R0112

`tests/machine/test_cpu_sub.c` is extended in place. 40 new test
functions (20 per size) were added under the `/* =====================
SUB.B Dn,(xxx).W (R0112) ===================== */` and
`/* ===================== SUB.W Dn,(xxx).W (R0112) =====================
*/` section headers, registered in `main()`, and the header printf
string was updated to mention R0112.

New helpers: `sub_b_dn_aw_opcode(unsigned src)`, `sub_w_dn_aw_opcode(unsigned
src)`.

No other test file in `tests/machine/` was modified by this Release.

All 40 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
