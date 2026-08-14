# Tests — R0085

`tests/machine/test_cpu_add.c` is extended in place (joint ownership
with R0010, R0013, and R0059-R0084), not forked. 20 new test functions
were added under the `/* ===================== ADD.L #imm,Dn (R0085)
===================== */` section header, registered in `main()`, and
the header printf string was updated to mention R0085.

A new helper, `add_l_imm_opcode(unsigned dst)`, was added alongside
the file's existing opcode-builder helpers.

No other test file in `tests/machine/` was modified by this Release,
including `tests/machine/test_cpu_move.c`, which has now been
unchanged for twenty-eight consecutive Releases.

Run via `cmake --build build --target verify`, or directly:

```
build/tests/machine/test_cpu_add
```
