# Validation Strategy — R0211

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 20 new test
functions (36 new checks, 154 total in the suite), covering:

- correct `AM_OK` return and `pc += 2` advancement;
- the EOR result (old memory value XOR D1, the SOURCE) written back to
  the same address;
- the source register (D1) confirmed completely unchanged — EOR.L
  Dn,(An) never writes to Dn;
- the address register (A0) confirmed completely unchanged — plain
  indirect addressing has no auto-modify side effect;
- full isolation confirming every other D and A register is untouched;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7-as-destination confirmed in both user mode (aliases usp) and
  supervisor mode (aliases ssp);
- the destination read failure (the FIRST fallible operation) and the
  shared-bounds-check finding for the destination write (the SECOND)
  both separately exercised;
- non-collision against EOR.L Dn,Dn (R0017, mode `000`), the
  pre-existing CMPA.L-shaped regression opcode (a different opmode
  entirely), and the pre-existing CMPM.L-shaped regression opcode
  (same opmode as EOR, but a mode value EOR's own fixed-mode-`010`
  mask structurally excludes);
- determinism and N-times-repeated reproducibility, including the
  "EOR is its own inverse" fixed-point property (`X^Y^Y = X`).

Zero test-authoring bugs — all 20 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
