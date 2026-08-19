# Validation Strategy — R0181

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 19 new test
functions (37 new checks, 349 total in the suite), covering:

- basic OR value correctness;
- the address register incremented by exactly 4;
- read-then-increment ordering, proven via a directed test placing
  different values at the pre- and post-increment addresses;
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role, in both privilege modes,
  including confirming the full `+4` increment applies (no A7
  exception at `.L` size);
- the source read failure leaves the address register untouched;
- non-collision against OR.L (An),Dn (R0177), OR.L Dn,Dn (R0016), and
  DIVU.W's own opmode-011 shape (explicitly distinguished from this
  Release's own new ea-mode-011 row, a different 3-bit field);
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 19 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
