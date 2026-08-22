# R0315 — Validation Strategy

## Script Fix Verified on a Scratch Copy First

Before touching the real file, the widened comment-capture regex was
run against a scratch copy scoped to `handle_clr_` only. The output
was hand-inspected for `handle_clr_w_ai` specifically - confirmed the
multi-line comment was preserved verbatim in the converted output,
the read call correctly became `data_read16(...)`, and the `if
(trapped)` follow-up was correctly inserted between the multi-line
comment's own closing brace and the pre-existing `(void)discarded;`
line.

## Regression Scan of Prior Releases' Own Conversions

A dedicated Python re-scan walked every `handle_*` function in the
MOVE/ADD/SUB/AND/OR/ADDI/SUBI/ANDI/ORI/EORI families (R0311-R0314's
own scope) looking for any remaining `am_memory_read16/read32/
write16/write32` call whose address was not `cpu->pc`-based - i.e.
any call site the OLD single-line-comment regex might have missed.
Zero found. R0311-R0314 remain complete and correct as frozen.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the corrected
scripted conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_single_operand.c` (18 checks
across 7 test functions):

- CLR.W's own discarded-read trap, with an explicit check that the
  destination byte was NEVER written (proving the trap fires on the
  read, before the write is even attempted - the exact call site the
  script bug would have skipped).
- CLR.L, NOT.W, NEG.W, NEGX.W odd-address traps.
- CLR.W's own DI-form computed-address distinction.
- Even-address non-interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (79 test executables including
`test_cpu_address_error_single_operand` itself).
