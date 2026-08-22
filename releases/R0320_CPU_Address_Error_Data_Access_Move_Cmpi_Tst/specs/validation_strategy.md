# R0320 — Validation Strategy

## Prefix-Collision Check Before Trusting the Script's Output

`handle_move_` is a shared prefix across MOVE, MOVEA, MOVEM, and MOVE
USP/CCR/SR - all separately scoped families (MOVEA done at R0317,
the others still pending). The conversion was scoped precisely to
`handle_move_b_`, `handle_move_w_`, `handle_move_l_` (the trailing
size-letter-plus-underscore excludes every other family, since
`handle_movea_*`/`handle_movem_*`/`handle_move_usp_*`/
`handle_move_ccr_*`/`handle_move_sr_*` all have a different character
immediately after `handle_move`). A diff-based check after running
the script (extracting every touched function name and confirming
none matched `movea`/`movem`/`move_usp`/`move_ccr`/`move_sr`) found
zero collisions before the change was built or tested.

## Auto-Modify-Side-Effect Question Resolved by Direct Inspection

Before writing the "A0 is not incremented on trap" test assertion,
`handle_move_w_pi_dn`'s own source was read directly to confirm the
`write_address_register` call occurs after the wrapper's own
`if (trapped) return AM_OK;` line - not assumed from the general
"cpu completely untouched on failure" pattern, but verified for this
specific handler before the corresponding test was written.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_move_cmpi_tst.c` (15 checks
across 6 test functions): MOVE.W's own Postincrement read-direction
trap, confirmed to leave `A0` un-incremented; MOVE.L's own
Predecrement-shaped write-direction trap, same confirmation; a DI-form
computed-address distinction test; CMPI.W and TST.W odd-address
traps; even-address non-interference, including confirming `A0` IS
incremented normally when the access succeeds (the positive control
for the negative "not incremented on trap" assertions).

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (84 test executables including
`test_cpu_address_error_move_cmpi_tst` itself).
