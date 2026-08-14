# Tests — R0092

`tests/machine/test_cpu_sub.c` is extended in place. 39 new test
functions were added under the `/* ===================== SUB.B
(An)+,Dn (R0092) ===================== */` and `/* =====================
SUB.W (An)+,Dn (R0092) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0092.

New helpers: `sub_b_pi_opcode(unsigned dst, unsigned src_an)`,
`sub_w_pi_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
