# Tests — R0210

`tests/machine/test_cpu_or.c` is extended in place. 36 new test
functions were added under the `/* ===================== OR.B
#imm,Dn (R0210) ===================== */` and `/* =====================
OR.W #imm,Dn (R0210) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0210.

New helpers: `or_b_imm_opcode(unsigned dst)`, `or_w_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 36 new tests passed
on the first full build/test run. Every "poisoned register" literal
was re-derived fresh for OR's own `|` semantics rather than
copy-adapted from AND's own `&` tests.

This is the project's own FINAL test extension for OR's own
addressing-mode surface — `test_cpu_or.c` now covers all ten
mechanisms, every size each supports.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
