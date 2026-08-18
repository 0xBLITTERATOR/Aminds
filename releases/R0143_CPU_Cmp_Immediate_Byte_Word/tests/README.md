# Tests — R0143

`tests/machine/test_cpu_cmp.c` is extended in place. 26 new test
functions were added under the `/* ===================== CMP.B
#imm,Dn (R0143) ===================== */` and `.W` equivalent section
headers, registered in `main()`, and the header printf string was
updated to mention R0143.

New helpers: `cmp_b_imm_opcode(unsigned dst)`,
`cmp_w_imm_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 26 new tests passed
on the first full build/test run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```

This Release brings `test_cpu_cmp` to 1095 checks, closing out CMP's
own addressing-mode surface entirely.
