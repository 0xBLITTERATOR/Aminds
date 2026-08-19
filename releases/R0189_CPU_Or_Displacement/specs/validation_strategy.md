# Validation Strategy — R0189

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 22 new test
functions (44 new checks, 845 total in the suite), covering:

- basic OR value correctness at the effective address, not the base
  address register alone;
- a positive displacement (top bit clear) added correctly;
- a negative displacement (top bit set) sign-extended to 32 bits
  before being added, correctly subtracting from the base;
- a zero displacement fetches from the base address register's own
  value alone (same effective address as Address Register Indirect at
  this particular displacement, but a genuinely different mechanism
  that always fetches the extension word);
- the base address register left completely unchanged (no
  auto-modifying side effect);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role, in both privilege modes;
- two distinct fallible-read failure points: the extension-word read
  itself, and the effective-address read after a successful extension-
  word read (nothing commits until both succeed);
- non-collision against OR.L (An),Dn (R0177, ea-mode `010`), OR.L
  (An)+,Dn (R0181, ea-mode `011`), OR.L -(An),Dn (R0185, ea-mode
  `100`), OR.L Dn,Dn (R0016, mode `000`), and DIVU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
