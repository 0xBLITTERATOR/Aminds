# Tests — R0215

`tests/machine/test_cpu_eor.c` is extended in place. 22 new test
functions were added under the `/* ===================== EOR.L
Dn,-(An) (R0215) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0215.

New helper: `eor_l_dn_pd_opcode(unsigned dn, unsigned an)`, reusing the
file's own pre-existing generic `eor_opcode(match, dn, ea)` builder.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 22 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_L_SHAPE`
regression constants, plus fresh non-collision checks against R0017's
own EOR.L Dn,Dn, R0211's own EOR.L Dn,(An), and R0213's own EOR.L
Dn,(An)+.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
