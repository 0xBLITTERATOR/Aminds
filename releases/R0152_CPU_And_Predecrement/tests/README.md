# Tests — R0152

`tests/machine/test_cpu_and.c` is extended in place. 19 new test
functions were added under the `/* ===================== AND.L
-(An),Dn (R0152) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0152.

New helper: `and_l_pd_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 19 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
