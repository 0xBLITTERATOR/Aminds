# Tests — R0224

`tests/machine/test_cpu_eor.c` is extended in place. 42 new test
functions were added under the `/* ===================== EOR.B
Dn,(xxx).L (R0224) ===================== */` and `/* =====================
EOR.W Dn,(xxx).L (R0224) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0224.

New helpers: `eor_b_dn_al_opcode(unsigned src)` and
`eor_w_dn_al_opcode(unsigned src)` (single-operand, no An field, since
Absolute Long has no register operand at all).

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 42 new tests passed
on the first full build/test run. Misdecode checks reuse this file's
own pre-existing `OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_B_SHAPE`/
`OPCODE_CMPM_W_SHAPE` regression constants, plus genuine sibling-
mechanism adjacency checks against R0221's own EOR.L Dn,(xxx).W and
R0223's own EOR.L Dn,(xxx).L.

**With this Release, `test_cpu_eor.c` reaches 1012 total checks,
covering every one of EOR's own seven addressing-mode mechanisms at
every size EOR supports** — its own entire addressing-mode surface.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
