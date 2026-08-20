# Tests — R0200

`tests/machine/test_cpu_or.c` is extended in place. 40 new test
functions were added under the `/* ===================== OR.B
Dn,(xxx).W (R0200) ===================== */` and `/* =====================
OR.W Dn,(xxx).W (R0200) ===================== */` section headers,
registered in `main()`, and the header printf string was updated to
mention R0200.

New helpers: `or_b_dn_aw_opcode(unsigned src)`, `or_w_dn_aw_opcode(unsigned src)`.

No other test file in `tests/machine/` was modified by this Release.

**THREE test-authoring bugs found and fixed during Gate 4** — see
`specs/validation_strategy.md` for the full account (poisoned register
values of `0xFFFF` copy-adapted from AND's own `&`-semantics tests are
NOT safe identity values for OR's own `|` semantics; one further
assertion literal was simply miscopied). Caught by 3 failing checks on
the actual first build/test run, fixed immediately, all 71 new checks
passed on the re-run.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_or
```
