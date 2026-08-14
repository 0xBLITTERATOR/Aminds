# Tests — R0091

`tests/machine/test_cpu_sub.c` is extended in place. 21 new test
functions were added under the `/* ===================== SUB.L
(An)+,Dn (R0091) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0091.

New helper: `sub_l_pi_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
