# Tests — R0206

`tests/machine/test_cpu_or.c` is extended in place. 40 new test
functions were added under the `/* ===================== OR.B
(d16,PC),Dn (R0206) ===================== */` and `/* =====================
OR.W (d16,PC),Dn (R0206) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0206.

New helpers: `or_b_pcdi_opcode(unsigned dst)`, `or_w_pcdi_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 40 new tests passed
on the first full build/test run. Every "poisoned register" literal
was re-derived fresh for OR's own `|` semantics rather than
copy-adapted from AND's own `&` tests, continuing the discipline from
R0200.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
