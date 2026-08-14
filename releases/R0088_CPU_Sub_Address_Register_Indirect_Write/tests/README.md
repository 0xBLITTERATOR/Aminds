# Tests — R0088

`tests/machine/test_cpu_sub.c` is extended in place. 23 new test
functions were added under the `/* ===================== SUB.L
Dn,(An) (R0088) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0088.

New helper: `sub_l_dn_ai_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
