# Validation Strategy — R0212

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 40 new test
functions (78 new checks, 232 total in the suite — 20 byte-direction
and 20 word-direction, mirroring OR's own R0180 template), covering:

- correct `AM_OK` return and `pc += 2` advancement, at both sizes;
- the EOR result (old memory value XOR the source's own low-order
  bits) written back to the same address, at both sizes;
- the byte direction's own write confirmed not to clobber the bytes
  immediately before and after the target address;
- the source register confirmed completely unchanged at both sizes —
  EOR.B/W Dn,(An) never writes to Dn;
- the address register confirmed completely unchanged at both sizes —
  plain indirect addressing has no auto-modify side effect;
- full isolation confirming every other D and A register is untouched,
  at both sizes;
- N/Z boundary conditions at each size, including the "a value XORed
  with itself is zero" case;
- V/C unconditionally cleared at each size, re-confirmed with poisoned
  starting flags;
- X confirmed never touched, in both starting states, at each size;
- system byte unaffected, at each size;
- A7-as-destination confirmed split across both privilege modes (user
  mode via the byte direction, aliasing usp; supervisor mode via the
  word direction, aliasing ssp);
- the destination read failure (the FIRST fallible operation) and the
  shared-bounds-check finding for the destination write (the SECOND),
  both separately exercised at each size;
- non-collision against EOR.L Dn,(An) (R0211, opmode `110`) at each
  size, non-collision against EOR.B/W Dn,Dn (R0018, mode `000`) at
  each size, non-collision between the byte and word directions
  themselves (checked from the word side), the pre-existing CMPA.L-
  shaped regression opcode (a different opmode entirely, reused across
  both sizes), and the pre-existing CMPM.B-shaped/CMPM.W-shaped
  regression opcodes (same opmode as each new row, but a mode value
  EOR's own fixed-mode-`010` mask structurally excludes);
- determinism and N-times-repeated reproducibility at each size,
  including the "EOR is its own inverse" fixed-point property
  (`X^Y^Y = X`).

Zero test-authoring bugs — all 40 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
