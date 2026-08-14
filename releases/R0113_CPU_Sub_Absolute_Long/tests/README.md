# Tests — R0113

`tests/machine/test_cpu_sub.c` is extended in place. 20 new test
functions were added under the `/* ===================== SUB.L
(xxx).L,Dn (R0113) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0113.

New helper: `sub_l_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

One test-authoring bug found and fixed during Gate 4 (Memory/D0
starting values swapped in `test_sub_l_al_dn_repeated_n_times_is_reproducible`)
— see `specs/validation_strategy.md`.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
