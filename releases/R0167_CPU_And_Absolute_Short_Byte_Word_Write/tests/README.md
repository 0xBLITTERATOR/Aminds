# Tests — R0167

`tests/machine/test_cpu_and.c` is extended in place. 39 new test
functions were added under the `/* ===================== AND.B
Dn,(xxx).W (R0167) ===================== */` and `/* =====================
AND.W Dn,(xxx).W (R0167) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0167.

New helpers: `and_b_dn_aw_opcode(unsigned src)`, `and_w_dn_aw_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 39 new tests passed
on the first full build/test run. The R0166 lesson (deriving out-of-
range addresses fresh per width, not copying by copy-paste from
another direction's own test) was explicitly applied.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
