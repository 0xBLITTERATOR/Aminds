# Validation Strategy — R0165

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 20 new test
functions (39 new checks, 1385 total in the suite), covering:

- the AND result written back to the extension-word-given effective
  address;
- the source register left completely unchanged;
- sign-extension of high addresses, reapplying R0164's own read-
  direction finding to the write direction, proven via a directed
  failure;
- the zero-address boundary case;
- full isolation confirming every D and A register except the
  destination Memory location is completely untouched — including
  every A register, since there is no register operand at all;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the extension-word read failure (the FIRST fallible operation), the
  destination read failure (the SECOND), and the destination write
  failure case (the THIRD, documenting the shared-bounds-check
  finding);
- non-collision against AND.L (xxx).W,Dn (R0164, opmode `010`), AND.L
  Dn,(An) (R0145, ea-mode `010`), AND.L Dn,Dn (R0016, mode `000`), and
  MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility, confirming both
  CPU state and resulting memory state are byte-for-byte identical.

No A7-aliasing tests — NOT APPLICABLE by construction, since there is
no register operand.

Zero test-authoring bugs — all 20 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
