# Validation Strategy — R0170

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 38 new test
functions (68 new checks, 1666 total in the suite: 20 for
`AND.B (xxx).L,Dn`, 18 for `AND.W (xxx).L,Dn`), covering:

- basic value computation, restricted to the low byte/word;
- the destination's stale upper bits preserved on the narrow write;
- high addresses (top bit of the low byte set) are NOT sign-extended
  at byte width either, reapplying R0168's own finding;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the address-word read failure (the FIRST fallible operation) and the
  source read failure (the SECOND fallible operation) both leave `pc`
  and every register untouched;
- non-collision against AND.L (xxx).L,Dn (R0168, opmode `010`), AND.L
  (xxx).W,Dn (R0164, sub-mode `000`), AND.B/W (An),Dn (R0146, ea-mode
  `010`), AND.B/W Dn,Dn (R0019, mode `000`), MULU.W's own opmode-011
  shape, and (word direction only) this Release's own new byte-
  direction row;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `6*N`.

Zero test-authoring bugs — all 38 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
