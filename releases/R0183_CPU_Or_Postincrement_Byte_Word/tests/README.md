# Tests — R0183

`tests/machine/test_cpu_or.c` is extended in place. 41 new test
functions were added under two section headers, `/* =====================
OR.B (An)+,Dn (R0183) ===================== */` and `/* =====================
OR.W (An)+,Dn (R0183) ===================== */`, registered in
`main()`, and the header printf string was updated to mention R0183.

New helpers: `or_b_pi_opcode(unsigned dst, unsigned src_an)`,
`or_w_pi_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 41 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
