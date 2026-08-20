# Tests — R0203

`tests/machine/test_cpu_or.c` is extended in place. 39 new test
functions were added under the `/* ===================== OR.B
(xxx).L,Dn (R0203) ===================== */` and `/* =====================
OR.W (xxx).L,Dn (R0203) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0203.

New helpers: `or_b_al_opcode(unsigned dst)`, `or_w_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 39 new tests passed
on the first full build/test run. Every "poisoned register" literal
was re-derived fresh for OR's own `|` semantics rather than
copy-adapted from AND's own `&` tests, applying the lesson from
R0200's own three self-caught bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
