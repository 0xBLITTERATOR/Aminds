# Validation Strategy — R0186

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 22 new test
functions (46 new checks, 635 total in the suite), covering:

- basic OR value correctness, written back to the new (decremented)
  address;
- a dedicated test proving BOTH the read and the write happen at the
  new (decremented) address, with a poison value at the original
  address confirmed completely untouched;
- the source register (Dn) completely unchanged — OR's own write
  direction never writes to Dn;
- the address register decremented by exactly 4, AFTER a successful
  write;
- full isolation confirming every other register is completely
  untouched, including the source register itself;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, in both privilege
  modes;
- the destination read failure leaves the address register untouched;
- the shared-bounds-check finding: a successful destination read
  always implies a successful destination write in this project's
  flat Memory model;
- non-collision against OR.L -(An),Dn (R0185, opmode `010`), OR.L
  Dn,(An) (R0178, ea-mode `010`), OR.L Dn,(An)+ (R0182, ea-mode
  `011`), OR.L Dn,Dn (R0016, mode `000`), and DIVU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility, confirmed for both
  CPU state and resulting Memory state.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
