# Validation Strategy — R0098

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 42 new test
functions (82 new checks, 870 total in the suite), covering, at each
of byte and word size:

- basic difference value correctness, with Memory (not Dn) receiving
  the result at the NEW (decremented) address;
- the decrement-before-access and write-back-only-on-success
  orderings;
- the address register decrement amount (byte: 1 for a non-A7
  register; word: always 2);
- the A7 byte-size predecrement exception, re-confirmed for the WRITE
  direction for the first time: confirmed in both user mode (usp) and
  supervisor mode (ssp) that A7 decrements by 2, not 1; the word-size
  test confirms explicitly that A7 needs no special case;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on the set path;
- system byte unaffected;
- the destination read failure leaves `cpu` completely unchanged
  (including the address register NOT being decremented);
- the shared-address-and-bounds-check fact that a successful
  destination read always implies a successful destination write in
  this project's own flat Memory model, documented via a dedicated
  test rather than silently assumed;
- non-collision against SUB's own predecrement-read (R0097),
  plain-indirect-write (R0090), postincrement-write (R0094),
  `.L`-predecrement-write (R0096), a byte-vs-word cross-check, and
  SUBA.L's own opmode-111 shape;
- determinism/repeatability.

All 42 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
