# Tests — R0146

`tests/machine/test_cpu_and.c` is extended in place. 36 new test
functions were added under the `/* ===================== AND.B
(An),Dn (R0146) ===================== */` and `.W` equivalent section
headers, registered in `main()`, and the header printf string was
updated to mention R0146.

New helpers: `and_b_ai_opcode(unsigned dst, unsigned src_an)`,
`and_w_ai_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

One `-Wparentheses` diagnostic was caught and fixed during authoring,
before the suite was ever built: `cpu_a.d[0] == 0xFFFF0000u | 0xFFFFu`
was flagged for `|` having lower precedence than `==`, causing the
check to always evaluate as intended by luck rather than by
correctness; simplified to the equivalent literal
`cpu_a.d[0] == 0xFFFFFFFFu` instead of adding parentheses, since the
fully-expanded literal is clearer at the call site. All 36 tests
passed on the actual first build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
