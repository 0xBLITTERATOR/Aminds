# Tests — R0124

`tests/machine/test_cpu_cmp.c` is extended in place. 20 new test
functions were added under the `/* ===================== CMP.L
(An),Dn (R0124) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0124.

New helper: `cmp_l_ai_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 20 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
