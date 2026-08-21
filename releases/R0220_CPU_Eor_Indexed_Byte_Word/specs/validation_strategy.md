# Validation Strategy — R0220

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 49 new test
functions (95 new checks, 778 total in the suite — 26 byte-direction
and 23 word-direction, mirroring AND's own R0163 template), covering:

- correct `AM_OK` return and `pc += 4` advancement, at both sizes;
- the EOR result written back to the three-term-sum effective address,
  at both sizes, with the base address alone confirmed untouched;
- the source register confirmed completely unchanged at both sizes;
- an address register correctly used as the index (byte size);
- both the base and index address registers confirmed completely
  unchanged at both sizes — no auto-modify side effect at either role;
- full isolation confirming every other D and A register is untouched,
  including the D3 index-register-override case;
- N/Z boundary conditions at each size, including the "a value XORed
  with itself is zero" case;
- V/C unconditionally cleared at each size, re-confirmed with poisoned
  starting flags;
- X confirmed never touched, in both starting states, at each size;
- system byte unaffected, at each size;
- A7-as-base confirmed across both privilege modes (user mode via the
  byte direction, aliasing usp; supervisor mode via both directions,
  aliasing ssp); A7-as-index confirmed independently in both privilege
  modes as well, a genuinely distinct role from the base;
- all THREE independent failure points separately exercised at each
  size: the extension-word read, the destination read, and the
  shared-bounds-check finding for the destination write;
- non-collision against EOR.L Dn,(d8,An,Xn) (R0219, opmode `110`) at
  each size, EOR.L Dn,(An) (R0211, ea-mode `010`) at byte size,
  non-collision between the byte and word directions themselves
  (checked from the word side), EOR.L Dn,Dn (R0017, mode `000`) at
  byte size, the pre-existing CMPA.L-shaped regression opcode, and the
  pre-existing CMPM.B-shaped/CMPM.W-shaped regression opcodes;
- determinism and N-times-repeated reproducibility at each size,
  applying the fixed-address lesson from R0217/R0219 directly.

Zero test-authoring bugs — all 49 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
