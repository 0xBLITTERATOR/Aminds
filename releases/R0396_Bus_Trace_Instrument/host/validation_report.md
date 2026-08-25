# R0396 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Full suite

`verify`: **zero FAIL**, new suite included. MCL68: `ALL_DONE`.
`check_no_dynamic_allocation.sh`: **PASS**.

That `verify` passes unchanged **is** the off-by-default evidence: every
suite written before the instrument existed runs in its old
configuration.

## V-2 — The cost, measured

| | ns per bus cycle |
|---|---|
| tracing OFF | **19.52** |
| tracing ON | 20.85 |
| delta | **+1.34** |

2,000,000 bus cycles, cache warmed, `bench_trace_hook_cost`.

**Stated limit:** the ON figure includes the record write *and* the drop
path (a 64-record buffer over 2M cycles). And the OFF-path branch cannot
be isolated above the 19.52 ns of surrounding work — the benchmark says
so rather than claiming a zero it cannot measure. What is shown is that
the off path is indistinguishable from the work it sits inside.

## V-3 — Instrument properties

| property | result |
|---|---|
| record size | **24 bytes**, no implicit padding |
| two identical runs | **byte-for-byte identical traces** |
| zero capacity / NULL storage | **refused at attach** |
| overflow | **counted in `dropped`**, never silent |
| incomplete trace compared | **reported as divergence**, not "identical" |
| divergence report | index **and named field** |
| mis-phased access | wait count **recorded** |

## V-4 — What is NOT done here

No hypothesis is settled. **H-2, H-3, H-6 and H-7 remain
event-accurate**; this release builds the instrument, and gathering the
evidence is separate work.
