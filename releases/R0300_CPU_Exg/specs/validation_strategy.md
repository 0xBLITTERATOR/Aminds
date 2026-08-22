# R0300 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_exg.c` (24 checks):

- `Dx,Dy`: basic swap, the same-register true no-op, CCR completely
  unaffected (all five flags poisoned beforehand and confirmed
  unchanged), register isolation.
- `Ax,Ay`: basic swap, and a dedicated A7-aliasing test (`A1,A7` in
  User mode) confirming `usp` is correctly read AND written through
  the current-mode alias.
- `Dx,Ay`: basic swap (confirming the cross-register-file data move),
  and a dedicated A7-aliasing test (`D1,A7` in Supervisor mode)
  confirming `ssp` is correctly read AND written.
- Misdecode regression against ABCD's own opcode and the load-bearing
  AND.B Dn,Dn non-collision check, plus mutual non-collision between
  EXG's own three forms.
- Determinism across two identical instances.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (69 test executables including `test_cpu_exg`
itself), confirming no prior Release's behavior changed.
