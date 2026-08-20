# Tests — R0211

`tests/machine/test_cpu_eor.c` is extended in place. 20 new test
functions were added under the `/* ===================== EOR.L
Dn,(An) (R0211) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0211.

New helper: `eor_l_dn_ai_opcode(unsigned dn, unsigned an)`, reusing the
file's own pre-existing generic `eor_opcode(match, dn, ea)` builder.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 20 new tests passed
on the first full build/test run. Two misdecode checks reuse this
file's own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_L_SHAPE`
regression constants, first established at R0017.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
