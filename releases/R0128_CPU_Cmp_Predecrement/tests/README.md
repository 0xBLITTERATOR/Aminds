# Tests — R0128

`tests/machine/test_cpu_cmp.c` is extended in place. 22 new test
functions were added under the `/* ===================== CMP.L
-(An),Dn (R0128) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0128.

New helper: `cmp_l_pd_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 22 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
