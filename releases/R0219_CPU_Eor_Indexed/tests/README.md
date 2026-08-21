# Tests — R0219

`tests/machine/test_cpu_eor.c` is extended in place. 25 new test
functions were added under the `/* ===================== EOR.L
Dn,(d8,An,Xn) (R0219) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0219.

New helpers: `eor_l_dn_ix_opcode(unsigned dn, unsigned an)`, reusing
the file's own pre-existing generic `eor_opcode(match, dn, ea)`
builder, and `ix_extension_word(unsigned index_is_an, unsigned
index_reg, unsigned index_is_long, int8_t disp8)`, newly added to this
file (mirroring `test_cpu_and.c`'s own equivalent helper) to build the
brief extension word.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 25 new tests passed
on the first full build/test run. The `repeated_n_times_is_reproducible`
test applies the R0217 lesson directly (Indexed has no auto-modify, so
all loop iterations target the SAME fixed address). Misdecode checks
reuse this file's own pre-existing `OPCODE_CMPA_L_SHAPE`/
`OPCODE_CMPM_L_SHAPE` regression constants.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
