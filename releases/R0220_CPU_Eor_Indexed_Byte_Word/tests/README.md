# Tests — R0220

`tests/machine/test_cpu_eor.c` is extended in place. 49 new test
functions were added under the `/* ===================== EOR.B
Dn,(d8,An,Xn) (R0220) ===================== */` and `/* =====================
EOR.W Dn,(d8,An,Xn) (R0220) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0220.

New helpers: `eor_b_dn_ix_opcode(unsigned dn, unsigned an)` and
`eor_w_dn_ix_opcode(unsigned dn, unsigned an)`, both reusing the
file's own pre-existing generic `eor_opcode(match, dn, ea)` builder
and the `ix_extension_word` helper added at R0219.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 49 new tests passed
on the first full build/test run. Both `repeated_n_times_is_reproducible`
tests apply the fixed-address lesson from R0217/R0219 directly.
Misdecode checks reuse this file's own pre-existing
`OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_B_SHAPE`/`OPCODE_CMPM_W_SHAPE`
regression constants.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
