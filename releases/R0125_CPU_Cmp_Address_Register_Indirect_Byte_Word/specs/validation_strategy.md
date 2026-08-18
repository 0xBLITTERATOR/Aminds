# Validation Strategy — R0125

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 41 new test
functions (20 byte, 21 word — one extra cross-size misdecode check for
the word form, 73 new checks, 228 total in the suite), covering per
size:

- basic comparison value correctness, confirmed NEVER stored (not to
  Dn, not to the address register);
- full isolation confirming EVERY register is completely untouched
  except flags;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X confirmed NEVER touched, in both directions;
- system byte unaffected;
- A7 aliasing in both privilege modes;
- the single fallible read tested;
- non-collision against CMP.L (An),Dn (R0124), CMP.B/W Dn,Dn (R0015),
  and (word form only) CMP.B (An),Dn's own cross-size non-collision;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 41 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
