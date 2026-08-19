# Validation Strategy — R0171

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 40 new test
functions (74 new checks, 1740 total in the suite: 21 for
`AND.B Dn,(xxx).L`, 19 for `AND.W Dn,(xxx).L`), covering:

- the AND result written back to the address-word-given effective
  address;
- the source register left completely unchanged;
- high addresses (top bit of the low byte set) are NOT sign-extended
  at byte width either, reapplying R0168's/R0169's own finding;
- full isolation confirming every A register is completely untouched
  — no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the address-word read failure (the FIRST fallible operation), the
  destination read failure (the SECOND), and the destination write
  failure case (the THIRD, documenting the shared-bounds-check
  finding) — each with a freshly-derived out-of-range address
  (`0x0400`), applying the R0166 lesson;
- non-collision against AND.L (xxx).L,Dn (R0168, opmode `010`), AND.L
  Dn,(xxx).L (R0169, opmode `110`), AND.L Dn,(xxx).W (R0165, sub-mode
  `000`), AND.B/W Dn,Dn (R0019, mode `000`), MULU.W's own opmode-011
  shape, and (word direction only) this Release's own new byte-
  direction row;
- determinism and N-times-repeated reproducibility, with `pc`
  advancing by exactly `6*N`, confirming both CPU state and resulting
  memory state are byte-for-byte identical.

Zero test-authoring bugs — all 40 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
