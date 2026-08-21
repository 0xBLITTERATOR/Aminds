# Validation Strategy — R0218

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 46 new test
functions (90 new checks, 635 total in the suite — 23 byte-direction
and 23 word-direction, mirroring AND's own R0159 template), covering:

- correct `AM_OK` return and `pc += 4` advancement, at both sizes;
- the EOR result written back to the effective address, at both
  sizes, with the base address alone (nonzero displacement) confirmed
  untouched;
- the byte direction's own write confirmed not to clobber the bytes
  immediately before and after the target address;
- the source register confirmed completely unchanged at both sizes;
- the base address register confirmed completely unchanged at both
  sizes — no auto-modify side effect;
- full isolation confirming every other D and A register is untouched,
  at both sizes;
- N/Z boundary conditions at each size, including the "a value XORed
  with itself is zero" case;
- V/C unconditionally cleared at each size, re-confirmed with poisoned
  starting flags;
- X confirmed never touched, in both starting states, at each size;
- system byte unaffected, at each size;
- A7-as-base confirmed across both privilege modes (user mode via the
  byte direction, aliasing usp; supervisor mode via the word
  direction, aliasing ssp), with the alias confirmed unaffected;
- all THREE independent failure points separately exercised at each
  size: the extension-word read (the FIRST fallible operation), the
  destination read (the SECOND), and the shared-bounds-check finding
  for the destination write (the THIRD);
- non-collision against EOR.L Dn,(d16,An) (R0217, opmode `110`) at
  each size, EOR.B/W Dn,(An) (R0212, ea-mode `010`) at each size,
  non-collision between the byte and word directions themselves
  (checked from the word side), EOR.B/W Dn,Dn (R0018, mode `000`) at
  each size, the pre-existing CMPA.L-shaped regression opcode, and the
  pre-existing CMPM.B-shaped/CMPM.W-shaped regression opcodes;
- determinism and N-times-repeated reproducibility at each size, with
  the R0217 lesson applied directly from the start: since Displacement
  has no auto-modify, all N repetitions target the SAME fixed address,
  so an even N cancels back to the ORIGINAL value, not zero.

Zero test-authoring bugs — all 46 new tests passed on the first full
build/test run (the R0217 lesson paid off immediately).

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
