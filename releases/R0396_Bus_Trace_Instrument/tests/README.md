# R0396 — Tests

New suite `test_bus_trace.c` (wired into `verify`) and a benchmark
`bench_trace_hook_cost` (outside it, as `bench_dispatch_cost` is - a
timing measurement is evidence, not an acceptance criterion).

The suite asserts the properties the instrument is only useful if it
has, rather than that it records things: off by default, byte-for-byte
deterministic across two identical runs, honest about dropping, and
able to name WHERE two runs diverge.

`test_the_wait_count_is_recorded` is the one that earns the release -
it shows the trace captures exactly the quantity hypothesis H-3 adopts
a convention for.
