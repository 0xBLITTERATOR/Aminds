# Tests — R0205

`tests/machine/test_cpu_or.c` is extended in place. 20 new test
functions were added under the `/* ===================== OR.L
(d16,PC),Dn (R0205) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0205.

New helper: `or_l_pcdi_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 20 new tests passed
on the first full build/test run. The R0081/R0172 lesson (opcode word
placement must match a non-default `cpu.pc`) was applied from the
outset in `test_or_l_pcdi_dn_adds_negative_displacement`. Every
"poisoned register" literal was re-derived fresh for OR's own `|`
semantics rather than copy-adapted from AND's own `&` tests.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
