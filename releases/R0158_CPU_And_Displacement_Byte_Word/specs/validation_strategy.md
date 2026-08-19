# Validation Strategy — R0158

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 41 new test
functions (78 new checks, 967 total in the suite), covering:

- basic AND value correctness at each size, restricted to the narrow
  width, at the extension-word-derived effective address;
- the destination's stale upper bits preserved on write;
- negative displacement, sign-extended before being added, confirmed
  with a poison value at the base-alone address that must NOT be read;
- the base address register left completely unchanged (no auto-modify
  side effect at either size);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role: byte size in both
  privilege modes; word size in supervisor mode;
- the extension-word read failure (the FIRST fallible operation)
  leaves `pc` and every register untouched;
- the effective-address read failure (the SECOND fallible operation)
  leaves `pc` and every register untouched;
- non-collision against AND.L (d16,An),Dn (R0156, opmode `010`), AND.B/W
  (An),Dn (R0146, ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`),
  the sibling byte/word row at this same mechanism (cross-size), and
  MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size.

Zero test-authoring bugs — all 41 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
