# Tests — R0087

`tests/machine/test_cpu_sub.c` is extended in place. 20 new test
functions were added under the `/* ===================== SUB.L
(An),Dn (R0087) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0087.

New helper: `sub_l_ai_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
