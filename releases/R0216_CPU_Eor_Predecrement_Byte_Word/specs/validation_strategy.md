# Validation Strategy — R0216

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 46 new test
functions (90 new checks, 500 total in the suite — 23 byte-direction
and 23 word-direction, mirroring AND's own R0153 template), covering:

- correct `AM_OK` return and `pc += 2` advancement, at both sizes;
- the EOR result written back to the NEW (decremented) address, at
  both sizes;
- the byte direction's own write confirmed not to clobber the bytes
  immediately before and after the target address, including the
  ORIGINAL pre-decrement address;
- the source register confirmed completely unchanged at both sizes;
- the address register decremented by exactly 1 (byte, non-A7 case) or
  2 (word), AFTER the write;
- full isolation confirming every other D and A register is untouched,
  and that the target address register IS decremented, at both sizes;
- N/Z boundary conditions at each size, including the "a value XORed
  with itself is zero" case;
- V/C unconditionally cleared at each size, re-confirmed with poisoned
  starting flags;
- X confirmed never touched, in both starting states, at each size;
- system byte unaffected, at each size;
- the A7 stack-alignment exception confirmed at byte size in both
  privilege modes (usp/ssp decremented by 2, not 1) - the FIRST time
  this exception is exercised in EOR's own Predecrement history;
- word-size A7 confirmed to alias ssp with the plain unconditional -2
  (already even, no correction needed);
- the destination read failure (the FIRST fallible operation,
  confirming the address register is NOT decremented on failure) and
  the shared-bounds-check finding for the destination write (the
  SECOND), both separately exercised at each size;
- non-collision against EOR.L Dn,-(An) (R0215, opmode `110`) at each
  size, EOR.B/W Dn,(An) (R0212, ea-mode `010`) at each size,
  non-collision between the byte and word directions themselves
  (checked from the word side), EOR.B/W Dn,Dn (R0018, mode `000`) at
  each size, the pre-existing CMPA.L-shaped regression opcode (a
  different opmode entirely, reused across both sizes), and the
  pre-existing CMPM.B-shaped/CMPM.W-shaped regression opcodes (same
  opmode as each new row, but a mode value EOR's own fixed-ea-mode-
  `100` mask structurally excludes);
- determinism and N-times-repeated reproducibility at each size,
  confirming the address register decrements by exactly `1*N`/`2*N`.

Zero test-authoring bugs — all 46 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
