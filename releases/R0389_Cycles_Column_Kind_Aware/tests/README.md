# R0389 — Tests

One added, to `test_cpu_timing_mul_div.c`: DIVS's overflow path, which
had no coverage and was publishing nothing.

It runs a NOP first and asserts the NOP's own 4(1/0) is displaced. That
matters - asserting the expected 158(1/0) alone would also pass against
a handler that published nothing, whenever the field started empty. It
also asserts V is set and the destination untouched, so the test cannot
pass against an execution that never took the overflow path at all.

Generalised in specs/ S-3.
