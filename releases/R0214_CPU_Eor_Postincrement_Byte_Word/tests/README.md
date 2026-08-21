# Tests — R0214

`tests/machine/test_cpu_eor.c` is extended in place. 46 new test
functions were added under the `/* ===================== EOR.B
Dn,(An)+ (R0214) ===================== */` and `/* =====================
EOR.W Dn,(An)+ (R0214) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0214.

New helpers: `eor_b_dn_pi_opcode(unsigned dn, unsigned an)` and
`eor_w_dn_pi_opcode(unsigned dn, unsigned an)`, both reusing the file's
own pre-existing generic `eor_opcode(match, dn, ea)` builder.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 46 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_B_SHAPE`/
`OPCODE_CMPM_W_SHAPE` regression constants, plus fresh non-collision
checks against R0018's own EOR.B/W Dn,Dn, R0212's own EOR.B/W Dn,(An),
and R0213's own EOR.L Dn,(An)+.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
