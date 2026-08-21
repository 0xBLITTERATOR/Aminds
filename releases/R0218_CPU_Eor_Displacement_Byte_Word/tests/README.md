# Tests — R0218

`tests/machine/test_cpu_eor.c` is extended in place. 46 new test
functions were added under the `/* ===================== EOR.B
Dn,(d16,An) (R0218) ===================== */` and `/* =====================
EOR.W Dn,(d16,An) (R0218) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0218.

New helpers: `eor_b_dn_di_opcode(unsigned dn, unsigned an)` and
`eor_w_dn_di_opcode(unsigned dn, unsigned an)`, both reusing the file's
own pre-existing generic `eor_opcode(match, dn, ea)` builder.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 46 new tests passed
on the first full build/test run. The `repeated_n_times_is_reproducible`
tests apply the R0217 lesson directly (Displacement has no auto-modify,
so all loop iterations target the SAME fixed address). Misdecode
checks reuse this file's own pre-existing `OPCODE_CMPA_L_SHAPE`/
`OPCODE_CMPM_B_SHAPE`/`OPCODE_CMPM_W_SHAPE` regression constants.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
