# Tests — R0170

`tests/machine/test_cpu_and.c` is extended in place. 38 new test
functions were added under the `/* ===================== AND.B
(xxx).L,Dn (R0170) ===================== */` and `/* =====================
AND.W (xxx).L,Dn (R0170) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0170.

New helpers: `and_b_al_opcode(unsigned dst)`, `and_w_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 38 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
