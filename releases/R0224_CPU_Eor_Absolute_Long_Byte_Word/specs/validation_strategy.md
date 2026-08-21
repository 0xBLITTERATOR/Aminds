# Validation Strategy — R0224

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 42 new test
functions (76 new checks, 1012 total in the suite — 21 byte-direction
and 21 word-direction, mirroring AND's own R0171 template), covering:

- correct `AM_OK` return and `pc += 6` advancement, at both sizes;
- the EOR result written back to the address-word-given effective
  address, at both sizes;
- the source register confirmed completely unchanged at both sizes;
- NO sign-extension confirmed at both sizes (a high-bit-set LOW byte
  of the 32-bit address does NOT cause an out-of-range failure);
- full isolation confirming every D register (except the source) and
  EVERY A register (none touched at all) is untouched, at both sizes;
- N/Z boundary conditions at each size, including the "a value XORed
  with itself is zero" case;
- V/C unconditionally cleared at each size, re-confirmed with poisoned
  starting flags;
- X confirmed never touched, in both starting states, at each size;
- system byte unaffected, at each size;
- all THREE independent failure points separately exercised at each
  size: the address-word read (a 4-byte read at `pc+2`), the
  destination read, and the shared-bounds-check finding for the
  destination write;
- non-collision against EOR.L Dn,(xxx).L (R0223, opmode `110`) at each
  size, EOR.L Dn,(xxx).W (R0221, sub-mode `000` — a genuine sibling-
  mechanism adjacency check) at byte size, non-collision between the
  byte and word directions themselves (checked from the word side),
  EOR.L Dn,Dn (R0017, mode `000`) at each size, the pre-existing
  CMPA.L-shaped regression opcode, and the pre-existing CMPM.B-shaped/
  CMPM.W-shaped regression opcodes;
- determinism and N-times-repeated reproducibility at each size,
  confirming the fixed-address property and the `6*N` pc advancement.

Zero test-authoring bugs — all 42 new tests passed on the first full
build/test run.

**This Release completes EOR's own Host-Side Automated Validation for
its entire addressing-mode surface** — every one of EOR's own seven
mechanisms, at every size EOR supports, is now covered by dedicated
regression tests in `test_cpu_eor.c` (1012 checks total).

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
