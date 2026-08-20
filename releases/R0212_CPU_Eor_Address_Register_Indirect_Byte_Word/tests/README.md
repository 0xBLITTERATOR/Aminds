# Tests — R0212

`tests/machine/test_cpu_eor.c` is extended in place. 40 new test
functions were added under the `/* ===================== EOR.B
Dn,(An) (R0212) ===================== */` and `/* =====================
EOR.W Dn,(An) (R0212) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0212.

New helpers: `eor_b_dn_ai_opcode(unsigned dn, unsigned an)` and
`eor_w_dn_ai_opcode(unsigned dn, unsigned an)`, both reusing the file's
own pre-existing generic `eor_opcode(match, dn, ea)` builder.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 40 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_B_SHAPE`/
`OPCODE_CMPM_W_SHAPE` regression constants, first established at
R0017/R0018.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
