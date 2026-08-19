# Validation Strategy — R0145

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 19 new test
functions (37 new checks, 181 total in the suite), covering:

- the AND result correctly written back to Memory at the same address;
- the source data register left completely unchanged (it is never a
  write target for this direction);
- the address register left completely unchanged (no auto-modify);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, in both privilege
  modes;
- the destination READ failure tested via a directed failure;
- the shared-bounds-check finding recorded explicitly: a successful
  destination read always implies a successful destination write in
  this project's own flat Memory model, so no genuinely separate
  write-only failure case exists (reused from ADD's own R0060
  finding);
- non-collision against AND.L (An),Dn (R0144), AND.L Dn,Dn (R0016),
  and MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility, confirmed across
  BOTH cpu state and resulting memory state.

Zero test-authoring bugs — all 19 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
