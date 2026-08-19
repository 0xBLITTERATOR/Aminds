# Tests — R0165

`tests/machine/test_cpu_and.c` is extended in place. 20 new test
functions were added under the `/* ===================== AND.L
Dn,(xxx).W (R0165) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0165.

New helper: `and_l_dn_aw_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 20 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
