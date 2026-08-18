# Validation Strategy — R0143

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 26 new test
functions (49 new checks, 1095 total in the suite), covering, per size
(byte then word):

- basic comparison value correctness, confirmed NEVER stored;
- byte width: low-byte-only usage, proven via a directed test with a
  poisoned high byte (`0xFF04`) that must not affect the comparison;
- word width: full 16-bit usage, proven via a directed equality test;
- full isolation confirming every register (including every address
  register — there is no base or index role at all) is completely
  untouched except flags;
- N/Z boundary conditions and a V/C boundary check;
- X confirmed NEVER touched;
- system byte unaffected;
- the SINGLE fallible read tested via a directed failure at each size;
- non-collision against CMP.L #imm,Dn (R0142), CMP.B/W (An),Dn
  (R0125), and — for word — the sibling `.B` shape from this same
  Release;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 26 new tests passed on the first full
build/test run.

## Milestone significance

This Release closes CMP's own Immediate mechanism and, with it, CMP's
own entire addressing-mode surface — all ten mechanisms, every size
CMP itself supports, its own single (comparison) direction throughout.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
