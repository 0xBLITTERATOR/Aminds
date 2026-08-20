# Tests — R0204

`tests/machine/test_cpu_or.c` is extended in place. 41 new test
functions were added under the `/* ===================== OR.B
Dn,(xxx).L (R0204) ===================== */` and `/* =====================
OR.W Dn,(xxx).L (R0204) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0204.

New helpers: `or_b_dn_al_opcode(unsigned src)`, `or_w_dn_al_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 41 new tests passed
on the first full build/test run. Every "poisoned register" literal
was re-derived fresh for OR's own `|` semantics rather than
copy-adapted from AND's own `&` tests, continuing the discipline from
R0200/R0201/R0202/R0203.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
