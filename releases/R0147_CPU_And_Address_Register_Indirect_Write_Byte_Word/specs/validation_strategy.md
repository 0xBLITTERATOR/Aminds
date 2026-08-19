# Validation Strategy — R0147

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 38 new test
functions (67 new checks, 312 total in the suite), covering, per size
(byte then word):

- the AND result correctly written back to Memory at the same address;
- a dedicated "does not clobber adjacent bytes" test, placing
  distinctive poison values immediately before and after the target
  address and confirming both survive untouched;
- the source data register left completely unchanged;
- the address register left completely unchanged (no auto-modify);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at the narrow width;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, split across the pair
  (user mode at byte, supervisor mode at word);
- the destination READ failure tested via a directed failure at each
  size;
- non-collision against AND.B/W (An),Dn (R0146), AND.L Dn,(An)
  (R0145), and AND.B/W Dn,Dn (R0019);
- determinism and N-times-repeated reproducibility, confirmed across
  BOTH cpu state and resulting memory state.

Zero test-authoring bugs — all 38 new tests passed on the first full
build/test run.

## Milestone significance

This Release completes Address Register Indirect at every size and
direction — the FIRST of AND's own ten mechanisms fully done.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
