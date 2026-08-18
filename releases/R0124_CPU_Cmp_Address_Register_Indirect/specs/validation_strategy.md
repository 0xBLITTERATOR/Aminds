# Validation Strategy — R0124

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` is extended in place with 20 new test
functions (39 new checks, 155 total in the suite), covering:

- basic comparison value correctness, confirmed NEVER stored (neither
  to Dn nor to the address register);
- full isolation confirming EVERY register (all eight D registers,
  every A register, usp/ssp) is completely untouched except flags —
  the strongest possible isolation test, since CMP never writes any
  register at all;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, reusing
  CMP.L Dn,Dn's own R0012 literals;
- X confirmed NEVER touched, in both directions (starts set stays set
  even when C is set; starts clear stays clear);
- system byte unaffected;
- A7 aliasing in both privilege modes (usp/ssp);
- the single fallible read tested;
- non-collision against CMP.L Dn,Dn (R0012) and CMPA.L's own
  opmode-111 shape;
- determinism across independently-executed instances;
- N-times-repeated reproducibility (confirming CMP never accumulates,
  unlike SUB's own repeated-subtraction accumulator test).

Zero test-authoring bugs — all 20 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`. This Release touches no
platform-specific code — R0123 proved the Raspberry Pi 4 target is
reachable for HAL/bring-up work, but ordinary CPU `<ea>` Releases like
this one remain purely host-side, as R0001-R0122 always were.
