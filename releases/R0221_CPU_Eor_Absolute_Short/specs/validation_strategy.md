# Validation Strategy — R0221

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 21 new test
functions (40 new checks, 818 total in the suite), covering:

- correct `AM_OK` return and `pc += 4` advancement (opcode word plus
  the absolute-address extension word);
- the EOR result written back to the extension-word-given effective
  address;
- the source register confirmed completely unchanged;
- sign-extension of a high 16-bit extension word (`0x8000`) confirmed
  to compute an out-of-range address and fail cleanly;
- the zero-address boundary case (`0x0000`) confirmed to work
  correctly;
- full isolation confirming every D register (except the source) and
  EVERY A register (none touched at all — no register operand exists)
  is untouched;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- all THREE independent failure points separately exercised: the
  extension-word read (the FIRST fallible operation), the destination
  read (the SECOND, confirmed to fail even after a successful
  extension-word read), and the shared-bounds-check finding for the
  destination write (the THIRD);
- non-collision against EOR.L Dn,Dn (R0017, mode `000`), EOR.L Dn,(An)
  (R0211, ea-mode `010`), the pre-existing CMPA.L-shaped regression
  opcode, and the pre-existing CMPM.L-shaped regression opcode;
- determinism and N-times-repeated reproducibility, applying the
  fixed-address lesson from R0217/R0219 directly (here trivially true,
  since no register operand exists at all).

Zero test-authoring bugs — all 21 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
