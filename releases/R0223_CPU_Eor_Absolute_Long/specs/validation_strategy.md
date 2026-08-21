# Validation Strategy — R0223

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 22 new test
functions (41 new checks, 936 total in the suite), covering:

- correct `AM_OK` return and `pc += 6` advancement (opcode word plus
  the four-byte absolute address) — a new advancement amount for EOR;
- the EOR result written back to the address-word-given effective
  address;
- the source register confirmed completely unchanged;
- NO sign-extension confirmed: a high-bit-set LOW byte of the 32-bit
  address does NOT cause an out-of-range failure, unlike Absolute
  Short's own established sign-extension finding;
- the zero-address boundary case (`0x00000000`) confirmed to work
  correctly;
- full isolation confirming every D register (except the source) and
  EVERY A register (none touched at all) is untouched;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- all THREE independent failure points separately exercised: the
  address-word read (the FIRST fallible operation, a 4-byte read), the
  destination read (the SECOND, confirmed to fail even after a
  successful address-word read), and the shared-bounds-check finding
  for the destination write (the THIRD);
- non-collision against EOR.L Dn,(xxx).W (R0221, sub-mode `000` - a
  genuine sibling-mechanism adjacency check), EOR.L Dn,(An) (R0211,
  ea-mode `010`), EOR.L Dn,Dn (R0017, mode `000`), the pre-existing
  CMPA.L-shaped regression opcode, and the pre-existing CMPM.L-shaped
  regression opcode;
- determinism and N-times-repeated reproducibility, confirming the
  fixed-address property (no register operand exists at all) and the
  `6*N` pc advancement.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
