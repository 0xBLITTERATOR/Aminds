# Tests — R0104

`tests/machine/test_cpu_clr.c` is extended in place with new `CLR.B
Dn (R0104)` and `CLR.W Dn (R0104)` sections (7 new test functions, 42
new checks). `tests/machine/test_cpu_not.c` is extended in place with
new `NOT.B Dn (R0104)` and `NOT.W Dn (R0104)` sections (9 new test
functions, 44 new checks).

New helpers: `clr_b_opcode`/`clr_w_opcode` (in `test_cpu_clr.c`),
`not_b_opcode`/`not_w_opcode` (in `test_cpu_not.c`).

No other test file in `tests/machine/` was modified by this Release.

## Legacy regression tests updated (not new bugs — an expected consequence of implementing what they tested for)

`test_clr_l_does_not_misdecode_size_variants` and
`test_not_l_does_not_misdecode_size_variants` (both from R0006)
originally asserted `AM_ERROR_OPCODE_NOT_IMPLEMENTED` for the byte/word
size variants, since those forms genuinely weren't implemented at the
time. This Release implements them, which makes the old assertion
false by design — caught immediately by the first verify run (4
failing checks). Both tests were updated in place to assert correct
decoding to each variant's own real effect instead, preserving their
own original purpose (confirming no misdecoding across size variants)
with a truthful assertion.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_clr
build/test_cpu_not
```
