# Tests — R0142

`tests/machine/test_cpu_cmp.c` is extended in place. 16 new test
functions were added under the `/* ===================== CMP.L
#imm,Dn (R0142) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0142.

New helper: `cmp_l_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 16 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
