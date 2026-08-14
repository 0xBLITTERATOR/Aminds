# Tests — R0117

`tests/machine/test_cpu_sub.c` is extended in place. 20 new test
functions were added under the `/* ===================== SUB.L
(d16,PC),Dn (R0117) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0117.

New helper: `sub_l_pcdi_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

One test-authoring bug found and fixed during Gate 4 (D1/Memory
operand roles swapped in
`test_sub_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow`) —
see `specs/validation_strategy.md`.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
