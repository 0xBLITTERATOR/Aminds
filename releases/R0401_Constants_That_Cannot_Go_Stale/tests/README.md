# R0401 — Tests

**No assertion changed.** `verify`: 25,524 PASS across 124 suites, zero
FAIL - identical to before, which is the point for a release that
touches comments and printed strings.

- `tests/bench/bench_dispatch_cost.c` — computes the covered and
  uncovered counts and the naive double loop's cost, instead of
  printing one computed and one literal number in the same sentence.
- `tests/machine/test_cpu_dispatch_index.c` — two stale figures in a
  comment replaced by the formula they were illustrating. The
  assertions themselves already carried the current values.
