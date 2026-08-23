# R0351 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_mul_div.c` (new)

Four functions, 48 forms, 96 checks:

- every MULU and MULS mode at source 0, validating the per-mode base
  and the Table 8-1 composition;
- **both formulas at both documented worst cases** — MULU at `$FFFF`
  and MULS at `$5555`, each reaching exactly 70, plus the cross values
  (MULU at `$5555` = 54, MULS at `$FFFF` = 40) so the two counting
  rules are shown to be distinct rather than interchangeable;
- every DIVU and DIVS mode, asserting `MAXIMUM` by name.

Divisors are non-zero throughout: a zero divisor enters vector 5 and the
central publisher supplies Table 8-14's cell instead, which is correct
behaviour but not what these rows document.

### The four placeholder rewrites

Gate 4 was run with the 43 rows attached and the tests untouched, and
failed as predicted. Only then were they rewritten — the same
observe-first discipline used at every previous placeholder hop, and the
last time it will be needed.

## Why rewrite rather than retarget

Every previous hop moved the placeholder to another un-attached form.
There is none left: 1164 of 1164 rows publish. The tests' premise has
expired, so each assertion was inverted to its positive form — the
longest-serving placeholder now publishes real data; a trapped execution
publishes the entry's cost. Both are facts worth protecting permanently,
which the old assertions were not once the rollout ended.

## Zero-diff confirmation

The usual list must be empty, `include/aminds/am_cpu.h` included — as it
has been for all twenty-five data batches.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
EXPECTED to differ: the disclosed rewrites.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
