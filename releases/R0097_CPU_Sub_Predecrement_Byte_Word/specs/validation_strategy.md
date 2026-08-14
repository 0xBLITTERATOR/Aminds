# Validation Strategy — R0097

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 42 new test
functions (81 new checks, 788 total in the suite), covering, at each
of byte and word size:

- basic difference value correctness, and (byte size only) that the
  destination's upper bits are preserved;
- the decrement-before-access ordering, confirmed via a dedicated test
  with distinct values at the original and new (decremented)
  addresses;
- the address register decrement amount (byte: 1 for a non-A7
  register; word: always 2);
- the A7 byte-size predecrement exception (byte size only): confirmed
  in both user mode (usp) and supervisor mode (ssp) that A7 decrements
  by 2, not 1; the word-size test confirms explicitly that A7 needs no
  special case (decrements by 2 uniformly, same as any other
  register);
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on the set path;
- system byte unaffected;
- the source read failure leaves `cpu` completely unchanged (including
  the address register NOT being decremented);
- non-collision against SUB's own plain-indirect (R0089), postincrement
  (R0092), predecrement-`.L` (R0095), Dn,Dn (R0014), a byte-vs-word
  cross-check, and SUBA.L's own opmode-111 shape;
- determinism/repeatability.

All 42 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
