# Tests — R0099

`tests/machine/test_cpu_sub.c` is extended in place. 26 new test
functions were added under the `/* ===================== SUB.L
(d16,An),Dn (R0099) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0099.

New helper: `sub_l_di_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

## Test-authoring bug found and fixed during Gate 4

`test_sub_l_di_dn_repeated_n_times_is_reproducible` initially asserted
`cpu_a.pc == 0x00000200u + 8u` with the message "pc advances by
exactly 2*N after N instructions" — copy-adapted from a Predecrement
template where each instruction is 2 bytes (no extension word).
Displacement's own instructions are 4 bytes each (opcode word plus one
16-bit displacement extension word), so after 4 instructions `pc`
should advance by `4*4 = 16`, not `2*4 = 8`. Fixed by correcting the
expected value to `0x00000200u + 16u` and the message to "pc advances
by exactly 4*N after N instructions (opcode + extension word each)",
matching ADD's own R0069 analogous test exactly. Caught by the verify
build itself before any freeze — not a defect in `handle_sub_l_di_dn`.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
