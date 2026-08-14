# Tests — R0121

`tests/machine/test_cpu_sub.c` is extended in place. 20 new test
functions were added under the `/* ===================== SUB.L
#imm,Dn (R0121) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0121.

New helper: `sub_l_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 20 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
