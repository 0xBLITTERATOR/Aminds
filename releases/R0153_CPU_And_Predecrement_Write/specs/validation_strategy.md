# Validation Strategy — R0153

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 21 new test
functions (46 new checks, 635 total in the suite), covering:

- basic AND value correctness, written back to the new (decremented)
  address;
- a dedicated test proving BOTH the read and the write happen at the
  new address, with a poison value at the original address confirmed
  completely untouched;
- the source register left completely unchanged;
- the address register decremented by exactly 4, AFTER the write;
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, in both privilege
  modes, including the full `-4` decrement;
- the destination read failure (at the new, decremented address)
  leaves the address register untouched;
- the destination write failure case, documenting the shared-bounds-
  check finding;
- non-collision against AND.L -(An),Dn (R0152, opmode `010`), AND.L
  Dn,(An) (R0145, ea-mode `010`), AND.L Dn,(An)+ (R0149, ea-mode
  `011`), AND.L Dn,Dn (R0016, mode `000`), and MULU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 21 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
