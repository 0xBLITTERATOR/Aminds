# Tests — R0199

`tests/machine/test_cpu_or.c` is extended in place. 38 new test
functions were added under the `/* ===================== OR.B
(xxx).W,Dn (R0199) ===================== */` and `/* =====================
OR.W (xxx).W,Dn (R0199) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0199.

New helpers: `or_b_aw_opcode(unsigned dst)`, `or_w_aw_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 38 new tests passed
on the first full build/test run. The byte-direction and word-
direction "out of range address" boundary tests were each derived
fresh for their own access width rather than copied from the
`.L`-direction test, deliberately avoiding AND's own R0166
test-authoring bug in the equivalent category of test.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
