# Validation Strategy — R0163

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 48 new test
functions (91 new checks, 1311 total in the suite: 25 for
`AND.B Dn,(d8,An,Xn)`, 23 for `AND.W Dn,(d8,An,Xn)`), covering:

- the AND result written back to the base+index+displacement effective
  address, with an explicit check that the base-alone address (index
  and displacement both nonzero) is never written to;
- the source register left completely unchanged;
- an address register used as the index (byte direction);
- both the base and index address registers left completely unchanged
  (no auto-modify side effect);
- full isolation confirming every other register is completely
  untouched, including the index register override;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the base role (user mode + supervisor mode,
  byte direction) and the index role (user mode + supervisor mode,
  byte direction), with supervisor-mode-only re-confirmation at the
  word direction, per AND's own established economy;
- the extension-word read failure (the FIRST fallible operation), the
  destination read failure (the SECOND), and the destination write
  failure case (the THIRD, documenting the shared-bounds-check
  finding) — all three failure points explicitly exercised;
- non-collision against AND.L Dn,(d8,An,Xn) (R0161, opmode `110`),
  AND.L Dn,(An) (R0145, ea-mode `010`), AND.L Dn,Dn (R0016, mode
  `000`), MULU.W's own opmode-011 shape, and (word direction only)
  this Release's own new byte-direction row;
- determinism and N-times-repeated reproducibility, confirming both
  CPU state and resulting memory state are byte-for-byte identical.

Zero test-authoring bugs — all 48 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
