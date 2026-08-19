# Tests — R0179

`tests/machine/test_cpu_or.c` is extended in place. 35 new test
functions were added under the `/* ===================== OR.B
(An),Dn (R0179) ===================== */` and `.W` equivalent section
headers, registered in `main()`, and the header printf string was
updated to mention R0179.

New helpers: `or_b_ai_opcode(unsigned dst, unsigned src_an)`,
`or_w_ai_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 35 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
