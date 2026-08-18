# Validation Strategy — R0131

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 36 new test
functions (18 byte, 18 word, 67 new checks, 582 total in the suite),
covering per size:

- basic comparison value correctness, confirmed NEVER stored;
- sign-extension of a negative displacement, confirmed via a dedicated
  test with a poison value at the un-displaced address;
- full isolation confirming every register is completely untouched
  except flags — Displacement has no auto-modify side effect;
- N/Z boundary conditions;
- a partial four-quadrant V/C (borrow/overflow) boundary check;
- X confirmed NEVER touched, in both directions;
- system byte unaffected;
- BOTH fallible reads (extension word, effective address) tested
  independently;
- non-collision against CMP.L (d16,An),Dn (R0130), CMP.B/W (An),Dn
  (R0125), and (word form only) CMP.B (d16,An),Dn's own cross-size
  non-collision;
- determinism and N-times-repeated reproducibility.

Zero test-authoring bugs — all 36 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
