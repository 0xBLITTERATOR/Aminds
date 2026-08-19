# Validation Strategy — R0156

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 24 new test
functions (44 new checks, 845 total in the suite), covering:

- basic AND value correctness at the extension-word-derived effective
  address, not the base register alone;
- positive displacement (top bit clear) added correctly;
- negative displacement, sign-extended to 32 bits before being added,
  confirmed with a poison value at the base-alone address that must
  NOT be read;
- zero displacement behaves identically to plain indirect addressing,
  while being framed as a genuinely different mechanism (always fetches
  a second word);
- the base address register left completely unchanged (no auto-modify
  side effect);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role, in both privilege modes;
- the extension-word read failure (the FIRST fallible read) leaves
  `pc` and every register untouched;
- the effective-address read failure (the SECOND fallible read, after
  the extension word already succeeded) leaves `pc` and every register
  untouched — nothing commits until BOTH reads succeed;
- non-collision against AND.L (An),Dn (R0144, ea-mode `010`), AND.L
  (An)+,Dn (R0148, ea-mode `011`), AND.L -(An),Dn (R0152, ea-mode
  `100`), AND.L Dn,Dn (R0016, mode `000`), and MULU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 24 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
