# Tests — R0101

`tests/machine/test_cpu_sub.c` is extended in place. 42 new test
functions were added under the `/* ===================== SUB.B
(d16,An),Dn (R0101) ===================== */` and `/* =====================
SUB.W (d16,An),Dn (R0101) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0101.

New helpers: `sub_b_di_opcode(unsigned dst, unsigned src_an)`,
`sub_w_di_opcode(unsigned dst, unsigned src_an)`.

No other test file in `tests/machine/` was modified by this Release.

## Test-authoring bug found and fixed during Gate 4

`test_sub_b_di_dn_v_set_c_set_positive_minus_negative_overflow` and
its word-size sibling initially set `cpu.d[1] = 0xFFu` (interpreted as
the destination, "-1") and Memory to `0x7Fu` (largest positive) —
backwards relative to the established pattern where the destination
holds the positive value and Memory holds -1. Since the handler
computes `result = D1 - Memory`, this produced `0xFF - 0x7F = 0x80`
with C clear (255 is not unsigned-less-than 127), not the intended
overflow/borrow case. Caught by the first full verify run (4 failing
checks: V and C on both sizes). Fixed by swapping the literals to
match R0097's own analogous test exactly. Neither `handle_sub_b_di_dn`
nor `handle_sub_w_di_dn` had a defect.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
