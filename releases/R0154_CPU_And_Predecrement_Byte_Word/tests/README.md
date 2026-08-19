# Tests — R0154

`tests/machine/test_cpu_and.c` is extended in place. 41 new test
functions were added under two section headers, `/* =====================
AND.B -(An),Dn (R0154) ===================== */` and `/* =====================
AND.W -(An),Dn (R0154) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0154.

New helpers: `and_b_pd_opcode(unsigned dst, unsigned src_an)`,
`and_w_pd_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

**Two test-authoring bugs found and fixed** — see
`specs/validation_strategy.md` for full detail: both
`repeated_n_times_is_reproducible` tests (byte and word) only
pre-initialized the FINAL address a four-instruction predecrement
sequence reaches, not every address visited along the way. Fixed by
pre-writing the expected value at every visited address before the
first build.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
