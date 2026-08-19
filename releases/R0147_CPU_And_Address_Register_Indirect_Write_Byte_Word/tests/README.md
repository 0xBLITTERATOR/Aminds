# Tests — R0147

`tests/machine/test_cpu_and.c` is extended in place. 38 new test
functions were added under the `/* ===================== AND.B
Dn,(An) (R0147) ===================== */` and `.W` equivalent section
headers, registered in `main()`, and the header printf string was
updated to mention R0147.

New helpers: `and_b_dn_ai_opcode(unsigned src, unsigned dst_an)`,
`and_w_dn_ai_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 38 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
