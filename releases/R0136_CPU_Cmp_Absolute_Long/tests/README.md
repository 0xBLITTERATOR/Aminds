# Tests — R0136

`tests/machine/test_cpu_cmp.c` is extended in place. 17 new test
functions were added under the `/* ===================== CMP.L
(xxx).L,Dn (R0136) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0136.

New helper: `cmp_l_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 17 new tests passed
on the first full build/test run. The two fallible-read boundary
addresses were reused directly from ADD's own R0078 template
(`0x3FC`/`0x400`) rather than re-derived, avoiding a repeat of R0135's
own off-by-boundary mistake.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmp
```
