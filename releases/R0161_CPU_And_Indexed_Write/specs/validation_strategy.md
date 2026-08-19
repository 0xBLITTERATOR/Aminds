# Validation Strategy — R0161

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 25 new test
functions (47 new checks, 1144 total in the suite), covering:

- the AND result written back to the base+index+displacement effective
  address, with an explicit check that the base-alone address (index
  and displacement both nonzero) is never written to;
- the source register left completely unchanged;
- an address register used as the index (not just data registers);
- both the base and index address registers left completely unchanged
  (no auto-modify side effect);
- full isolation confirming every other register is completely
  untouched, including the index register override;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed independently at BOTH roles for the WRITE
  direction: as the base (no effect, since Indexed has no auto-modify)
  and as the index (both privilege modes);
- the extension-word read failure (the FIRST fallible operation)
  leaves `pc` and every register untouched;
- the destination read failure (the SECOND fallible operation) leaves
  `pc` and every register untouched;
- the destination write failure case (the THIRD fallible operation),
  documenting the shared-bounds-check finding;
- non-collision against AND.L (d8,An,Xn),Dn (R0160, opmode `010`),
  AND.L Dn,(An) (R0145, ea-mode `010`), AND.L Dn,Dn (R0016, mode
  `000`), and MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 25 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
