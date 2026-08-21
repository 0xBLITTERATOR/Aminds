# Validation Strategy — R0222

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 41 new test
functions (77 new checks, 895 total in the suite — 20 byte-direction
and 21 word-direction, mirroring AND's own R0167 template), covering:

- correct `AM_OK` return and `pc += 4` advancement, at both sizes;
- the EOR result written back to the extension-word-given effective
  address, at both sizes;
- the source register confirmed completely unchanged at both sizes;
- sign-extension of a high 16-bit extension word (`0x8000`) confirmed
  to compute an out-of-range address and fail cleanly, at both sizes;
- full isolation confirming every D register (except the source) and
  EVERY A register (none touched at all) is untouched, at both sizes;
- N/Z boundary conditions at each size, including the "a value XORed
  with itself is zero" case;
- V/C unconditionally cleared at each size, re-confirmed with poisoned
  starting flags;
- X confirmed never touched, in both starting states, at each size;
- system byte unaffected, at each size;
- all THREE independent failure points separately exercised at each
  size: the extension-word read, the destination read (freshly derived
  out-of-range addresses per size, per R0166's own established
  lesson), and the shared-bounds-check finding for the destination
  write;
- non-collision against EOR.L Dn,(xxx).W (R0221, opmode `110`) at each
  size, EOR.L Dn,(An) (R0211, ea-mode `010`) at byte size,
  non-collision between the byte and word directions themselves
  (checked from the word side), EOR.L Dn,Dn (R0017, mode `000`) at
  byte size, the pre-existing CMPA.L-shaped regression opcode, and the
  pre-existing CMPM.B-shaped/CMPM.W-shaped regression opcodes;
- determinism and N-times-repeated reproducibility at each size,
  trivially confirming the fixed-address property (no register operand
  exists at all).

Zero test-authoring bugs — all 41 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
