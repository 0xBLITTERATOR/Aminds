# Tests — R0125

`tests/machine/test_cpu_cmp.c` is extended in place. 41 new test
functions were added under the `/* ===================== CMP.B
(An),Dn (R0125) ===================== */` and `/* =====================
CMP.W (An),Dn (R0125) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0125.

New helpers: `cmp_b_ai_opcode(unsigned dst, unsigned src_an)`,
`cmp_w_ai_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 41 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
