# Tests — R0209

`tests/machine/test_cpu_or.c` is extended in place. 21 new test
functions were added under the `/* ===================== OR.L
#imm,Dn (R0209) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0209.

New helper: `or_l_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 21 new tests passed
on the first full build/test run. Every "poisoned register" literal
was re-derived fresh for OR's own `|` semantics rather than
copy-adapted from AND's own `&` tests.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
