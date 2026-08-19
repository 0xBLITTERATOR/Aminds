# Tests — R0180

`tests/machine/test_cpu_or.c` is extended in place. 37 new test
functions were added under the `/* ===================== OR.B
Dn,(An) (R0180) ===================== */` and `.W` equivalent section
headers, registered in `main()`, and the header printf string was
updated to mention R0180.

New helpers: `or_b_dn_ai_opcode(unsigned src, unsigned dst_an)`,
`or_w_dn_ai_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 37 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
