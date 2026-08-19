# Tests — R0166

`tests/machine/test_cpu_and.c` is extended in place. 38 new test
functions were added under the `/* ===================== AND.B
(xxx).W,Dn (R0166) ===================== */` and `/* =====================
AND.W (xxx).W,Dn (R0166) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0166.

New helpers: `and_b_aw_opcode(unsigned dst)`, `and_w_aw_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

**ONE test-authoring bug found and fixed during Gate 4** — see
`specs/validation_strategy.md` for the full account (a stale "out of
range" address copied from the `.L`-direction test without
re-deriving it for byte width). Caught by 2 failing checks on the
actual first build/test run, fixed immediately, all 67 checks passed
on the re-run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_and
```
