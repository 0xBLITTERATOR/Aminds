# Tests — R0137

`tests/machine/test_cpu_cmp.c` is extended in place. 29 new test
functions were added under the `/* ===================== CMP.B
(xxx).L,Dn (R0137) ===================== */` and `.W` equivalent
section headers, registered in `main()`, and the header printf string
was updated to mention R0137.

New helpers: `cmp_b_al_opcode(unsigned dst)`,
`cmp_w_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 29 new tests passed
on the first full build/test run. The width-specific boundary
addresses for the effective-address-failure tests were deliberately
re-derived per size (see `specs/validation_strategy.md`) rather than
reused from R0136's own `.L` template, learning from R0135's own
test-authoring lesson.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
