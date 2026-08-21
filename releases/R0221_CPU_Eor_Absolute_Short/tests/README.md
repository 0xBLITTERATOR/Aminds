# Tests — R0221

`tests/machine/test_cpu_eor.c` is extended in place. 21 new test
functions were added under the `/* ===================== EOR.L
Dn,(xxx).W (R0221) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0221.

New helper: `eor_l_dn_aw_opcode(unsigned src)` (single-operand, no An
field, since Absolute Short has no register operand at all).

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 21 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_L_SHAPE`
regression constants.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
