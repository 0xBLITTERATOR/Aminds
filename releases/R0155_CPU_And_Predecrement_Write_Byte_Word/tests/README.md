# Tests — R0155

`tests/machine/test_cpu_and.c` is extended in place. 41 new test
functions were added under two section headers, `/* =====================
AND.B Dn,-(An) (R0155) ===================== */` and `/* =====================
AND.W Dn,-(An) (R0155) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0155.

New helpers: `and_b_dn_pd_opcode(unsigned src, unsigned dst_an)`,
`and_w_dn_pd_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs — this Release directly applied the lesson
from R0154's own bug (both `repeated_n_times_is_reproducible` tests
pre-set memory at every address the predecrement sequence visits, not
just the final one). All 41 new tests passed on the first full
build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
