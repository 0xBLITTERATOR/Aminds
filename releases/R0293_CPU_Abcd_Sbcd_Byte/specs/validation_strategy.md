# R0293 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_abcd_sbcd.c` (44 checks), following
`test_cpu_addx_subx.c`'s own bundled-pair structure:

- ABCD Dy,Dx: basic (no carry), low-nibble correction, decimal-carry
  wraparound, X-as-input, sticky-Z in both directions, the N/V
  documented-resolution check, misdecode regression (including the
  load-bearing AND.B Dn,-(An) non-collision check), determinism.
- ABCD -(Ay),-(Ax): basic and a destination-read-failure full-
  atomicity test.
- SBCD Dy,Dx: the mirrored set (basic, low-nibble borrow correction,
  decimal-borrow wraparound, X-as-input, sticky-Z, register isolation,
  misdecode regression).
- SBCD -(Ay),-(Ax): basic and a source-read-failure full-atomicity
  test.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (63 test executables including
`test_cpu_abcd_sbcd` itself), confirming no prior Release's behavior
changed.
