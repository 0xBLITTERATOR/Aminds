# Tests — R0208

`tests/machine/test_cpu_or.c` is extended in place. 37 new test
functions were added under the `/* ===================== OR.B
(d8,PC,Xn),Dn (R0208) ===================== */` and `/* =====================
OR.W (d8,PC,Xn),Dn (R0208) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0208.

New helpers: `or_b_pcix_opcode(unsigned dst)`, `or_w_pcix_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 37 new tests passed
on the first full build/test run. R0207's own overlap-avoidance
discipline (target addresses deliberately clear of the
opcode/extension-word region) was applied proactively from the outset.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
