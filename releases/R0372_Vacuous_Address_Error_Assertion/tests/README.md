# R0372 — Tests

`tests/machine/test_cpu_address_error_move_cmpi_tst.c` only:

- the `OPCODE_MOVE_L_DN_PI` macro's destination and source register
  fields, corrected;
- `test_move_l_dn_pi_odd_destination_traps_without_incrementing_an`,
  strengthened with a vector-address check and a frame-push check.

## The standing lesson

`am_cpu_execute_instruction(...) == AM_OK` is **not** evidence that a
trap fired: it is also the success return. An address-error test must
assert the vector address and the seven-word frame. This file's test at
line 48 already did; the one at line 72 did not, and passed for four
years' worth of runs without testing anything.
