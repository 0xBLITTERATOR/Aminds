# R0390 — Tests

One check added and wired into `verify`:
`tests/check_immediate_timing_derivation.py`.

It re-derives all 202 immediate-instruction timing constants from Table
8-5, Table 8-1 and Table 8-12, and fails on a mismatch OR on a
`k_timing_` constant in the family that no source cell claims. The
second condition is the one that earns its keep - it found six forms
with no recorded provenance (specs/ S-2).

Source-level check, in the same spirit as
`check_no_dynamic_allocation.sh` and `check_bus_discipline.sh`.
