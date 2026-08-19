# Validation Strategy — R0159

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 41 new test
functions (88 new checks, 1055 total in the suite), covering:

- basic AND value correctness at each size, written back to the
  extension-word-derived effective address, with an explicit check
  that the base-alone address (nonzero displacement) is never written
  to;
- a dedicated "does not clobber adjacent bytes" check at byte size;
- the source register left completely unchanged;
- the base address register left completely unchanged (no auto-modify
  side effect);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role: byte size in both
  privilege modes; word size in supervisor mode;
- the extension-word read failure (the FIRST fallible operation)
  leaves `pc` and every register untouched;
- the destination read failure (the SECOND fallible operation) leaves
  `pc` and every register untouched;
- the destination write failure case (the THIRD fallible operation),
  documenting the shared-bounds-check finding;
- non-collision against AND.L Dn,(d16,An) (R0157, opmode `110`),
  AND.B/W (d16,An),Dn (R0158, opmode `000`/`001`), AND.B/W Dn,(An)
  (R0147, ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`), the
  sibling byte/word row at this same mechanism (cross-size), and
  MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size.

Zero test-authoring bugs — all 41 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
