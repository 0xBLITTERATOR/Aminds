# Tests — R0173

`tests/machine/test_cpu_and.c` is extended in place. 24 new test
functions were added under the `/* ===================== AND.L
(d8,PC,Xn),Dn (R0173) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0173.

New helper: `and_l_pcix_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

One test-authoring bug found and fixed during Gate 4 — see
`../specs/validation_strategy.md` and the Release Document's own
Section 9. All 24 new tests passed after the fix.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
