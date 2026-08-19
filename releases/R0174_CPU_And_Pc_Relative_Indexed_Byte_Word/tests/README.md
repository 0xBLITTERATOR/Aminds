# Tests — R0174

`tests/machine/test_cpu_and.c` is extended in place. 36 new test
functions were added under the `/* ===================== AND.B
(d8,PC,Xn),Dn (R0174) ===================== */` and `/* =====================
AND.W (d8,PC,Xn),Dn (R0174) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0174.

New helpers: `and_b_pcix_opcode(unsigned dst)`,
`and_w_pcix_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 36 new tests passed
on the first full build/test run. R0173's own overlap lesson (target
address must land clear of the opcode/extension-word region) was
applied proactively from the outset, both in the fixed-displacement
handler tests and in the computed-per-iteration-displacement repeated
tests.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
