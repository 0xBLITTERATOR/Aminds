# Tests — R0222

`tests/machine/test_cpu_eor.c` is extended in place. 41 new test
functions were added under the `/* ===================== EOR.B
Dn,(xxx).W (R0222) ===================== */` and `/* =====================
EOR.W Dn,(xxx).W (R0222) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0222.

New helpers: `eor_b_dn_aw_opcode(unsigned src)` and
`eor_w_dn_aw_opcode(unsigned src)` (single-operand, no An field, since
Absolute Short has no register operand at all).

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 41 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_B_SHAPE`/
`OPCODE_CMPM_W_SHAPE` regression constants.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
