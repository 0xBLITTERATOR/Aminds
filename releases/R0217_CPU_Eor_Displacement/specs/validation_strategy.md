# Validation Strategy — R0217

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 23 new test
functions (45 new checks, 545 total in the suite), covering:

- correct `AM_OK` return and `pc += 4` advancement (opcode word plus
  the displacement extension word);
- the EOR result written back to the effective address (`An +
  displacement`), with the base address alone (displacement 0)
  confirmed untouched;
- the source register confirmed completely unchanged;
- sign-extension of a negative displacement confirmed (`0xFFFC = -4`
  correctly subtracts from the base);
- the base address register confirmed completely unchanged — no
  auto-modify side effect;
- full isolation confirming every other D and A register is untouched;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7-as-base confirmed in both user mode (aliases usp) and supervisor
  mode (aliases ssp), with the alias confirmed unaffected (no
  auto-modify);
- all THREE independent failure points separately exercised: the
  extension-word read (the FIRST fallible operation), the destination
  read (the SECOND, confirmed to fail even after a successful
  extension-word read), and the shared-bounds-check finding for the
  destination write (the THIRD);
- non-collision against EOR.L Dn,Dn (R0017, mode `000`), EOR.L Dn,(An)
  (R0211, ea-mode `010`), the pre-existing CMPA.L-shaped regression
  opcode, and the pre-existing CMPM.L-shaped regression opcode;
- determinism and N-times-repeated reproducibility, correctly
  accounting for Displacement's own lack of auto-modify (all N
  repetitions target the SAME fixed address).

One test-authoring bug caught and fixed on the first test run: the
`repeated_n_times_is_reproducible` test's own expected post-loop
memory value (see Section 2 of the main Release document for detail).

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
