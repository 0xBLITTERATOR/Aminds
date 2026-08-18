# Tests — R0141

`tests/machine/test_cpu_cmp.c` is extended in place. 32 new test
functions were added under the `/* ===================== CMP.B
(d8,PC,Xn),Dn (R0141) ===================== */` and `.W` equivalent
section headers, registered in `main()`, and the header printf string
was updated to mention R0141.

New helpers: `cmp_b_pcix_opcode(unsigned dst)`,
`cmp_w_pcix_opcode(unsigned dst)`, reusing the existing
`ix_extension_word()` helper unchanged.

No other test file in `tests/machine/` was modified by this Release.

An address-overlap issue was caught and fixed during authoring, BEFORE
the suite was ever built or run — see `specs/validation_strategy.md`
for the full account. The `does_not_misdecode_l_pcix_dn_shape` tests
initially used a zero displacement, which made the comparison
operand's own write coincide with the extension word's own address;
fixed by using a non-zero displacement (`0x10`). The suite passed all
32 new tests on its actual first build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
