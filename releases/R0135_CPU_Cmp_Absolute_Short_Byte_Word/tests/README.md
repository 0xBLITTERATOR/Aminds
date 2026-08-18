# Tests — R0135

`tests/machine/test_cpu_cmp.c` is extended in place. 29 new test
functions were added under the `/* ===================== CMP.B
(xxx).W,Dn (R0135) ===================== */` and `.W` equivalent
section headers, registered in `main()`, and the header printf string
was updated to mention R0135.

New helpers: `cmp_b_aw_opcode(unsigned dst)`,
`cmp_w_aw_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

**One test-authoring bug was caught and fixed during Gate 4** — see
`specs/validation_strategy.md` for the full account. The byte-size
effective-address-failure test initially used a 32-bit-read-shaped
poison address (`0x03FE`, reused uncritically from R0134's own `.L`
template) that was actually in-bounds for a single-byte read; fixed to
`0x0400`. This is the first test-authoring bug across the entire CMP
`<ea>` sequence (R0124-R0135).

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
