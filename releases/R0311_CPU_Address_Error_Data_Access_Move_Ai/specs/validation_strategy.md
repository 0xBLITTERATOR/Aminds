# R0311 — Validation Strategy

## Immediate Full-Regression Check Before Writing New Tests

Because this Release's own change touches four existing handlers'
own Memory-access call sites, the full `verify` target was run
IMMEDIATELY after the implementation change — before writing any new
test — matching R0310's own discipline for changes touching shared
code paths. Unlike R0310 (which surfaced two pre-existing
regressions), this run found ZERO failures: no pre-existing test used
an odd data address for any of the four converted handlers.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_data.c` (22 checks across 8
test functions):

- Read-direction traps: `MOVE.W (An),Dn` and `MOVE.L (An),Dn` at an
  odd source address — the trap completes successfully, `pc` is
  loaded from the vector-3 handler, the destination register is
  completely unchanged, the pushed fault address matches the odd
  source address exactly (not the even `pc`), and the status word
  correctly encodes a read/data access with function code 1.
- Write-direction traps: `MOVE.W Dn,(An)` at an odd destination
  address — proven to fire BEFORE any Memory byte is written, by
  reading back the destination byte and confirming it stayed `0`; the
  status word correctly encodes a write/data access.
- Supervisor mode: `MOVE.L Dn,(An)` at an odd address with Supervisor
  set — the status word's function code reads `5`, distinct from
  R0310's own program-space `6` for the same Supervisor state.
- Non-interference: an even data address executes completely
  normally (value written, `pc` advances, no trap); a BYTE access at
  an odd address also executes completely normally (proving the
  byte-access exemption is honored, not merely a coincidental
  omission).
- Frame integrity: the pushed `pc` is confirmed to be the faulting
  instruction's own deterministic address (not the odd data address,
  and not an approximation).
- Determinism: two identical CPU/Memory instance pairs executing the
  same odd-address trap produce byte-identical final state.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (75 test executables including
`test_cpu_address_error_data` itself), confirming no prior Release's
behavior changed.
