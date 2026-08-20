# Tests — R0201

`tests/machine/test_cpu_or.c` is extended in place. 19 new test
functions were added under the `/* ===================== OR.L
(xxx).L,Dn (R0201) ===================== */` section header,
registered in `main()`, and the header printf string was updated to
mention R0201.

New helper: `or_l_al_opcode(unsigned dst)`.

No other test file in `tests/machine/` was modified by this Release.

Zero test-authoring bugs found during Gate 4 — all 19 new tests passed
on the first full build/test run. Every "starting register value"
literal was derived fresh for OR's own `|` semantics (using
`0x00000000` where AND's own equivalent test used `0xFFFFFFFF`),
applying the lesson from R0200's own three self-caught bugs.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
