# Validation Strategy — R0126

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 22 new test
functions (43 new checks, 271 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored;
- the address register confirmed incremented by exactly 4, AFTER the
  read (a dedicated `reads_before_incrementing` test uses different
  values at the pre- and post-increment addresses to prove ordering);
- full isolation confirming every D register and every OTHER A
  register is completely untouched, while the address register used
  DOES advance;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X confirmed NEVER touched, in both directions;
- system byte unaffected;
- A7 aliasing in both privilege modes, with usp/ssp itself confirmed
  incremented;
- the single fallible read tested, confirming the address register is
  NOT incremented when it fails;
- non-collision against CMP.L (An),Dn (R0124), CMP.L Dn,Dn (R0012), and
  CMPA.L's own opmode-111 shape;
- determinism and N-times-repeated reproducibility (confirming the
  address register advances by 4*N across N repeated instructions).

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
