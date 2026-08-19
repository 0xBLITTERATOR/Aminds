# Tests — R0171

`tests/machine/test_cpu_and.c` is extended in place. 40 new test
functions were added under the `/* ===================== AND.B
Dn,(xxx).L (R0171) ===================== */` and `/* =====================
AND.W Dn,(xxx).L (R0171) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0171.

New helpers: `and_b_dn_al_opcode(unsigned src)`, `and_w_dn_al_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 40 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
