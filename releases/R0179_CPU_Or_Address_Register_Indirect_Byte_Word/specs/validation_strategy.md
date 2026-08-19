# Validation Strategy — R0179

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 35 new test
functions (64 new checks, 245 total in the suite), covering, per size
(byte then word):

- basic OR value correctness, restricted to the narrow width;
- destination-upper-bits preservation;
- the address register left completely unchanged (no auto-modify);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at the narrow width;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role, split across the pair
  (user mode at byte, supervisor mode at word — both privilege modes
  covered across the two sizes, reusing R0177's own dual-mode finding
  rather than re-proving both modes at both sizes);
- the single fallible read tested via a directed failure;
- non-collision against OR.L (An),Dn (R0177), OR.B/W Dn,Dn (R0019),
  and — for word — the sibling `.B` shape from this same Release, and
  DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 35 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
