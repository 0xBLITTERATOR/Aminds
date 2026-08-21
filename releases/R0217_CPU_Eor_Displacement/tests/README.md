# Tests — R0217

`tests/machine/test_cpu_eor.c` is extended in place. 23 new test
functions were added under the `/* ===================== EOR.L
Dn,(d16,An) (R0217) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0217.

New helper: `eor_l_dn_di_opcode(unsigned dn, unsigned an)`, reusing the
file's own pre-existing generic `eor_opcode(match, dn, ea)` builder.

No other test file in `tests/machine/` was modified by this Release.

One test-authoring bug caught and fixed during Gate 4:
`test_eor_l_dn_di_repeated_n_times_is_reproducible` initially asserted
the post-loop memory value would settle to `0x00`, copying the
cancellation framing from Postincrement's/Predecrement's own
equivalent tests without accounting for Displacement's own lack of
auto-modify (all four loop iterations target the SAME fixed address
here, unlike the walking addresses at Postincrement/Predecrement) — an
even count of repeated XORs against the same fixed value at the same
fixed address cancels back to the ORIGINAL value (`0xFF`), not zero.
Caught on the first build/test run and corrected before freeze.
Misdecode checks reuse this file's own pre-existing
`OPCODE_CMPA_L_SHAPE`/`OPCODE_CMPM_L_SHAPE` regression constants.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_eor
```
