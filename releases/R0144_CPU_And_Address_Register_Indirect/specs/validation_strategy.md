# Validation Strategy — R0144

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 17 new test
functions (31 new checks, 144 total in the suite), covering:

- basic comparison-free AND value correctness;
- the address register left completely unchanged (no auto-modify);
- full isolation confirming every register except the destination is
  completely untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared (reused unchanged from R0016's own
  fixed-clear finding, re-confirmed with poisoned starting flags);
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role, in both privilege modes;
- the single fallible read tested via a directed failure;
- non-collision against AND.L Dn,Dn (R0016) and MULU.W's own
  opmode-011 shape (reusing the existing
  `OPCODE_AND_OPMODE_011_SHAPE` regression constant);
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 17 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
