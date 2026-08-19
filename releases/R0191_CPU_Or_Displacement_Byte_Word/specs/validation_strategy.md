# Validation Strategy — R0191

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 43 new test
functions (78 new checks, 967 total in the suite), covering:

- basic OR value correctness at each size, restricted to the narrow
  width, computed at the effective address, not the base address
  register alone;
- the destination's stale upper bits preserved on write;
- a negative displacement sign-extended to 32 bits before being added;
- the base address register left completely unchanged;
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role: byte size in both
  privilege modes; word size in supervisor mode;
- two distinct fallible-read failure points at each size: the
  extension-word read itself, and the effective-address read after a
  successful extension-word read;
- non-collision against OR.L (d16,An),Dn (R0189, opmode `010`), OR.B/W
  (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`),
  the sibling byte/word row at this same mechanism (cross-size), and
  DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size.

Zero test-authoring bugs — all 43 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
