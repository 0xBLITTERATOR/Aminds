# Validation Strategy — R0198

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 21 new test
functions (39 new checks, 1385 total in the suite), covering:

- the OR result written back to the extension-word-given effective
  address;
- the source register left completely unchanged;
- sign-extension of high addresses, reapplying R0197's own read-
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
- non-collision against OR.L (xxx).W,Dn (R0197, opmode `010`), OR.L
  Dn,(An) (R0178, ea-mode `010`), OR.L Dn,Dn (R0016, mode `000`), and
  DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility, confirming both
  CPU state and resulting memory state are byte-for-byte identical.

No A7-aliasing tests — NOT APPLICABLE by construction, since there is
no register operand.

Zero test-authoring bugs — all 21 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
