# Validation Strategy — R0157

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 23 new test
functions (44 new checks, 889 total in the suite), covering:

- the AND result written back to the extension-word-derived effective
  address, with an explicit check that the base-alone address (a
  nonzero displacement) is never written to;
- the source register left completely unchanged;
- negative displacement, sign-extended to 32 bits before being added;
- the base address register left completely unchanged (no auto-modify
  side effect);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, in both privilege
  modes;
- the extension-word read failure (the FIRST fallible operation)
  leaves `pc` and every register untouched;
- the destination read failure (the SECOND fallible operation, after
  the extension word already succeeded) leaves `pc` and every register
  untouched;
- the destination write failure case (the THIRD fallible operation),
  documenting the shared-bounds-check finding;
- non-collision against AND.L (d16,An),Dn (R0156, opmode `010`), AND.L
  Dn,(An) (R0145, ea-mode `010`), AND.L Dn,Dn (R0016, mode `000`), and
  MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 23 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
