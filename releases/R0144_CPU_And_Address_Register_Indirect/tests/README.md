# Tests — R0144

`tests/machine/test_cpu_and.c` is extended in place. 17 new test
functions were added under the `/* ===================== AND.L
(An),Dn (R0144) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0144.

New helper: `and_l_ai_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 17 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
