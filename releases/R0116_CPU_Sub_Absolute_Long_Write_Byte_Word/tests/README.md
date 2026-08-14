# Tests — R0116

`tests/machine/test_cpu_sub.c` is extended in place. 24 new test
functions (12 per size) were added under the `/* =====================
SUB.B Dn,(xxx).L (R0116) ===================== */` and
`/* ===================== SUB.W Dn,(xxx).L (R0116) =====================
*/` section headers, registered in `main()`, and the header printf
string was updated to mention R0116.

New helpers: `sub_b_dn_al_opcode(unsigned src)`, `sub_w_dn_al_opcode(unsigned
src)`.

No other test file in `tests/machine/` was modified by this Release.

All 24 tests passed on the first full build/test run — zero
test-authoring bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
