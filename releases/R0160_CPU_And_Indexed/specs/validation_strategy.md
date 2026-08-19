# Validation Strategy — R0160

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 25 new test
functions (42 new checks, 1097 total in the suite), covering:

- basic AND value correctness at the base+index+displacement effective
  address;
- a data register used as a word-sized index, confirming upper garbage
  bits are discarded and only the low 16 bits are sign-extended;
- an address register used as the index (not just data registers);
- an 8-bit negative displacement correctly subtracting from the base;
- the base address register left completely unchanged (no auto-modify
  side effect);
- full isolation confirming every other register is completely
  untouched, including the index register override;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed independently at BOTH roles: as the base (no
  effect, since Indexed has no auto-modify) and as the index (both
  privilege modes);
- the extension-word read failure (the FIRST fallible operation)
  leaves `pc` and every register untouched;
- the effective-address read failure (the SECOND fallible operation)
  leaves `pc` and every register untouched;
- non-collision against AND.L (An),Dn (R0144, ea-mode `010`), AND.L
  (d16,An),Dn (R0156, ea-mode `101`), AND.L Dn,Dn (R0016, mode `000`),
  and MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 25 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
