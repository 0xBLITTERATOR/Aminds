# Tests — R0172

`tests/machine/test_cpu_and.c` is extended in place. 20 new test
functions were added under the `/* ===================== AND.L
(d16,PC),Dn (R0172) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0172.

New helper: `and_l_pcdi_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 20 new tests passed
on the first full build/test run. The R0081 lesson (opcode word
placement must match a non-default `cpu.pc`) was applied from the
outset in `test_and_l_pcdi_dn_adds_negative_displacement`.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
