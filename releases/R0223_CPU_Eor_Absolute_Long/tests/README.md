# Tests — R0223

`tests/machine/test_cpu_eor.c` is extended in place. 22 new test
functions were added under the `/* ===================== EOR.L
Dn,(xxx).L (R0223) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0223.

New helper: `eor_l_dn_al_opcode(unsigned src)` (single-operand, no An
field, since Absolute Long has no register operand at all).

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 22 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_L_SHAPE`
regression constants, plus a genuine sibling-mechanism adjacency check
against R0221's own EOR.L Dn,(xxx).W.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
