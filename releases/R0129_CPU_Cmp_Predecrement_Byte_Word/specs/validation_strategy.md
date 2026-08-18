# Validation Strategy — R0129

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 39 new test
functions (20 byte, 19 word, 77 new checks, 468 total in the suite),
covering per size:

- basic comparison value correctness, confirmed NEVER stored;
- the address register confirmed decremented by the correct amount,
  BEFORE the read (a dedicated `reads_at_decremented_address` test per
  size);
- the A7 stack-alignment exception at byte size (`-2` instead of
  `-1`), dedicated test;
- full isolation confirming every D register and every OTHER A
  register is untouched, while the address register used DOES
  decrement;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X confirmed NEVER touched, in both directions;
- system byte unaffected;
- the single fallible read tested, confirming the address register is
  NOT decremented when it fails;
- non-collision against CMP.L -(An),Dn (R0128), CMP.B/W (An)+,Dn
  (R0127), and (word form only) CMP.B -(An),Dn's own cross-size
  non-collision;
- determinism and N-times-repeated reproducibility (confirming the
  address register decrements by the correct amount * N across N
  repeated instructions).

Zero test-authoring bugs — all 39 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
