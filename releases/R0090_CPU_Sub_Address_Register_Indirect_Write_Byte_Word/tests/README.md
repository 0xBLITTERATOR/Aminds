# Tests — R0090

`tests/machine/test_cpu_sub.c` is extended in place. 32 new test
functions were added under the `/* ===================== SUB.B
Dn,(An) (R0090) ===================== */` and `/* =====================
SUB.W Dn,(An) (R0090) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0090.

New helpers: `sub_b_dn_ai_opcode(unsigned src, unsigned dst_an)`,
`sub_w_dn_ai_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
