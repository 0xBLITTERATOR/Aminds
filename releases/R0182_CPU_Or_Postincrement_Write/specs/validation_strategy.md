# Validation Strategy — R0182

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 19 new test
functions (38 new checks, 387 total in the suite), covering:

- basic OR value correctness, written back to memory;
- the address register left UNCHANGED at the moment of the operation,
  then correctly incremented by exactly 4 AFTER the write;
- full isolation confirming every other register (including the
  source Dn itself) is completely untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, in both privilege
  modes, including confirming the full `+4` increment applies (no A7
  exception at `.L` size);
- the destination read failure leaves the address register untouched;
- the destination write failure case, documenting the shared-bounds-
  check finding (a successful read always implies a successful write
  at the same address, in this project's own flat Memory model);
- non-collision against OR.L (An)+,Dn (R0181, opmode `010`) and OR.L
  Dn,(An) (R0178, ea-mode `010`) — explicitly distinguished from this
  Release's own new opmode-`100`/ea-mode-`011` row;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 19 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
