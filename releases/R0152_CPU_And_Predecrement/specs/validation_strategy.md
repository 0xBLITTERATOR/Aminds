# Validation Strategy — R0152

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 19 new test
functions (39 new checks, 589 total in the suite), covering:

- basic AND value correctness;
- the address register decremented by exactly 4;
- decrement-then-read ordering, proven via a directed test placing
  different values at the original and the new (decremented)
  addresses — a poison value at the original address must NOT be read;
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role, in both privilege modes,
  including confirming the full `-4` decrement applies;
- the read failure (at the NEW, decremented address) leaves the
  address register untouched;
- non-collision against AND.L (An),Dn (R0144, ea-mode `010`), AND.L
  (An)+,Dn (R0148, ea-mode `011`), AND.L Dn,Dn (R0016, mode `000`),
  and MULU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 19 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
