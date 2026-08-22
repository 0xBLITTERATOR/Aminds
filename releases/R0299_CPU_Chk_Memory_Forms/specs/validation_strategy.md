# R0299 — Validation Strategy

## Refactor Verification (Before Any New Coverage)

`chk_check_bounds` was extracted from `handle_chk_w`'s own inline
logic, and `handle_chk_w` was rewritten to call it. Before writing any
new test, R0298's own already-frozen 26-check suite was re-run
unchanged and confirmed still passing — proving the refactor did not
alter `Dy,Dx`'s own observable behavior.

## Host-Side Automated Validation

`tests/machine/test_cpu_chk.c` extended with 35 new checks:

- `(An)`: full depth — in-bounds no-op, both trap cases (negative
  value, value exceeds bound), and a fallible-read test confirming
  `cpu`/`memory` are left completely unchanged on failure.
- `(An)+`, `-(An)`, `(d16,An)`, `(d8,An,Xn)`, `(xxx).W`, `(xxx).L`,
  `(d16,PC)`, `(d8,PC,Xn)`: one basic correctness test each, confirming
  the addressing-mode math (correct bound value read, correct `pc`
  advancement, correct register side effects where applicable).
- `#imm`: both a basic in-bounds test and a dedicated trap test,
  since the immediate form's own "bound IS the extension word" shape
  is worth confirming doesn't get confused with a memory-indirect
  read.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (68 test executables — unchanged count, since
`test_cpu_chk` was extended rather than forked), confirming no prior
Release's behavior changed.
