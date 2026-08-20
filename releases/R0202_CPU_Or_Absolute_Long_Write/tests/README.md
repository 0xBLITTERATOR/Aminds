# Tests — R0202

`tests/machine/test_cpu_or.c` is extended in place. 22 new test
functions were added under the `/* ===================== OR.L
Dn,(xxx).L (R0202) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0202.

New helper: `or_l_dn_al_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 22 new tests passed
on the first full build/test run, continuing the discipline of
deriving fresh OR-correct literals established at R0201.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
